#ifndef TJ_HOST_FLASHINGHANDLER_H_
#define TJ_HOST_FLASHINGHANDLER_H_

#define FLASH_SCRIPTS_LOCATION			"./Flashing_Scripts/"
#define MPU_FLASH_SCRIPT_NAME			"MPU_BIN/Flash_mpu.sh"
#define MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME	"flashing_helper.pl"
#define INIT_FLASH_SCRIPT_ARG			"0"
#define MCU_FLASH_SCRIPT_ARG			"1"
#define BLE_FLASH_SCRIPT_ARG			"2"
#define SUB1GHZ_FLASH_SCRIPT_ARG		"3"

#define JLINK_IDENTIFY_STR			"SEGGER J-Link PLUS"

#define FLASH_SCRIPT_FAIL_MSG			"Flashing Result: FAILURE"
#define FLASH_SCRIPT_SUCC_MSG			"Flashing Result: SUCCESS"
#define INIT_FLASH_SCRIPT_SUCC_MSG_1		"JLinkExe is installed"
#define INIT_FLASH_SCRIPT_SUCC_MSG_2		"nrfjprog is installed"
#define INIT_FLASH_SCRIPT_FAIL_MSG_1		"JLink package not available!!"
#define INIT_FLASH_SCRIPT_FAIL_MSG_2		"nRF-Command-Line-Tools package not available!!!"

#define IB_FLASH_MPU				1
#define IB_FLASH_MCU				2
#define IB_FLASH_BLE				3
#define IB_FLASH_SUB_1_GHZ			4

#define FLASH_MPU_STR_TO_IB			"Flash MPU"
#define FLASH_MCU_STR_TO_IB			"Flash MCU"
#define FLASH_BLE_STR_TO_IB			"Flash BLE"
#define FLASH_SUB_1_GHZ_STR_TO_IB		"Flash Sub-1 GHz"
//c #define FLASH_COMPLETE_STR_TO_IB		"Flash Complete"


#define DISCONNECT_BATTERY_STR_TO_IB		"Flash Battery OFF"

#define FLASHING_RETRY				15

#define MPU_FLASHING_TIME			380			//Time without MPU erase

#define MPU_FIRMWARE_UPDATE_TIME		54
#define MPU_PRODUCTION_FW_UPDATE_TIMES		2

typedef enum {
	JLINK_INSTALL_DEFAULT = 0,
	JLINK_INSTALL_FAIL,
	JLINK_INSTALL_SUCC
} jlink_install_e;

typedef enum {
	NRFJPROG_INSTALL_DEFAULT = 0,
	NRFJPROG_INSTALL_FAIL,
	NRFJPROG_INSTALL_SUCC
} nrfjprog_install_e;

typedef enum {
	FLASH_INVALID = 0,
	FLASH_MPU,
	FLASH_MCU,
	FLASH_BLE,
	FLASH_SUB1GHZ
} flash_dev_e;

#if TO_REMOVE_FLASHING_N_OTHER
typedef enum {
	TESTING_FW_FLASHING = 0,
	PRODUCTION_FW_FLASHING = 1
} flash_type_e;

int InitFlashing(void);
int DeInitFlashing(void);
int FlashDev(flash_dev_e, flash_type_e);
#endif

#endif /* TJ_HOST_FLASHINGHANDLER_H_ */

