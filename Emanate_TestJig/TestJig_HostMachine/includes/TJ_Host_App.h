#ifndef TJ_HOST_APP_H_
#define TJ_HOST_APP_H_

#include <string.h>

#define FALSE						0
#define TRUE						1

#define DEFAULT 		        0//1
#define EMANATE_TEMP 	                1
#define SKIP_to_U                       1       //no need to look-into
#define HandsOn                         0       //as a part of HandsOn to make our own GUI
#define GUI_EMENATE                     1
#define MY_DEBUG                        0
#define TO_REMOVE_FLASHING_N_OTHER      0
#define FTP_EN                          0
#define EXTRA_TEST_CASES                0
#define SEEMS_NOT_REQ                   0
#define INDIVIDUAL_TEST_CASE            0
#define SIMULATION_ON                   1
#define DUT_EN                          0 
#define INTERNET_MUST                   0    
#define UART_FAIL_DETECTION             0 
//#define HW_REV_USER_INPUT_EN            1



#define INPUT_BUF_SIZE				128

#define DUT_POWER_ON_COMP				70
#define DUT_POWER_ON_DURING_PROD			50

#define DUT_PLACEMENT_INVALID				-1
#define DUT_PLACEMENT_IN_SETUP				0
#define DUT_PLACEMENT_OUT_OF_SETUP			1

#define LEVER_STATE_INVALID				-1
#define LEVER_STATE_UP					0
#define LEVER_STATE_DOWN				1

#define HOST_STATE_INIT					1
#define HOST_STATE_CONFIG_TESTJIG			2
#define HOST_STATE_SHOW_MENU				3
#define HOST_STATE_WAIT_FOR_BARCODE			4
#define HOST_STATE_WAIT_FOR_DUT_IN			5
#define HOST_STATE_WAIT_FOR_LEVER_DOWN			6
#define HOST_STATE_INIT_TESTS				7
#define HOST_STATE_IMP_VOL_TEST				8
#define HOST_STATE_FLASH				9
#define HOST_STATE_FUNC_TEST				10
#define HOST_STATE_SAVE_TEST_RESULTS			11
#define HOST_STATE_RETEST_DUT				12
#define HOST_STATE_WAIT_FOR_LEVER_UP			13
#define HOST_STATE_WAIT_FOR_DUT_OUT			14
#define HOST_STATE_SHOW_TEST_RESULTS			15
#define HOST_STATE_COPY_TEST_RESULTS			16
#define HOST_STATE_DELETE_TEST_RESULTS			17
#define HOST_STATE_EXIT					18

#define TESTJIG_APP_ALREADY_RUNNING			"pidof testjig | wc -w"

#define DUT_TEST_UTILITY_FILE				"/usr/bin/BoardTestUtility"
#define DUT_TEST_UTILITY_TEST_ALL			"0"

//#define ETHERNET_INTERFACE_NAME_CMD			"ifconfig | grep eth1 | awk '{print $1}' |tr -d :"
#define ETHERNET_INTERFACE_NAME_CMD			"ifconfig | grep enx | awk '{print $1}' |tr -d :"
#define ETHERNET_SET_STATIC_IP_CMD			"sudo ip addr add 192.168.30.35/24 dev"

#define LOGIN_AS_ROOT_DUT				"root"
#define STOP_KERNEL_PRINTS				"echo 0 > /proc/sys/kernel/printk"

/*
#define GET_FW_VER_DUT					"echo \"###Host Machine:Firmware Version:`cat /var/lib/config/fu_upgrade.xml | grep \"CurrentVersion\" | tr \"<>\" \"\\n\" | sed -n '3p' | awk '{ print $0 }'`\""
#define GET_HW_REV_DUT					"echo \"###Host Machine:Hardware Revision:`cat /tmp/mpu_revision | awk '{ print $0 }'`\""
#define GET_LTE_IMEI_DUT				"echo \"###Host Machine:Cellular IMEI No.:`cat /tmp/cellular_imei | awk '{ print $0 }'`\""
#define GET_WIFI_MAC_DUT				"echo \"###Host Machine:Wi-Fi MAC Addr.:`ifconfig uap0 | grep HWaddr | awk '{ print $NF }'`\""
*/

#define DEV_FILENAME_SIZE				64
#define SEARCH_ALL_USB_DEVICES				"bash ./list_usb_devices.sh"
#define SEARCH_ALL_USB_FLASHING_DEVICES			"lsusb"
#define USB_DEVICE_BARCODE_INDEX			0
#define USB_DEVICE_RS485_INDEX				1
#define USB_DEVICE_DUT_UART_INDEX			2
#define USB_DEVICE_IB_UART_INDEX			3
#define USB_DEVICE_A2A_CABLE_INDEX			4
#define USB_DEVICE_J_LINK_INDEX				5

#define REMOVE_DUT_FROM_KNOWN_HOST_SSH			"ssh-keygen -f \"/home/`whoami`/.ssh/known_hosts\" -R 192.168.30.34 > /dev/null 2>&1; ssh-keygen -f \"/root/.ssh/known_hosts\" -R 192.168.30.34 > /dev/null 2>&1"
#define KEEP_ETHERNET_IP_ASSIGNED			""

#define GET_MPU_PRODUCTION_FILE_VER			"ls ./Flashing_Scripts/MPU_BIN/sbs_mb_rev_* |awk -F_ '{print $NF}' | tr . \" \" | awk '{print $1\".\"$2\".\"$3\".\"$4}'"
#define COPY_FW_UPDATE_FILE_TO_DUT			"timeout -k 1 50s scp -o StrictHostKeyChecking=no `ls -al ./Flashing_Scripts/MPU_BIN/sbs_mb_rev_* | awk '{print $9}'` root@192.168.30.34:/home/root/ > /dev/null 2>&1"
#define KILL_OLD_SCP_PROCESS_IF_ANY			"ps -aux |grep -aie scp |grep -aie MPU |awk '{print $2}'| xargs sudo kill -9"
#define GET_MD5SUM_OF_FW_UPDATE_FILE_ON_HOST		"md5sum `ls -al ./Flashing_Scripts/MPU_BIN/sbs_mb_rev_* | awk '{print $9}'` | awk '{print $1}'"
#define GET_MD5SUM_OF_FW_UPDATE_FILE_STORED_ON_HOST	"cat ./Flashing_Scripts/MPU_BIN/MD5Sum.txt | awk '{print $1}'"
#define GET_MD5SUM_OF_FW_UPDATE_FILE_ON_DUT		"echo \"###Host Machine:Production FW MD5Sum:$(command md5sum `ls -al /home/root/sbs_mb_rev_* | awk '{print $9}'` | awk '{print $1}')\""
#define INSTALL_FW_UPDATE_FILE_ON_DUT			"swupdate -i `ls -al /home/root/sbs_mb_rev_* | awk '{print $9}'` -v -k /etc/keys/public.pem && echo \"###Host Machine:Production FW Update:PASS\" || echo \"###Host Machine:Production FW Update:FAIL\""
#define VERIFY_FW_UPDATE_ON_DUT                         "fw_printenv is_ota_done |grep \"is_ota_done=y\" && echo \"###Host Machine:Production FW Update:PASS\" || echo \"###Host Machine:Production FW Update:FAIL\""
#define GET_PRODUCTION_FW_VER_DUT_MPU			"sleep 2 && echo \"###Host Machine:Production FW Version MPU:`cat /var/lib/config/fu_upgrade.xml | grep \"CurrentVersion\" | tr \"<>\" \"\\n\" | sed -n '3p' | awk '{ print $0 }'`\""
#define GET_PRODUCTION_FW_VER_DUT_MCU			"sleep 2 && echo \"###Host Machine:Production FW Version MCU:`cat /tmp/mcu_version`\""

#define FTP_MOUNT_ROOT_DIR                              "Drovs_Testjig"
//#define FTP_MOUNT_ROOT_DIR                              "testing"
#define FTP_SYSTEM_MOUNT     "/media/ftp" 
#define FTP_INTERNAL_IP      "192.168.1.93"
#define FTP_EXTERNAL_IP      "103.254.244.202"

#define FTP_USER      "vt_drov"
#define FTP_PASS      "IT#26008"

#define HOST_MACHINE_FIRMWARES_VERSION   "26.12.01"

#if 0
static const char *g_device_search_in_device_list[] = 
{
	"USB_Adapter_USB_Device",		//Barcode Scanner
	"FTDI_FT230X_Basic_UART",		//RS485
	//c "FTDI_TTL232R-3V3_",			//DUT UART
        //"Prolific_Technology_Inc.",                       //c - added
        "/dev/ttyUSB0",  //c -added - ori
        //"/dev/ttyACM0",  //c -added 
	//c "STMicroelectronics_STLINK",		//STM32 IB UART
        //c "STMicroelectronics_STM32_STLink",       //c - added
        "/dev/ttyACM0", //c - added - ori
        //"/dev/ttyUSB0", //c - added
	"Freescale Semiconductor, Inc. i.MX 6Solo/6DualLite SystemOnChip in RecoveryMode",		//A2A Cable for MPU Flashing
	"SEGGER J-Link PLUS",			//J-Link for MCU, BLE and Sub-1 GHz Modules Flashing
	NULL,
};
#endif

#if 1
static const char *g_device_search_in_device_list[] = 
{
	"USB_Adapter_USB_Device",		//Barcode Scanner
	"FTDI_FT230X_Basic_UART",		//RS485
	//c "FTDI_TTL232R-3V3_",			//DUT UART
        //"Prolific_Technology_Inc.",                       //c - added
        "/dev/ttyUSB0",  //c -added - ori
        //"/dev/ttyACM0",  //c -added 
	//c "STMicroelectronics_STLINK",		//STM32 IB UART
        //c "STMicroelectronics_STM32_STLink",       //c - added
        "/dev/ttyACM0", //c - added - ori
        //"/dev/ttyUSB0", //c - added
	"Freescale Semiconductor, Inc. i.MX 6Solo/6DualLite SystemOnChip in RecoveryMode",		//A2A Cable for MPU Flashing
	"SEGGER J-Link PLUS",			//J-Link for MCU, BLE and Sub-1 GHz Modules Flashing
	NULL,
};
#endif

typedef enum 
{
        TEST_ID_ALL_TEST = 0, // Add All the test cases, one by one
        TEST_ID_GREEN_LED_TEST = 1,
        TEST_ID_RED_LED_TEST = 2,
        TEST_ID_ECHO_BG22_TEST = 3,
        TEST_ID_BT_START_MG26_TEST = 4,
        TEST_ID_BT_STOP_MG26_TEST = 5,
        TEST_ID_PIR_MOTION_LOG_START_TEST = 6,
        TEST_ID_PIR_MOTION_LOG_STOP_TEST = 7,
        TEST_ID_PIR_START_TEST = 8,
        TEST_ID_PIR_STOP_TEST = 9,
        TEST_ID_VBATT_SNS_HW_REV_EN_TEST = 10,
        TEST_ID_VBATT_SNS_HW_REV_DIS_TEST = 11,
        TEST_ID_ETHERNET_TEST = 12,
        TEST_ID_FLASH_TEST = 13,
        TEST_ID_BT_START_BG22_TEST = 14,
        TEST_ID_BG22_RESET_TEST = 15,
        TEST_ID_BG22_FW_DOWNLOAD_SIGNAL_TEST = 16,
        TEST_ID_BG22_SLEEP_TEST = 17,
        TEST_ID_BG22_SLEEP_WAKEUP_TEST = 18,
        TEST_ID_BG22_RF_EN_TEST = 19,
        //c TEST_ID_ANALOG_SENSOR_TEST = 20,
        //c TEST_ID_POWER_SECTION_TEST = 21,
        TEST_ID_BG22_RF_DIS_TEST = 20,
        TEST_ID_RESERVED_1_TEST = 21,
        //TEST_ID_RESERVED_2_TEST = 22,
        MAX_TEST_ID = 22,//23,
        GET_TEST_MENU = 98,
        RUN_TESTS_AS_PER_ARGS = 99
} test_number_e;

#if (DEFAULT == 1)
        static const char *test_menu[MAX_TEST_ID] = 
        {
                "All components",
                "GPS",
                "LTE",
                "Wi-Fi",
                "BLE",
                "ZigBee",
                "Sub-1 GHz",
                "LoRa",
                "RTC Test",
                "Temperature Sensor",
                "Humidity Sensor",
                "SDCard",
                "Accelerometer",
                "PLC ABS",
                "RS485",
                "Ethernet",
                "Panel Mount USB",
                "CAN Bus",
                "LED Daughter Board",
                "GPIO Module",
                "Analog Sensors",
                "Power Section"
        };
#elif(GUI_EMENATE == 1)
        static const char *test_menu[MAX_TEST_ID] = 
        {
                "All components",
                "Green LED",
                "Red LED",
                "Echo RadioBoard",
                "BT Start MotherBoard",
                "BT Stop MotherBoard",
                "PIR Motion-log Start",
                "PIR Motion-log Stop",
                "PIR Start",
                "PIR Stop",
                "VBatt Sense HW Rev Enable",
                "VBatt Sense HW Rev Disable",
                "Ethernet",
                "Flash",
                "BT Start RadioBoard",
                "RadioBoard Reset",
                "RadioBoard FW Download Signal",
                "RadioBoard Sleep",
                "RadioBoard Sleep WakeUp",
                "RadioBoard RF Enable",
                "RadioBoard RF Disable",
                "Reserved_1",
               // "Reserved_2"
            //    "MG26 Fact Reset",
           //     "Reserve_0"
        };
#endif

typedef struct {
    char state;
    char prev_state;
} host_state_machine_t;

int is_DUT_pingable_over_eth(void);

#endif /* TJ_HOST_APP_H_ */

