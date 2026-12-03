#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <time.h>
#include <sqlite3.h>

#include "TJ_Host_DBHandler.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_GUIHandler.h"
#include "TJ_Host_DebugLogHandler.h"

#define BUF_SIZE 2048
#define DB_BUF_SIZE 2048

char g_configs_available = FALSE;
char *g_err_msg = NULL;
sqlite3 *g_test_results_db = NULL;
db_buff_t g_test_results_to_db = {0};

extern int g_testjig_id;
extern char g_do_imp_and_volt_testing;
// c extern char g_do_dut_testing_fw_flashing;
extern char g_do_functional_testing;
extern char g_do_functional_testing_items_selection;
extern char g_do_dut_retest;
// c extern char g_do_dut_production_fw_flashing;
extern char g_open_gui;
extern char g_funct_test_menu_selected_items[MAX_TEST_ID];
extern gui_test_cmd_t g_gui_resp;
extern char g_uniq_tid[5];
char cmd[BUF_SIZE] = {0};

int InitDB(void)
{
	char db_file[BUF_SIZE] = {0};
	int rc = 0;
	// char cli_response_buff[BUF_SIZE] = {0};

	// CLIRequest(SQLITE_DB_INSTALL_CHECK, cli_response_buff, BUF_SIZE);
	// if(!strstr(cli_response_buff, "sqlite3"))
	rc = system(SQLITE_DB_INSTALL_CHECK);
	if (rc == 0)
	{
		if (g_open_gui)
		{
			GUIPublishUserAction("Installing Database tool, please wait...", TRUE);
		}
		CLIPrint(INFO, "Installing Database tool rc:%d\n", rc);
		rc = system(SQLITE_DB_INSTALL);
		if (rc)
		{
			if (g_open_gui)
			{
				GUIPublishUserStatus("---Database tool not installed!---");
				GUIPublishUserAction("Make sure Internet connection is available\nInstall using (for Ubuntu):\nsudo apt-get install sqlite3", TRUE);
			}
			CLIPrint(ERROR, "---Database tool not installed!--- rc:%d\n\n", rc);
			CLIPrint(WARNING, "Make sure Internet connection is available\n");
			CLIPrint(INFO, "Install using (for Ubuntu):\nsudo apt-get update\nsudo apt-get install sqlite3\n\n");
			return FALSE;
		}

		if (g_open_gui)
		{
			GUIPublishUserAction(" ", FALSE);
		}
	}

	// CLIRequest(SQLITE_DB_BROWSER_INSTALL_CHECK, cli_response_buff, BUF_SIZE);
	// if(!strstr(cli_response_buff, "sqlitebrowser"))
	rc = system(SQLITE_DB_BROWSER_INSTALL_CHECK);
	if (rc == 0)
	{
		if (g_open_gui)
		{
			GUIPublishUserAction("Installing Database browser tool, please wait...", TRUE);
		}
		CLIPrint(INFO, "Installing Database browser tool rc:%d\n", rc);
		rc = system(SQLITE_DB_BROWSER_INSTALL);
		if (rc)
		{
			if (g_open_gui)
			{
				GUIPublishUserStatus("---Database browser tool not installed!---");
				GUIPublishUserAction("Make sure Internet connection is available\nInstall using (for Ubuntu):\nsudo apt-get install sqlitebrowser", TRUE);
			}
			CLIPrint(ERROR, "---Database browser tool not installed!--- rc:%d\n\n", rc);
			CLIPrint(WARNING, "Make sure Internet connection is available\n");
			CLIPrint(INFO, "Install using (for Ubuntu):\nsudo apt-get update\nsudo apt-get install sqlitebrowser\n\n");
			return FALSE;
		}

		if (g_open_gui)
		{
			GUIPublishUserAction(" ", FALSE);
		}
	}

	DIR *dir = opendir(SQLITE_DB_FILE_LOCATION);
	if (ENOENT == errno && !dir)
	{
		if (system("mkdir -p " SQLITE_DB_FILE_LOCATION) != 0)
		{
			if (g_open_gui)
			{
				GUIPublishUserStatus("Cannot create database file directory!");
			}
			CLIPrint(ERROR, "Cannot create database file directory!\n");
			return FALSE;
		}
	}
	else if (!dir)
	{
		if (g_open_gui)
		{
			GUIPublishUserStatus("Error openning database file directory!");
		}
		CLIPrint(ERROR, "Error openning database file directory!\n");
		return FALSE;
	}
	closedir(dir);

	sprintf(db_file, "%s%s", SQLITE_DB_FILE_LOCATION, SQLITE_DB_FILE_NAME);
	if (sqlite3_open(db_file, &g_test_results_db) != SQLITE_OK)
	{
		printf("Cannot open database: %s\n", sqlite3_errmsg(g_test_results_db));
		sqlite3_close(g_test_results_db);

		return FALSE;
	}
	else
	{
		printf("Opened database successfully: %s\n", db_file);
	}

	if (sqlite3_exec(g_test_results_db, sqlite_db_table_query, 0, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_0 \n"); // c
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);
		sqlite3_close(g_test_results_db);

		return FALSE;
	}

	if (sqlite3_exec(g_test_results_db, sqlite_db_table_config_query, 0, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_1 \n"); // c
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);
		sqlite3_close(g_test_results_db);

		return FALSE;
	}

	rc = system(CURLFTPFS_INSTALL_CHECK);
	if (rc == 0)
	{
		if (g_open_gui)
		{
			GUIPublishUserAction("Installing FTP mounting tool, please wait...", TRUE);
		}
		CLIPrint(INFO, "Installing FTP mounting tool rc:%d\n", rc);
		rc = system(CURLFTPFS_INSTALL);
		if (rc)
		{
			if (g_open_gui)
			{
				GUIPublishUserStatus("---FTP mounting tool not installed!---");
				GUIPublishUserAction("Make sure Internet connection is available\nInstall using (for Ubuntu):\nsudo apt-get install curlftpfs", TRUE);
			}
			CLIPrint(ERROR, "---FTP mounting tool not installed!--- rc:%d\n\n", rc);
			CLIPrint(WARNING, "Make sure Internet connection is available\n");
			CLIPrint(INFO, "Install using (for Ubuntu):\nsudo apt-get update\nsudo apt-get install curlftpfs\n\n");
			return FALSE;
		}

		if (g_open_gui)
		{
			GUIPublishUserAction(" ", FALSE);
		}
	}

	memset(&g_test_results_to_db, 0, sizeof(g_test_results_to_db));

	return TRUE;
}

int DeInitDB(void)
{
	sqlite3_close(g_test_results_db);
	return TRUE;
}

int InsertConfigsToDB(void)
{
	char db_buff[DB_BUF_SIZE] = {0};

	sprintf(db_buff, "DELETE FROM %s WHERE Config_ID = %d;",
			SQLITE_DB_CONFIG_TABLE_NAME,
			SQL_DB_CONFIG_ID);

	if (sqlite3_exec(g_test_results_db, db_buff, 0, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_2 \n"); // c
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);
	}

	sprintf(db_buff, "INSERT INTO %s VALUES(%d, %d, %d, %d",
			SQLITE_DB_CONFIG_TABLE_NAME,
			SQL_DB_CONFIG_ID,
			g_testjig_id,
			(g_do_imp_and_volt_testing == 'y' || g_do_imp_and_volt_testing == 'Y') ? 1 : 0,
			(g_do_functional_testing == 'y' || g_do_functional_testing == 'Y') ? 1 : 0);

	for (int funct_test_config = 0; funct_test_config < sizeof(g_funct_test_menu_selected_items); funct_test_config++)
	{
		strcat(db_buff, g_funct_test_menu_selected_items[funct_test_config] ? ", 1" : ", 0");
	}
	strcat(db_buff, ");");

	if (sqlite3_exec(g_test_results_db, db_buff, 0, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_3 \n"); // c - hitted
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);

		return FALSE;
	}

	return TRUE;
}

int InsertResultsToDB(void)
{
	char db_buff[DB_BUF_SIZE] = {0};

	if (strlen(g_test_results_to_db.Test_Conduct_Time) == 0)
	{
		return FALSE;
	}

#if 0 - oc
	sprintf(db_buff, "INSERT INTO %s VALUES('%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s'", 
		SQLITE_DB_TABLE_NAME,
		g_test_results_to_db.Test_Conduct_Time,
		strlen(g_test_results_to_db.PCBA_Number)?g_test_results_to_db.PCBA_Number:"N.A.",
		strlen(g_test_results_to_db.Testing_Firmware_Version)?g_test_results_to_db.Testing_Firmware_Version:"N.A.",
		strlen(g_test_results_to_db.Production_Firmware_Version)?g_test_results_to_db.Production_Firmware_Version:"N.A.",
		strlen(g_test_results_to_db.Hardware_Revision)?g_test_results_to_db.Hardware_Revision:"N.A.",
		strlen(g_test_results_to_db.Cellular_IMEI)?g_test_results_to_db.Cellular_IMEI:"N.A.",
		strlen(g_test_results_to_db.WiFi_MAC)?g_test_results_to_db.WiFi_MAC:"N.A.",
		strlen(g_test_results_to_db.Total_Test_Time)?g_test_results_to_db.Total_Test_Time:"N.A.");
#endif

#if 0 // c - 2026.12.01
	sprintf(db_buff, "INSERT INTO %s VALUES('%s', '%s', '%s', '%s', '%s', '%s'", 
		SQLITE_DB_TABLE_NAME,
		g_test_results_to_db.Test_Conduct_Time,
		strlen(g_test_results_to_db.PCBA_Number)?g_test_results_to_db.PCBA_Number:"N.A.",
		strlen(g_test_results_to_db.Hardware_Revision)?g_test_results_to_db.Hardware_Revision:"N.A.",
		strlen(g_test_results_to_db.Cellular_IMEI)?g_test_results_to_db.Cellular_IMEI:"N.A.",
		strlen(g_test_results_to_db.WiFi_MAC)?g_test_results_to_db.WiFi_MAC:"N.A.",
		strlen(g_test_results_to_db.Total_Test_Time)?g_test_results_to_db.Total_Test_Time:"N.A.");
#endif

#if 1 // c - 2026.12.01
	sprintf(db_buff, "INSERT INTO %s VALUES('%s', '%s', '%s', '%s', '%s'",
			SQLITE_DB_TABLE_NAME,
			g_test_results_to_db.Test_Conduct_Time,
			strlen(g_test_results_to_db.PCBA_Number) ? g_test_results_to_db.PCBA_Number : "N.A.",
			strlen(g_test_results_to_db.Hardware_Revision) ? g_test_results_to_db.Hardware_Revision : "N.A.",
			strlen(g_test_results_to_db.WiFi_MAC) ? g_test_results_to_db.WiFi_MAC : "N.A.",
			strlen(g_test_results_to_db.Total_Test_Time) ? g_test_results_to_db.Total_Test_Time : "N.A.");
#endif

	for (int test = 0; test < SQL_DB_TEST_RESULTS_COUNT; test++)
	{
		if (g_test_results_to_db.Test_Results[test] == TEST_NOT_PERFORMED)
		{
			strcat(db_buff, ", 'N.A.'");
			// printf("[%d : 'N.A.']\n", test);
		}
		else if (g_test_results_to_db.Test_Results[test] == TEST_PASS)
		{
			strcat(db_buff, ", 'PASS'");
			// printf("[%d : 'PASS']\n", test);
		}
		else if (g_test_results_to_db.Test_Results[test] == TEST_FAIL)
		{
			strcat(db_buff, ", 'FAIL'");
			// printf("[%d : 'FAIL']\n", test);
		}
		else if (g_test_results_to_db.Test_Results[test] == TEST_ABORT)
		{
			strcat(db_buff, ", 'ABORT'");
		}
		else
		{
			strcat(db_buff, ", 'N.A.'");
			// printf("[%d : 'N.A.1']\n", test);
		}
	}

	strcat(db_buff, ", '");
	strcat(db_buff, g_test_results_to_db.Remarks);
	strcat(db_buff, "');");

	// printf("QUERY: [%s]\n", db_buff);
	if (sqlite3_exec(g_test_results_db, db_buff, 0, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_4 \n"); // c - hitted
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);

		return FALSE;
	}

	return TRUE;
}

int EditResultsInDB(char *condition_check, char *condition_value, char *property_name, char *new_value)
{
	char db_buff[DB_BUF_SIZE] = {0};

	snprintf(db_buff, DB_BUF_SIZE, "UPDATE %s SET %s = '%s' WHERE %s = '%s';",
			 SQLITE_DB_TABLE_NAME,
			 property_name,
			 new_value,
			 condition_check,
			 condition_value);

	if (sqlite3_exec(g_test_results_db, db_buff, 0, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_5 \n"); // c
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);

		return FALSE;
	}

	return TRUE;
}

int DBReadCallback(void *not_used, int argc, char **argv, char **column_name)
{
	static const char *const functional_config_columns[MAX_TEST_ID] =
	{
		"All_Functional",
		"Green_LED",
		"Red_LED",
		"Echo_RadioBoard",
		"BT_Start_MotherBoard",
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
		"Reserved_1"
	};

	if (argc <= 0)
	{
		return 0;
	}
	g_configs_available = TRUE;

	for (int i = 0; i < argc; i++)
	{
		const char *value = argv[i] != NULL ? argv[i] : "0";

		if (strcmp(column_name[i], "TestJig_ID") == 0)
		{
			g_testjig_id = atoi(value);
			memset(g_uniq_tid, '\0', sizeof(g_uniq_tid));
			sprintf(g_uniq_tid, "%04d", g_testjig_id);
			printf("%s : %d\n", column_name[i], g_testjig_id);
		}
		else if (strcmp(column_name[i], "Imp_And_Volt_Test") == 0
			|| strcmp(column_name[i], "Do_Imp_And_Volt_Test") == 0)
		{
			g_do_imp_and_volt_testing = atoi(value) ? 'y' : 'n';
			printf("%s : %c\n", column_name[i], g_do_imp_and_volt_testing);
		}
#if TO_REMOVE_FLASHING_N_OTHER
		else if (strstr(column_name[i], "Do_Testing_FW_Flashing"))
		{
			if (!strcmp(argv[i], "0"))
			{
				g_do_dut_testing_fw_flashing = 'n';
			}
			else if (!strcmp(argv[i], "1"))
			{
				g_do_dut_testing_fw_flashing = 'y';
			}
			printf("%s : %c\n", column_name[i], g_do_dut_testing_fw_flashing);
		}
		else if (strstr(column_name[i], "Do_Production_FW_Flashing"))
		{
			if (!strcmp(argv[i], "0"))
			{
				g_do_dut_production_fw_flashing = 'n';
			}
			else if (!strcmp(argv[i], "1"))
			{
				g_do_dut_production_fw_flashing = 'y';
			}
			printf("%s : %c\n", column_name[i], g_do_dut_production_fw_flashing);
		}
#endif
		else if (strcmp(column_name[i], "Functional_Test") == 0
			|| strcmp(column_name[i], "Do_Functional_Test") == 0)
		{
			g_do_functional_testing = atoi(value) ? 'y' : 'n';
			printf("%s : %c\n", column_name[i], g_do_functional_testing);
		}
		else
		{
			for (int test = 0; test < MAX_TEST_ID; test++)
			{
				if (strcmp(column_name[i], functional_config_columns[test]) == 0)
				{
					g_funct_test_menu_selected_items[test] = atoi(value) != 0;
					break;
				}
			}
		}
	}

	return 0;
}

int ReadConfigsFromDB(void)
{
	g_configs_available = FALSE;
	memset(g_funct_test_menu_selected_items, FALSE, sizeof(g_funct_test_menu_selected_items));

	if (sqlite3_exec(g_test_results_db, "SELECT * FROM " SQLITE_DB_CONFIG_TABLE_NAME ";", DBReadCallback, 0, &g_err_msg) != SQLITE_OK)
	{
#if MY_DEBUG
		CLIPrint(0, "\t\t myDebug_sqlite3_Err_6 \n"); // c
#endif

		printf("SQL error: %s\n", g_err_msg);
		sqlite3_free(g_err_msg);

		return FALSE;
	}

	return g_configs_available;
}

int ShowDB(void)
{

	sprintf(cmd, "sudo cp -f \"%s%s\" \"%s%s\"", SQLITE_DB_FILE_LOCATION, SQLITE_DB_FILE_NAME, SQLITE_DB_FILE_TEMP_LOCATION, SQLITE_DB_FILE_NAME);
	if (system(cmd) != 0)
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Show Database", "Preparing Databse to show... Please wait", "Go to Main Menu", NULL, 5);
			sleep(6);
		}
		CLIPrint(ERROR, "Preparing Databse to show... Please wait\n");
		// return FALSE;
	}
	sleep(1);

	sprintf(cmd, "sudo %s \"%s%s\"", "sqlitebrowser", SQLITE_DB_FILE_TEMP_LOCATION, SQLITE_DB_FILE_NAME);
	if (system(cmd) != 0)
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Show Database", "Cannot open the Database file for display!", "Go to Main Menu", NULL, 5);
			sleep(6);
		}
		CLIPrint(ERROR, "Cannot open the Database file for display!\n");
		return FALSE;
	}
	sleep(1);

	sprintf(cmd, "rm \"%s%s\"", SQLITE_DB_FILE_TEMP_LOCATION, SQLITE_DB_FILE_NAME);
	if (system(cmd) != 0)
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Show Database", "Cannot delete the temporary Database file!", "Go to Main Menu", NULL, 5);
			sleep(6);
		}
		CLIPrint(ERROR, "Cannot delete the temporary Database file!\n");
		return FALSE;
	}

	return TRUE;
}

int CopyDB(char *dir_path)
{
	char temp[512] = {0};
	char curr_time_stamp[SQL_DB_TEST_TIMESTAMP_SIZE] = {0};
	time_t rawtime;
	struct tm *timenow;

	time(&rawtime);
	timenow = localtime(&rawtime);
	strftime(curr_time_stamp, sizeof(curr_time_stamp), "%Y-%b-%d_%H-%M-%S", timenow);

	if (dir_path != NULL)
	{
		DIR *dir = opendir(dir_path);
		if (dir)
		{
			CLIPrint(INFO, "Directory already exists!\n");
			closedir(dir);
		}
		else if (ENOENT == errno)
		{
			CLIPrint(INFO, "Directory does not exists!\n");
			printf("Creating directory : %s\n", dir_path);

			sprintf(cmd, "sudo mkdir -p %s", dir_path);

			if (system(cmd) != 0)
			{
				if (g_open_gui)
				{
					GUIPublishMsgWithYesNoPopup("Database Copy", "Cannot create new directory for the database file!", "Go to Main Menu", NULL, 5);
					sleep(6);
				}
				CLIPrint(ERROR, "Cannot create new directory for the database file!\n");
				return FALSE;
			}
		}
	}

	memset(cmd, '\0', sizeof(cmd));
	sprintf(cmd, "sudo cp %s%s %s/%d_%s_%s && sqlite3 -header -csv %s%s \"select * from testjig_results;\" > %s/%d_%s_test_results.csv",
			SQLITE_DB_FILE_LOCATION,
			SQLITE_DB_FILE_NAME,
			dir_path,
			g_testjig_id,
			curr_time_stamp,
			SQLITE_DB_FILE_NAME,
			SQLITE_DB_FILE_LOCATION,
			SQLITE_DB_FILE_NAME,
			dir_path,
			g_testjig_id,
			curr_time_stamp);
	if (system(cmd) != 0)
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Database copy", "Cannot copy the Database file to the required location!", "Go to Main Menu", NULL, 5);
			sleep(6);
		}
		CLIPrint(ERROR, "Cannot copy the Database file to the required location!\n");
		return FALSE;
	}

	sleep(2);

	memset(cmd, '\0', sizeof(cmd));
	sprintf(cmd, "cd %s/Debug_Logs/ && zip -r %s/%d_%s_test_logs.zip * > /dev/null 2>&1 && sync && cd - > /dev/null 2>&1",
			SQLITE_DB_FILE_LOCATION,
			dir_path,
			g_testjig_id,
			curr_time_stamp);
	if (system(cmd) != 0)
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Database Copy", "Cannot copy the Debug zip file to the required location!", "Go to Main Menu", NULL, 5);
			sleep(6);
		}
		CLIPrint(ERROR, "Cannot copy the Debug zip file to the required location!\n");
		return FALSE;
	}
	else
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Database Copy", "Copy Successful!", "Go to Main Menu", NULL, 3);
			sleep(4);
		}
	}

	memset(temp, '\0', sizeof(temp));
	sprintf(temp, "%s/%d_%s_%s", dir_path, g_testjig_id, curr_time_stamp, SQLITE_DB_FILE_NAME);
	int ret = ftp_push_testjig_report(g_uniq_tid, SQLITE_DB_FILE_NAME, temp);
	switch (ret)
	{
	case -1:
		CLIPrint(INFO, "Failed to connect FTP server... report upload failed!!!\n");
		break;
	case 0:
		CLIPrint(INFO, "Uploaded report to FTP server...\n");
		break;
	case 1:
		CLIPrint(INFO, "Directory create stage Level Fail... report upload fail!!!\n");
		break;
	case 2:
		CLIPrint(INFO, "copy failed or file already present... report upload fail!!!\n");
		break;
	case 3:
		CLIPrint(INFO, "Buffer Overflow... report upload fail!!!\n");
		break;
	default:
		CLIPrint(INFO, "Unknown Error... report upload fail!!!\n");
		break;
	}

	memset(cmd, '\0', sizeof(cmd));
	sprintf(cmd, "cd %s/Debug_Logs/ && zip -r %s/%s_cbackup_%s_test_data.zip * > /dev/null 2>&1 && sync && cd - > /dev/null 2>&1",
			SQLITE_DB_FILE_LOCATION,
			"/tmp/",
			g_uniq_tid,
			curr_time_stamp);
	if (system(cmd) == 0)
	{
		memset(temp, '\0', sizeof(temp));
		sprintf(temp, "%s/%s_cbackup_%s_test_data.zip",
				"/tmp/",
				g_uniq_tid,
				curr_time_stamp);
		memset(cmd, '\0', sizeof(cmd));
		sprintf(cmd, "%s_cbackup_%s_test_data.zip", g_uniq_tid, curr_time_stamp);
		ret = ftp_push_testjig_report(g_uniq_tid, cmd, temp);
		switch (ret)
		{
		case -1:
			CLIPrint(INFO, "Failed to connect FTP server... upload backup failed!!!\n");
			break;
		case 0:
			CLIPrint(INFO, "Uploaded backup File to FTP server...\n");
			break;
		case 1:
			CLIPrint(INFO, "Directory create stage level Fail... upload backup fail!!!\n");
			break;
		case 2:
			CLIPrint(INFO, "copy failed or file already present... upload backup fail!!!\n");
			break;
		case 3:
			CLIPrint(INFO, "Buffer Overflow... upload backup fail!!!\n");
			break;
		default:
			CLIPrint(INFO, "Unknown Error... upload backup fail!!!\n");
			break;
		}
	}

	return TRUE;
}

#if INTERNET_MUST
int Block_on_no_connectivity(void)
{
	char input[BUF_SIZE] = {0};
	static int is_admin = 0;
	int is_ping_working = 0;
	// int rc = 0;

	FILE *fp = NULL;

	fp = popen("ping -c 1 -W 2 google.com |grep -aie \" 0% packet loss\" |wc -l", "r");
	if (fp != NULL)
	{
		if (fscanf(fp, "%d", &is_ping_working))
		{
			;
		}
		pclose(fp);
		fp = NULL;
	}

	// rc = WEXITSTATUS(system("ping -c 1 -W 2 google.com |grep -aie packet |grep '0%'"));
	if (is_ping_working)
	{
		CLIPrint(INFO, "Internet Ping Success (%d)\n", is_ping_working);
		return TRUE;
	}
	else
	{
		CLIPrint(ERROR, "Internet Ping Failed! (%d)\n", is_ping_working);
		GUIPublishUserAction("Please Connect the system to the Internet", TRUE);
		GUIPublishUserStatus("Hint: Proceed with admin password OR Connect to the Internet and Do Ping Test");
	}

	while (!is_admin)
	{

		if (g_open_gui)
		{
			GUIPublishTextInputPopup("Bypass Internet", "Enter password to proceed without active internet: ", "Continue", "Ping Test", 0);
			ReadFromGUISocket(&g_gui_resp);
			gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
			if (app_cmd->info_id == RESPONSE_OF_TEXT_INPUT_POPUP)
			{
				if (app_cmd->info_int)
				{
					strcpy(input, app_cmd->info_msg);
					if (!strcmp(input, SQLITE_DB_DELETE_PASSWORD))
					{
						CLIPrint(INFO, "Valid Password\n");
						is_admin = 1;
					}
					else
					{
						if (g_open_gui)
						{
							GUIPublishMsgWithYesNoPopup("Bypass Internet", "Invalid Password!", "Go to Main Menu", NULL, 120);
						}
						CLIPrint(ERROR, "Invalid Password!\n");
					}
				}
				else
				{
					fp = popen("ping -c 1 -W 2 google.com |grep -aie \" 0% packet loss\" |wc -l", "r");
					if (fp != NULL)
					{
						if (fscanf(fp, "%d", &is_ping_working))
						{
							;
						}
						pclose(fp);
						fp = NULL;
					}
					// rc = WEXITSTATUS(system("ping -c 1 -W 2 google.com"));
					if (is_ping_working)
					{
						CLIPrint(INFO, "Internet Ping Success\n");
						if (g_open_gui)
						{
							GUIPublishMsgWithYesNoPopup("Ping Test", "Internet Ping Succeed", "Go to Main Menu", NULL, 1);
						}
						return TRUE;
					}
					else
					{
						if (g_open_gui)
						{
							GUIPublishMsgWithYesNoPopup("Ping Test", "Internet Ping Failed!", "Go to Main Menu", NULL, 1);
						}
						CLIPrint(ERROR, "Internet Ping Failed!\n");
						GUIPublishUserStatus("Hint: Proceed with admin password OR Connect to the Internet and Do Ping Test");
					}
				}
			}
		}
		else
		{
			CLIPrint(INPUT, "Enter password to proceed without active internet: ");
			if (scanf("%s", input))
				;
		}
		sleep(2);
	}
	return TRUE;
}
#endif

int DeleteDB(void)
{
	char db_buff[DB_BUF_SIZE] = {0};
	char input[BUF_SIZE] = {0};

	if (g_open_gui)
	{
		GUIPublishTextInputPopup("User Verification", "Enter password to delete the result Database:", "Continue", "Go Back", 0);
		ReadFromGUISocket(&g_gui_resp);
		gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
		if (app_cmd->info_id == RESPONSE_OF_TEXT_INPUT_POPUP)
		{
			if (app_cmd->info_int)
			{
				strcpy(input, app_cmd->info_msg);
			}
			else
			{
				return TRUE;
			}
		}
	}
	else
	{
		CLIPrint(INPUT, "Enter password to delete the result Database: ");
		if (scanf("%s", input))
			;
	}
	if (!strcmp(input, SQLITE_DB_DELETE_PASSWORD))
	{
		sprintf(db_buff, "DROP TABLE IF EXISTS %s;",
				SQLITE_DB_TABLE_NAME);

		if (sqlite3_exec(g_test_results_db, db_buff, 0, 0, &g_err_msg) != SQLITE_OK)
		{
#if MY_DEBUG
			CLIPrint(0, "\t\t myDebug_sqlite3_Err_7 \n"); // c
#endif

			printf("SQL error: %s\n", g_err_msg);
			sqlite3_free(g_err_msg);

			return FALSE;
		}

		if (sqlite3_exec(g_test_results_db, sqlite_db_table_query, 0, 0, &g_err_msg) != SQLITE_OK)
		{
#if MY_DEBUG
			CLIPrint(0, "\t\t myDebug_sqlite3_Err_8 \n"); // c
#endif

			printf("SQL error: %s\n", g_err_msg);
			sqlite3_free(g_err_msg);

			return FALSE;
		}

		memset(input, '\0', BUF_SIZE);
		sprintf(input, "rm -rf %s/Debug_Logs/ > /dev/null 2>&1", SQLITE_DB_FILE_LOCATION);
		if (system(input) != 0)
		{
			if (g_open_gui)
			{
				sleep(2);
				GUIPublishMsgWithYesNoPopup("Database Delete", "Cannot delete the Debug Log files!", "Go to Main Menu", NULL, 5);
				sleep(6);
			}
			CLIPrint(ERROR, "Cannot delete the Debug Log files!\n");
			return FALSE;
		}
		else
		{
			if (g_open_gui)
			{
				GUIPublishMsgWithYesNoPopup("Database Delete", "Delete Successful!", "Go to Main Menu", NULL, 3);
				sleep(4);
			}
		}
	}
	else
	{
		if (g_open_gui)
		{
			GUIPublishMsgWithYesNoPopup("Database Delete", "Invalid Password!", "Go to Main Menu", NULL, 5);
			sleep(6);
		}
		CLIPrint(ERROR, "Invalid Password!\n");
		return FALSE;
	}

	return TRUE;
}
