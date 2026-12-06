#include "tl_common.h"
#include "drivers.h"
#include "stack/ble/ble.h"
#include "battery_check.h"

#define	MY_RF_POWER_INDEX	RF_POWER_P0dBm
#define	MY_ADV_INTERVAL		6400	// 4 s in 0.625 ms units; halves radio-on time vs Apple's 2 s
#define	MY_EARLY_WAKEUP_US	250		// Telink's adv power example uses 200; raise to 400 if adverts go missing

// CR2032 voltage (mV, at rest) per FindMy battery level; below the last one reports "critically low".
#define BATT_FULL_MV		2900
#define BATT_MEDIUM_MV		2700
#define BATT_LOW_MV			2500
#define BATT_CHECK_MINUTES	60

#define KEY_DAYS			1826	// about 5 years of daily keys
#define DAY_SECTOR			0x70000	// unused 4 KB flash sector: pairing id, then one 0x00 byte per elapsed day

// Daily FindMy keys, filled in by prep_fw.py (which finds the magic and reads count).
typedef struct {
	u8  magic[16];
	u16 count;
	u8  pairing_id[8];
	u8  keys[KEY_DAYS][28];
} key_table_t;
const key_table_t key_table = {"FindMyKeyTable\x00\x01", KEY_DAYS};

// Link-layer FIFOs the stack expects the app to provide (sizes from Telink's adv example).
_attribute_data_retention_ u8 blt_rxfifo_b[64 * 8];
_attribute_data_retention_ my_fifo_t blt_rxfifo = {64, 8, 0, 0, blt_rxfifo_b};
_attribute_data_retention_ u8 blt_txfifo_b[40 * 8];
_attribute_data_retention_ my_fifo_t blt_txfifo = {40, 8, 0, 0, blt_txfifo_b};

_attribute_data_retention_ static u8 adv_data[31] = {
	0x1e,		// length
	0xff,		// manufacturer specific data
	0x4c, 0x00,	// Apple
	0x12, 0x19,	// offline finding, payload length
	0x00,		// status: bits 7-6 battery level (0 full, 1 medium, 2 low, 3 critically low)
	// [7..28] key bytes 6..27, [29] top two bits of key byte 0, [30] hint
};
_attribute_data_retention_ static u16 day;			// days since this tag was flashed
_attribute_data_retention_ static u16 minutes;		// minutes into the current day
_attribute_data_retention_ static u32 minute_tick;

// The table is patched after compiling: hide its contents from the optimiser, which would
// otherwise fold the all-zero placeholder into the code.
static const key_table_t *table(void)
{
	const key_table_t *t = &key_table;
	__asm__("" : "+r"(t));
	return t;
}

// Restore the day count from flash so a battery swap continues with the right key.
static void load_day(void)
{
	const u8 *saved = (const u8 *)DAY_SECTOR;	// flash is memory-mapped for reads
	if (memcmp(saved, table()->pairing_id, 8)) {	// freshly flashed: start again at day 0
		u8 id[8];
		memcpy(id, table()->pairing_id, 8);	// flash can't be written from a buffer in flash
		flash_erase_sector(DAY_SECTOR);
		flash_write_page(DAY_SECTOR, 8, id);
		day = 0;
		return;
	}
	for (day = 0; day + 1 < KEY_DAYS && saved[8 + day] == 0x00; day++);
}

// Put today's key in the advert and its address in mac, the static random address AirTags derive from the key.
static void apply_key(u8 mac[6])
{
	const u8 *k = table()->keys[day];
	mac[0] = k[5]; mac[1] = k[4]; mac[2] = k[3]; mac[3] = k[2]; mac[4] = k[1]; mac[5] = k[0] | 0xc0;
	memcpy(&adv_data[7], &k[6], 22);
	adv_data[29] = k[0] >> 6;
}

// Returns the FindMy battery level. Below VBAT_DEEP_THRES_MV (2.0 V; 2.2 V once tripped) the chip
// shuts down for good so flash is never touched at an unsafe voltage; a battery swap restarts it.
static u8 battery_level(void)
{
	user_battery_power_check(VBAT_DEEP_THRES_MV);
	if (analog_read(USED_DEEP_ANA_REG) & LOW_BATT_FLG) {
		cpu_sleep_wakeup(DEEPSLEEP_MODE, PM_WAKEUP_PAD, 0);	// no wake pads configured: sleeps until power cycle
	}
	u8 level = app_battery_power_check(BATT_FULL_MV) ? 0 :
	           app_battery_power_check(BATT_MEDIUM_MV) ? 1 :
	           app_battery_power_check(BATT_LOW_MV) ? 2 : 3;
	gpio_write(GPIO_VBAT_DETECT, 0);	// only drive the sense pin while measuring
	adc_power_on_sar_adc(0);			// keep the ADC off between hourly checks
	battery_clear_adc_setting_flag();	// so the next check powers it up and configures it again
	return level;
}

static void task_suspend_exit(u8 e, u8 *p, int n)
{
	(void)e; (void)p; (void)n;
	rf_set_power_level_index(MY_RF_POWER_INDEX);	// RF power resets after suspend
}

void user_init_normal(void)
{
	random_generator_init();	// must be first
	blc_readFlashSize_autoConfigCustomFlashSector();
	blc_app_loadCustomizedParameters_normal();	// crystal cap and ADC calibration; after the flash-size call
	adv_data[6] = battery_level() << 6;	// first check before any radio activity or flash write
	load_day();

	u8 mac[6];
	apply_key(mac);
	blc_ll_initBasicMCU();
	blc_ll_initStandby_module(mac);
	blc_ll_initAdvertising_module(mac);
	blc_ll_setRandomAddr(mac);
	bls_ll_setAdvData(adv_data, sizeof(adv_data));

	if (bls_ll_setAdvParam(MY_ADV_INTERVAL, MY_ADV_INTERVAL, ADV_TYPE_NONCONNECTABLE_UNDIRECTED,
	                       OWN_ADDRESS_RANDOM, 0, NULL, BLT_ENABLE_ADV_ALL, ADV_FP_NONE) != BLE_SUCCESS) {
		while (1);
	}
	bls_ll_setAdvEnable(BLC_ADV_ENABLE);
	rf_set_power_level_index(MY_RF_POWER_INDEX);

	blc_ll_initPowerManagement_module();
	blc_app_setDeepsleepRetentionSramSize();
	bls_pm_setSuspendMask(SUSPEND_ADV | DEEPSLEEP_RETENTION_ADV);
	blc_pm_setDeepsleepRetentionThreshold(50, 50);
	blc_pm_setDeepsleepRetentionEarlyWakeupTiming(MY_EARLY_WAKEUP_US);
	bls_app_registerEventCallback(BLT_EV_FLAG_SUSPEND_EXIT, &task_suspend_exit);

	blc_app_checkControllerHostInitialization();	// hangs here if the stack reports an init error
}

_attribute_ram_code_ void user_init_deepRetn(void)
{
	blc_app_loadCustomizedParameters_deepRetn();
	blc_ll_initBasicMCU();
	rf_set_power_level_index(MY_RF_POWER_INDEX);
	blc_ll_recoverDeepRetention();
	irq_enable();
}

void main_loop(void)
{
	blt_sdk_main_loop();

	// clock_time() wraps after 268 s, so count whole minutes. Stepping the reference by exactly
	// a minute keeps the 4 s wake-up granularity from adding up over a day.
	if (!clock_time_exceed(minute_tick, 60 * 1000 * 1000)) {
		return;
	}
	minute_tick += 60 * CLOCK_SYS_TIMER_CLK_1S;

	if (++minutes % BATT_CHECK_MINUTES == 0) {
		adv_data[6] = battery_level() << 6;	// also shuts down before a flash write on an empty battery
		bls_ll_setAdvData(adv_data, sizeof(adv_data));
	}
	if (minutes >= 24 * 60) {
		minutes = 0;
		if (day + 1 < KEY_DAYS) {	// past the table: keep broadcasting the last key
			u8 done = 0x00;
			flash_write_page(DAY_SECTOR + 8 + day, 1, &done);
			day++;
			u8 mac[6];
			bls_ll_setAdvEnable(BLC_ADV_DISABLE);	// the address can't change while advertising
			apply_key(mac);
			blc_ll_setRandomAddr(mac);
			bls_ll_setAdvData(adv_data, sizeof(adv_data));
			bls_ll_setAdvEnable(BLC_ADV_ENABLE);
		}
	}
}
