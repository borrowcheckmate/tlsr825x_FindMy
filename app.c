#include "tl_common.h"
#include "drivers.h"
#include "stack/ble/ble.h"

#define	MY_RF_POWER_INDEX	RF_POWER_P0dBm
#define	MY_ADV_INTERVAL		6400	// 4 s in 0.625 ms units; halves radio-on time vs Apple's 2 s
#define	MY_EARLY_WAKEUP_US	250		// Telink's adv power example uses 200; raise to 400 if adverts go missing

// Placeholder replaced by prep_fw.py with the 28-byte FindMy advertisement key.
static const u8 public_key[28] = {
	0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xef,
	0xfe,0xdd,0xcc,0xbb,0xaa,0x99,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11
};

// Link-layer FIFOs the stack expects the app to provide (sizes from Telink's adv example).
_attribute_data_retention_ u8 blt_rxfifo_b[64 * 8];
_attribute_data_retention_ my_fifo_t blt_rxfifo = {64, 8, 0, 0, blt_rxfifo_b};
_attribute_data_retention_ u8 blt_txfifo_b[40 * 8];
_attribute_data_retention_ my_fifo_t blt_txfifo = {40, 8, 0, 0, blt_txfifo_b};

static void task_suspend_exit(u8 e, u8 *p, int n)
{
	(void)e; (void)p; (void)n;
	rf_set_power_level_index(MY_RF_POWER_INDEX);	// RF power resets after suspend
}

void user_init_normal(void)
{
	random_generator_init();	// must be first
	blc_readFlashSize_autoConfigCustomFlashSector();
	blc_app_loadCustomizedParameters_normal();	// crystal cap calibration; after the flash-size call

	// Apple's offline-finding address: first 6 key bytes, top two bits set (static random).
	u8 mac_addr[6] = {public_key[5], public_key[4], public_key[3], public_key[2], public_key[1], public_key[0] | 0xc0};

	blc_ll_initBasicMCU();
	blc_ll_initStandby_module(mac_addr);
	blc_ll_initAdvertising_module(mac_addr);

	u8 adv_data[31] = {
		0x1e,		// length
		0xff,		// manufacturer specific data
		0x4c, 0x00,	// Apple
		0x12, 0x19,	// offline finding, payload length
		0x00,		// state
		// [7..28] key bytes 6..27, [29] top two bits of key byte 0, [30] hint
	};
	memcpy(&adv_data[7], &public_key[6], 22);
	adv_data[29] = public_key[0] >> 6;
	bls_ll_setAdvData(adv_data, sizeof(adv_data));

	if (bls_ll_setAdvParam(MY_ADV_INTERVAL, MY_ADV_INTERVAL, ADV_TYPE_NONCONNECTABLE_UNDIRECTED,
	                       OWN_ADDRESS_PUBLIC, 0, NULL, BLT_ENABLE_ADV_ALL, ADV_FP_NONE) != BLE_SUCCESS) {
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
