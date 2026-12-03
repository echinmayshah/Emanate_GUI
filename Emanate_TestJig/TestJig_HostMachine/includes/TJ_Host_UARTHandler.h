#ifndef TJ_HOST_UARTHANDLER_H_
#define TJ_HOST_UARTHANDLER_H_

#define IB_TTY_DEV 					"/dev/ttyUSB0"
#define DUT_TTY_DEV 				"/dev/ttyUSB1"
#define MAX_UART_BUF_SIZE			1024
#define UART_MSG_QUEUE_SIZE 		25
#define UART_MSQ_QUEUE_NAME 		"/uart_msg_queue"

#define IB_RESET_STR				"Interface Board Reset"

#define UART_MSG_START				"###"
#define UART_DEST_DUT				"ABO DUT"
#define UART_DEST_HM	 			"Host Machine"
#define UART_DEST_IB	 			"Interface Board"

#define MSG_SOURCE_DEF	 			0
#define MSG_SOURCE_IB	 			1
#define MSG_SOURCE_DUT	 			2

#define OPERATION_START 			"Test Start"
#define my_OPERATION_START          "r_START_FUN_TEST_STR_FROM_IB"
#define OPERATION_SUCCESSFUL		"PASS"
#define OPERATION_FAILED 			"FAIL"
#define HOST_INFO_STR	 			"HOST_INFO"

#define MSG_UART_FAIL				-1
#define MSG_UART_Xmitting            5

//c #define ALL_TEST_FAIL_STR			    "All Test FAIL"
//c #define ALL_TEST_PASS_STR			    "All Test PASS"
//#define ALL_TEST_DISABLED_STR			"All Test DISABLED"

#define DUT_GET_POS_STR				"GET POS"
#define DUT_IN_STR				    "DUT IN"
#define DUT_OUT_STR				    "DUT OUT"
#define DUT_POS_INV_STR				"DUT INVALID"

#define DUT_GET_LEVER_STR			"GET LEVER"
#define LEVER_UP_STR				"Lever UP"
#define LEVER_DOWN_STR				"Lever DOWN"
#define LEVER_INV_STR				"Lever Invalid"

//c #define TEST_START_STR				"Test Start"

//c #define IMP_AND_VOLT_TEST_NOT_TO_BE_DONE_STR	"I & V Test not to be done"
//c #define IMP_AND_VOLT_TEST_TO_BE_DONE_STR		"I & V Test to be done"
//c #define IMP_TEST_STR							"Impedance Test"
//c #define IMP_TEST_DEBUG_STR						"Impedance Debug"
#define IB_IMP_TEST					1
//c #define VOLT_TEST_STR				"Voltage Test"
//c #define VOLT_TEST_DEBUG_STR			"Voltage Debug"
#define IB_VOLT_TEST				2

//#define USB_HOST_TEST_STR			"USB Host"
//#define DDR_TEST_STR				"DDR"
//c #define EMMC_TEST_STR				"eMMC"

#if 0
#define GREEN_LED_TEST_STR				"GREEN_LED"
#define RED_LED_TEST_STR				"RED_LED"
#define ECHO_BG22_TEST_STR				"Echo_BG22"
#define BT_START_MG26_TEST_STR			"BT_START_MG26"
#define BT_STOP_MG26_TEST_STR			"BT_STOP_MG26"
#define PIR_MOTION_LOG_START_TEST_STR	"PIR_Motion_Log_Start"
#define PIR_MOTION_LOG_STOP_TEST_STR	"PIR_Motion_Log_Stop"
#define PIR_START_TEST_STR				"PIR Start"
#define PIR_STOP_TEST_STR				"PIR Stop"
#define VBATT_SNS_HW_REV_EN_TEST_STR	"VBatt Sense HW Rev En"
#define VBATT_SNS_HW_REV_DIS_TEST_STR	"VBatt Sense HW Rev Dis"
#define ETHERNET_TEST_STR				"Ethernet"
#endif


//c #define BG22_RF_EN_TEST_STR			        "BG22_RF_EN"
//c #define BG22_SLEEP_TEST_STR			        "BG22_Sleep"
//c #define BT_START_BG22_TEST_STR		        "BT_START_BG22"
#define ANALOG_SENSORS_TEST_STR			        "Analog Sensors"

//c #define BG22_FW_DOWNLOAD_SIGNAL_TEST_STR	"BG22_FW_Download_Signal"
#define VBATT_SNS_HW_REV_DIS_TEST_STR	        "VBatt Sense HW Rev Dis"

//c #define FLASH_TEST_STR				    "Flash"
//c #define BG22_RESET_TEST_STR			    "BG22_RESET"
//c #define BG22_SLEEP_WAKEUP_TEST_STR		"BG22_Sleep_WakeUp"
//c #define BG22_RF_DIS_TEST_STR			"BG22_RF_DIS"

//c #define RESERVED_1_TEST_STR			"Reserved_1"
//c #define RESERVED_2_TEST_STR			"Reserved_2"

#define CAMERA_POWER_TEST_STR			"Camera Power"
#define BRAKEPAD_TEST_STR				"Brakepad"
#define CLEARANCE_LIGHT_TEST_STR		"Clearance Light"
#define ABS_FAULT_TEST_STR				"ABS Fault"
#define POWER_SECTION_STR				"Power Section"
#define FUEL_GAUGE_TEST_STR				"Fuel Gauge"
#define VEHICLE_POWER_TEST_STR			"Vehicle Power"
#define LIGHT_POWER_TEST_STR			"Light Power"
#define SOLAR_POWER_TEST_STR			"Solar Power"
#define BATTERY_POWER_TEST_STR			"Battery Power"
//#define CONN_MODULE_POWER_STR			"Connectivity Module Power"

#define MCU_FW_VER_STR			"MCU_Firmware_Version"
#define FW_VER_STR				"Firmware Version"
#define HW_REV_STR				"Hardware Revision"
#define CELL_IMEI_NO_STR			"Cellular IMEI No."
#define WIFI_MAC_ADDR_STR			"WiFi MAC Addr."
#define BATTERY_VOLTAGE_STR			"Battery Voltage"

#define DUT_RETEST_STR				"DUT Retest"

//c #define TEST_COMPLETE_STR			"Test Complete"
#define TEST_COMPLETE				100

#define TEST_END_MISMATCH_HW_FW			99

#define STRAIN_GAUGE_STR			"Strain Gauge"
#define PRESSURE_SENSOR_STR 			"Pressure Sensor"

#define RS485_DATA_WRITE_STR 			"START RS485"
#define RS485_DATA_WRITE_MSG 			"RS485"
#define RS485_DATA_WRITE_RETRY 			30
#define RS485_DATA_READ_STR 			"Data Read"
#define RS485_DATA_READ_MSG 			"rs485"
#define RS485_HM_DATA_PASS		        "R_PASS"
#define RS485_DATA_READ_RETRY 			15

#define DUT_ETHERNET_IP_STR 			"MyIP"

#define DUT_PRODUCTION_FW_MD5SUM_STR		"Production FW MD5Sum"
#define DUT_PRODUCTION_FW_MD5SUM		    101
#define DUT_FW_UPDATE_STR			        "Production FW Update"
#define DUT_FW_UPDATE				        102
#define MPU_PRODUCTION_FW_VER_STR		    "Production FW Version MPU"
#define MPU_PRODUCTION_FW_VER			    103
#define MCU_PRODUCTION_FW_VER_STR		    "Production FW Version MCU"
#define MCU_PRODUCTION_FW_VER			    104

extern char c_str[MAX_TEST_ID][64]; 

//c - added - begin
#define c_START_FUN_TEST_STR_TO_IB		"c_Start_Fun_Test"			
#define r_START_FUN_TEST_STR_FROM_IB	"r_Start_Fun_Test_Ack"		


#define c_IMPEDANCE_TEST_STR_TO_IB		"c_IMPEDANCE_TEST"			
#define r_IMPEDANCE_TEST_STR_FROM_IB	"r_IMPEDANCE_TEST_Ack"	

#define c_VOLTAGE_TEST_STR_TO_IB		"c_VOLTAGE_TEST"			
#define r_VOLTAGE_TEST_STR_FROM_IB		"r_VOLTAGE_TEST_Ack"



//2nd to 10th - begin
#define c_GREEN_LED_TEST_STR_TO_IB					"c_GREEN_LED_TEST"			
#define r_GREEN_LED_TEST_STR_FROM_IB				"r_GREEN_LED_TEST_Ack"

#define c_RED_LED_TEST_STR_TO_IB					"c_RED_LED_TEST"			
#define r_RED_LED_TEST_STR_FROM_IB					"r_RED_LED_TEST_Ack"

#define c_ECHO_BG22_TEST_STR_TO_IB					"c_ECHO_BG22_TEST"			
#define r_ECHO_BG22_TEST_STR_FROM_IB				"r_ECHO_BG22_TEST_Ack"

#define c_BT_START_MG26_TEST_STR_TO_IB				"c_BT_START_MG26_TEST"	
#define r_BT_START_MG26_TEST_STR_FROM_IB			"r_BT_START_MG26_TEST_Ack"

#define c_BT_STOP_MG26_TEST_STR_TO_IB				"c_BT_STOP_MG26_TEST"		
#define r_BT_STOP_MG26_TEST_STR_FROM_IB				"r_BT_STOP_MG26_TEST_Ack"

#define c_PIR_MOTION_LOG_START_TEST_STR_TO_IB		"c_PIR_MOTION_LOG_START_TEST"			
#define r_PIR_MOTION_LOG_START_TEST_STR_FROM_IB		"r_PIR_MOTION_LOG_START_TEST_Ack"

#define c_PIR_MOTION_LOG_STOP_TEST_STR_TO_IB		"c_PIR_MOTION_LOG_STOP_TEST"			
#define r_PIR_MOTION_LOG_STOP_TEST_STR_FROM_IB		"r_PIR_MOTION_LOG_STOP_TEST_Ack"

#define c_PIR_START_TEST_STR_TO_IB					"c_PIR_START_TEST"				
#define r_PIR_START_TEST_STR_FROM_IB				"r_PIR_START_TEST_Ack"

#define c_PIR_STOP_TEST_STR_TO_IB					"c_PIR_STOP_TEST"		
#define r_PIR_STOP_TEST_STR_FROM_IB					"r_PIR_STOP_TEST_Ack"
//2nd to 10th - end

//11th to 15th - begin
#define c_VBATT_SNS_HW_REV_EN_TEST_STR_TO_IB		"c_VBATT_SNS_HW_REV_EN_TEST"		
#define r_VBATT_SNS_HW_REV_EN_TEST_STR_FROM_IB		"r_VBATT_SNS_HW_REV_EN_TEST_Ack"

#define c_VBATT_SNS_HW_REV_DIS_TEST_STR_TO_IB		"c_VBATT_SNS_HW_REV_DIS_TEST"			
#define r_VBATT_SNS_HW_REV_DIS_TEST_STR_FROM_IB		"r_VBATT_SNS_HW_REV_DIS_TEST_Ack"

#define c_ETHERNET_TEST_STR_TO_IB					"c_ETHERNET_TEST"		
#define r_ETHERNET_TEST_STR_FROM_IB					"r_ETHERNET_TEST_Ack"

#define c_FLASH_TEST_STR_TO_IB				        "c_FLASH_TEST"				
#define r_FLASH_TEST_STR_FROM_IB				    "r_FLASH_TEST_Ack"

#define c_BT_START_BG22_TEST_STR_TO_IB				"c_BT_START_BG22_TEST"		
#define r_BT_START_BG22_TEST_STR_FROM_IB			"r_BT_START_BG22_TEST_Ack"
//11th to 15th - end

//16th to 20th - begin
#define c_BG22_RESET_TEST_STR_TO_IB				        "c_BG22_RESET_TEST"		
#define r_BG22_RESET_TEST_STR_FROM_IB			        "r_BG22_RESET_TEST_Ack"

#define c_BG22_FW_DOWNLOAD_SIGNAL_TEST_STR_TO_IB		"c_BG22_FW_DOWNLOAD_SIGNAL_TEST"		
#define r_BG22_FW_DOWNLOAD_SIGNAL_TEST_STR_FROM_IB		"r_BG22_FW_DOWNLOAD_SIGNAL_TEST_Ack"

#define c_BG22_SLEEP_TEST_STR_TO_IB					    "c_BG22_SLEEP_TEST"		
#define r_BG22_SLEEP_TEST_STR_FROM_IB				    "r_BG22_SLEEP_TEST_Ack"

#define c_BG22_SLEEP_WAKEUP_TEST_STR_TO_IB			    "c_BG22_SLEEP_WAKEUP_TEST"		
#define r_BG22_SLEEP_WAKEUP_TEST_STR_FROM_IB		    "r_BG22_SLEEP_WAKEUP_TEST_Ack"

#define c_BG22_RF_EN_TEST_STR_TO_IB				        "c_BG22_RF_EN_TEST"		
#define r_BG22_RF_EN_TEST_STR_FROM_IB			        "r_BG22_RF_EN_TEST_Ack"
//16th to 20th - end

//21st to 25th - begin
#define c_BG22_RF_DIS_TEST_STR_TO_IB	                "c_BG22_RF_DIS_TEST"		
#define r_BG22_RF_DIS_TEST_STR_FROM_IB			        "r_BG22_RF_DIS_TEST_Ack"
//21stth to 25th - end

//c - added - end
 				
	 		

int InitMsgQueue(void);
int DeInitMsgQueue(void);
void *ReceiveDUTMsgOnUART(void*);
#if DUT_EN
    int SendDUTMsgOnUART(char*, int);
#endif
void *ReceiveIBMsgOnUART(void*);
int SendIBMsgOnUART(char*, int);
int ReceiveMsgFromQueue(char*);

#endif /* TJ_HOST_UARTHANDLER_H_ */

