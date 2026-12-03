#ifndef DBHANDLER_H
#define DBHANDLER_H

#include "TJ_Host_App.h"

//#define SQLITE_DB_INSTALL_CHECK			"sqlite3 --version > /dev/null 2>&1"
#define SQLITE_DB_INSTALL_CHECK				"/usr/bin/dpkg-query --show --showformat='${db:Status-Status}\n' 'sqlite3' |grep not"
//#define SQLITE_DB_INSTALL					"dpkg -i ./Packages/sqlite3_3.11.0-1ubuntu1_amd64.deb > /dev/null 2>&1"
#define SQLITE_DB_INSTALL					"yes | sudo apt-get install sqlite3 > /dev/null 2>&1"
//#define SQLITE_DB_BROWSER_INSTALL_CHECK	"dpkg -l |grep sqlitebrowser > /dev/null 2>&1"
#define SQLITE_DB_BROWSER_INSTALL_CHECK		"/usr/bin/dpkg-query --show --showformat='${db:Status-Status}\n' 'sqlitebrowser' |grep not"
//#define SQLITE_DB_BROWSER_INSTALL			"dpkg -i ./Packages/sqlitebrowser_3.7.0-1_amd64.deb > /dev/null 2>&1"
#define SQLITE_DB_BROWSER_INSTALL			"yes | sudo apt-get install sqlitebrowser > /dev/null 2>&1"

#define CURLFTPFS_INSTALL_CHECK				"/usr/bin/dpkg-query --show --showformat='${db:Status-Status}\n' 'curlftpfs' |grep not"
#define CURLFTPFS_INSTALL					"yes | sudo apt-get install curlftpfs > /dev/null 2>&1"

//c #define SQLITE_DB_FILE_LOCATION			"/usr/local/etc/Drov_ABO_TestJig/"
#define SQLITE_DB_FILE_LOCATION			"/usr/local/etc/Emanate_TestJig/"
#define SQLITE_DB_FILE_NAME				"test_results.db"
#define SQLITE_DB_FILE_NAME_LEN			50
#define SQLITE_DB_FILE_TEMP_LOCATION	"/tmp/"
#define SQLITE_DB_TABLE_NAME			"testjig_results"
#define SQLITE_DB_CONFIG_TABLE_NAME		"testjig_config"

#define SQLITE_DB_DELETE_PASSWORD		"Drovtestjig123"

#define SQL_DB_CONFIG_ID	1

// Database related variables size (with +1 for '\0' character)
#define SQL_DB_TEST_TIMESTAMP_SIZE		30
#define SQL_DB_PCBA_NUMBER_SIZE			11		// Barcode length + 1
#define SQL_DB_FW_VER_MAX_SIZE			13
#define SQL_DB_HW_VER_MAX_SIZE			10
//c #define SQL_DB_CELLULAR_IMEI_SIZE		16
#define SQL_DB_WIFI_MAC_SIZE			18
#define SQL_DB_TEST_TIME_BUF_LEN		30
#define SQL_DB_REMARK_BUF_LEN			8192
#define SQL_DB_TEST_RESULT_SIZE			6		//"PASS", "FAIL", "N.A." or "ABORT"
#if EXTRA_TEST_CASES
	#define SQL_DB_TEST_RESULTS_COUNT		(32)
#else
	#define SQL_DB_TEST_RESULTS_COUNT		(32 - 9)	//C		//Including Impedance, Voltage and Flashing results
#endif

typedef enum 
{
	IMPEDANCE_TEST 					= 0,
	VOLTAGE_TEST 					= 1,
/*	FLASHING = 2,
	USB_HOST_TEST = 3,
	DDR_TEST = 4,
	EMMC_TEST = 5,	*/
	GREEN_LED_TEST 					= 2,
	RED_LED_TEST					= 3,

	ECHO_BG22_TEST					= 4,
	BT_START_MG26_TEST				= 5,
	BT_STOP_MG26_TEST				= 6,
	PIR_MOTION_LOG_START_TEST		= 7,
	PIR_MOTION_LOG_STOP_TEST		= 8,
	PIR_START_TEST					= 9,
	PIR_STOP_TEST	 				= 10,

	VBATT_SNS_HW_REV_EN_TEST		= 11,
	VBATT_SNS_HW_REV_DIS_TEST		= 12,
	ETHERNET_TEST 					= 13,
	FLASH_TEST 						= 14,
	BT_START_BG22_TEST				= 15,
	
	BG22_RESET_TEST 				= 16,
	BG22_FW_DOWNLOAD_SIGNAL_TEST	= 17,
	BG22_SLEEP_TEST					= 18,
	BG22_SLEEP_WAKEUP_TEST 			= 19,
	BG22_RF_EN_TEST					= 20,

	BG22_RF_DIS_TEST 			= 21,

	RESERVED_1_TEST 			= 22,
	//RESERVED_2_TEST 			= 23,
	#if EXTRA_TEST_CASES
	CAMERA_POWER_TEST 			= 24,
	BRAKEPAD_TEST 				= 25,
	CLEARANCE_LIGHT_TEST 		= 26,
	ANALOG_SENSORS_TEST 		= 27,
	FUEL_GAUGE_TEST 			= 28,
	VEHICLE_POWER_TEST 			= 29,
	SOLAR_POWER_TEST 			= 30, 
	BATTERY_POWER_TEST 			= 31
	#endif
	//CONN_MODULE_POWER 			= 32,
	//PRODUCTION_FLASHING 		= 33
	//SQL_DB_TEST_RESULTS_COUNT
} test_results_index_e;

typedef enum {
	TEST_NOT_PERFORMED = 0,
	TEST_START,
	TEST_FAIL,
	TEST_PASS,
	TEST_ABORT
} test_results_value_e;

typedef struct {
	char Test_Conduct_Time[SQL_DB_TEST_TIMESTAMP_SIZE];
	char PCBA_Number[SQL_DB_PCBA_NUMBER_SIZE];
	char Testing_Firmware_Version[SQL_DB_FW_VER_MAX_SIZE];
	char Production_Firmware_Version[SQL_DB_FW_VER_MAX_SIZE];
	char Hardware_Revision[SQL_DB_HW_VER_MAX_SIZE];
	//c  char Cellular_IMEI[SQL_DB_CELLULAR_IMEI_SIZE];
	char WiFi_MAC[SQL_DB_WIFI_MAC_SIZE];
	char Total_Test_Time[SQL_DB_TEST_TIME_BUF_LEN];
	char Remarks[SQL_DB_REMARK_BUF_LEN];
	test_results_value_e Test_Results[SQL_DB_TEST_RESULTS_COUNT];
} db_buff_t;



static const char *NameOfTest[SQL_DB_TEST_RESULTS_COUNT] = 
{
	"Impedance_Test",
	"Voltage_Test",
	/*	"Testing_FW_Flashing",
	"USB_Host_Test",
	"DDR_Test",
	"eMMC_Test",	*/
	"Green_LED",
	"Red_LED",
	"Echo_RadioBoard",
	"BT_Start_MtherBoard",
	"BT_Stop_MotherBoard",
	"PIR_Motion_Log_Start",
	"PIR_Motion_Log_Stop",
	"PIR_Start",
	"PIR_Stop",
	"VBatt_Sense_HW_Rev_Enable",
	"VBatt_Sense_HW_Rev_Disable",
	"Ethernet",
	"Flash",
	"BT_Start_RadioBoard",
	"RadioBoard_Reset",
	"RadioBoard_FW_Download_Sig",
	"RadioBoard_Sleep",
	"RadioBoard_Sleep_WakeUp",
	"RadioBoard_RF_Enable",
	"RadioBoard_RF_Disable",
	"Reserved_1",
	//"Reserved_2_Test",
	#if EXTRA_TEST_CASES
	"Camera_Power_Test",
	"Brakepad_Test",
	"Clearance_Light_Test",
	"Analog_Sensors_Test",
	"Fuel_Gauge_Test",
	"Vehicle_Power_Test",
	"Solar_Power_Test",
	#endif
//	"Battery_Power_Test",
//	"Connectivity_Module_Power",
//	"Production_FW_Flashing",
};


#if 1 //c - myc
	#if EXTRA_TEST_CASES
	static const char *sqlite_db_table_query = " CREATE TABLE IF NOT EXISTS "SQLITE_DB_TABLE_NAME" (\
		Test_Conduct_Time TEXT PRIMARY KEY NOT NULL, \
		PCBA_Number TEXT NOT NULL, \
		Hardware_Revision TEXT, \
		Cellular_IMEI TEXT, \
		WiFi_MAC TEXT, \
		Total_Test_Time TEXT, \
		Impedance_Test TEXT, \
		Voltage_Test TEXT, \
		Green_LED_Test TEXT, \
		Red_LED_Test TEXT, \
		Echo_BG22_Test TEXT, \
		BT_Start_MG26_Test TEXT, \
		BT_Stop_MG26_Test TEXT, \
		PIR_Motion_Log_Start_Test TEXT, \
		PIR_Motion_Log_Stop_Test TEXT, \
		PIR_Start_Test TEXT, \
		PIR_Stop_Test TEXT, \
		VBatt_Sense_HW_Rev_En_Test TEXT, \
		VBatt_Sense_HW_Rev_Dis_Test TEXT, \
		Ethernet_Test TEXT, \
		Flash_Test TEXT, \
		RS485_Test TEXT, \
		BG22_Reset_Test TEXT, \
		BG22_FW_Download_Signal_Test TEXT, \
		BG22_Sleep_Test TEXT, \
		BG22_Sleep_WakeUp_Test TEXT, \
		BG22_RF_En_Test TEXT, \
		BG22_RF_Dis_Test TEXT, \
		Reserved_1_Test TEXT, \
		Reserved_2_Test TEXT,	\
		Camera_Power_Test TEXT, \
		Brakepad_Test TEXT, \
		Clearance_Light_Test TEXT, \
		Analog_Sensors_Test TEXT, \
		Fuel_Gauge_Test TEXT, \
		Vehicle_Power_Test TEXT, \
		Solar_Power_Test TEXT, \
		Battery_Power_Test TEXT, \
		Remarks TEXT)";
	#endif

	#if !EXTRA_TEST_CASES
		static const char *sqlite_db_table_query = " CREATE TABLE IF NOT EXISTS "SQLITE_DB_TABLE_NAME" (\
		Test_Conduct_Time TEXT PRIMARY KEY NOT NULL, \
		PCBA_Number TEXT NOT NULL, \
		Hardware_Revision TEXT, \
		WiFi_MAC TEXT, \
		Total_Test_Time TEXT, \
		Impedance_Test TEXT, \
		Voltage_Test TEXT, \
		Green_LED TEXT, \
		Red_LED TEXT, \
		Echo_RadioBoard TEXT, \
		BT_Start_MotherBoard TEXT, \
		BT_Stop_MotherBoard TEXT, \
		PIR_Motion_Log_Start TEXT, \
		PIR_Motion_Log_Stop TEXT, \
		PIR_Start TEXT, \
		PIR_Stop TEXT, \
		VBatt_Sense_HW_Rev_Enable TEXT, \
		VBatt_Sense_HW_Rev_Disable TEXT, \
		Ethernet TEXT, \
		Flash TEXT, \
		BT_Start_RadioBoard TEXT, \
		RadioBoard_Reset TEXT, \
		RadioBoard_FW_Download_Sig TEXT, \
		RadioBoard_Sleep TEXT, \
		RadioBoard_Sleep_WakeUp TEXT, \
		RadioBoard_RF_Enable TEXT, \
		RadioBoard_RF_Disable TEXT, \
		Reserved_1 TEXT, \
		Remarks TEXT)";
		//Reserved_2_Test TEXT,	\

		static const char *sqlite_db_table_config_query = " CREATE TABLE IF NOT EXISTS "SQLITE_DB_CONFIG_TABLE_NAME" (\
		Config_ID INT PRIMARY KEY NOT NULL, \
		TestJig_ID BIGINT NOT NULL, \
		Imp_And_Volt_Test INT, \
		Functional_Test INT, \
		All_Functional INT, \
		Green_LED INT, \
		Red_LED INT, \
		Echo_RadioBoard INT, \
		BT_Start_MotherBoard INT, \
		BT_Stop_MotherBoard INT, \
		PIR_Motion_Log_Start INT, \
		PIR_Motion_Log_Stop INT, \
		PIR_Start INT, \
		PIR_Stop INT, \
		VBatt_Sense_HW_Rev_Enable INT, \
		VBatt_Sense_HW_Rev_Disable INT, \
		Ethernet INT, \
		Flash INT, \
		BT_Start_RadioBoard INT, \
		RadioBoard_Reset INT, \
		RadioBoard_FW_Download_Sig INT, \
		RadioBoard_Sleep INT, \
		RadioBoard_Sleep_WakeUp INT, \
		RadioBoard_RF_Enable INT, \
		RadioBoard_RF_Disable INT, \
		Reserved_1 INT)";
	#endif
#endif

int InitDB(void);
int DeInitDB(void);
int InsertConfigsToDB(void);
int InsertResultsToDB(void);
int EditResultsInDB(char *condition_check, char *condition_value, char *property_name, char *new_value);
int ReadConfigsFromDB(void);
int ShowDB(void);
int CopyDB(char *dir_path);
int DeleteDB(void);
#if INTERNET_MUST
	int Block_on_no_connectivity(void);
#endif

#endif //DBHANDLER_H

