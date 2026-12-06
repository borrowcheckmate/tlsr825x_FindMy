#pragma once

#define BLE_APP_PM_ENABLE				1
#define PM_DEEPSLEEP_RETENTION_ENABLE	1
#define BLE_APP_SECURITY_ENABLE			0	// non-connectable beacon: no pairing
#define MODULE_MOUSE_ENABLE				0
#define MODULE_KEYBOARD_ENABLE			0

#define CLOCK_SYS_CLOCK_HZ				16000000	// lowest crystal clock the BLE stack supports; less current while awake

#define PA7_DATA_OUT					1	// SWS pin pull-up, required by Telink to prevent MCU errors

#include "vendor/common/default_config.h"
