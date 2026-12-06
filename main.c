#include "tl_common.h"
#include "drivers.h"
#include "stack/ble/ble.h"

void user_init_normal(void);
void user_init_deepRetn(void);
void main_loop(void);

_attribute_ram_code_ void irq_handler(void)
{
	irq_blt_sdk_handler();
}

_attribute_ram_code_ int main(void)	// must run in ramcode
{
	blc_pm_select_internal_32k_crystal();
	cpu_wakeup_init();

	int deepRetWakeUp = pm_is_MCU_deepRetentionWakeup();

	rf_drv_ble_init();
	gpio_init(!deepRetWakeUp);	// analog pull-ups survive deep retention
	clock_init(SYS_CLK_TYPE);

	if (deepRetWakeUp) {
		user_init_deepRetn();
	} else {
		user_init_normal();
	}
	irq_enable();

	while (1) {
		main_loop();
	}
}
