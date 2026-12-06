#pragma once

#define BLE_APP_PM_ENABLE				1
#define PM_DEEPSLEEP_RETENTION_ENABLE	1
#define BLE_APP_SECURITY_ENABLE			0	// non-connectable beacon: no pairing
#define MODULE_MOUSE_ENABLE				0
#define MODULE_KEYBOARD_ENABLE			0

#define CLOCK_SYS_CLOCK_HZ				16000000	// lowest crystal clock the BLE stack supports; less current while awake

#define PA7_DATA_OUT					1	// SWS pin pull-up, required by Telink to prevent MCU errors

// Battery measurement: the 825x measures VBAT through an ADC-capable GPIO it drives high.
// PC4 (TB-03F module pin 2) must be left unconnected.
#define APP_BATT_CHECK_ENABLE			1
#define GPIO_VBAT_DETECT				GPIO_PC4
#define PC4_FUNC						AS_GPIO
#define PC4_INPUT_ENABLE				0
#define ADC_INPUT_PCHN					C4P
#define USED_DEEP_ANA_REG				DEEP_ANA_REG0	// survives deep sleep, cleared only by power cycle
#define LOW_BATT_FLG					BIT(0)

#include "vendor/common/default_config.h"
