#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <fcntl.h> 
#include <errno.h> 
#include <dirent.h>

#include "TJ_Host_App.h"
#include "TJ_Host_DBHandler.h"
#include "TJ_Host_UARTHandler.h"
#include "TJ_Host_DebugLogHandler.h"
#include "TJ_Host_CLIHandler.h"

int g_debug_log_file_desc = -1;
int g_enable_developer_log = -1;
time_t g_raw_time;
struct tm *g_time_now;
char g_curr_time_stamp[SQL_DB_TEST_TIMESTAMP_SIZE] = {0};
char g_temp_file_path[256] = {0};
char g_temp_file_name[128] = {0};
char g_temp_dev_log_file_name[128] = {0};
char buffer_1[512] = {0};
extern host_state_machine_t g_host_state_machine;
extern db_buff_t g_test_results_to_db;

int OpenDebugLogFile(char *PCBA_Num) 
{
	memset(g_temp_file_name,'\0',sizeof(g_temp_file_name));
	memset(g_temp_file_path,'\0',sizeof(g_temp_file_path));

	if(system("mkdir -p "DEBUG_LOG_FILES_LOCATION));
	sprintf(g_temp_file_name,"%s_%s_Debug_Log.txt",PCBA_Num, g_test_results_to_db.Test_Conduct_Time);
	sprintf(g_temp_file_path, "%s/%s_%s_Debug_Log.txt", DEBUG_LOG_FILES_LOCATION, PCBA_Num, g_test_results_to_db.Test_Conduct_Time);

	g_debug_log_file_desc = open(g_temp_file_path, O_RDWR | O_CREAT, 0666);

	if (g_debug_log_file_desc == -1) 
	{
		printf("Debug file open failed!\n");
		return FALSE;
	}

	if( access(DEVELOPER_LOG_ENABLE_FILE_PATH, F_OK) == 0)	
	{
		g_enable_developer_log = 1;
	}

	return TRUE;
}

static char *last_strstr(const char *haystack, const char *needle)
{
    if (needle == NULL) {
        return (char *) haystack;
    }

    char *result = NULL;
    for (;;) 
	{
		char *p = strstr(haystack, needle);
        if (p == NULL) 
		{
            break;
        }
		if (strstr(haystack, "echo") != NULL) 
		{
			break;
		}

        result = p;
        haystack = p + 1;
    }

    return result;
}

int AppendToDebugLogFile(int log_source, char *log_buf) 
{
	if(g_debug_log_file_desc != -1)
	{
		if (g_host_state_machine.state >= HOST_STATE_INIT_TESTS && g_host_state_machine.state <= HOST_STATE_SAVE_TEST_RESULTS) 
		{
			char buffer[LOG_BUF_SIZE] = {0};
			memset(buffer, 0, sizeof(buffer));
			time(&g_raw_time);
			g_time_now = localtime(&g_raw_time);
			strftime(g_curr_time_stamp, sizeof(g_curr_time_stamp), "%Y-%b-%d-%H:%M:%S", g_time_now);

			if ( (g_enable_developer_log == -1) && (log_source != LOG_SOURCE_SUMMARY) )
			{
				char *msg_start = last_strstr(log_buf, UART_MSG_START);
				if (msg_start == NULL)
				{
					return TRUE;
				}
			}

			switch(log_source) {
				case LOG_SOURCE_HOST_CLI:
				{
					sprintf(buffer, "%s : HOST : %s", g_curr_time_stamp, log_buf);
					break;
				}
				case LOG_SOURCE_DUT:
				{
					sprintf(buffer, "%s : DUT  : %s", g_curr_time_stamp, log_buf);
					break;
				}
				case LOG_SOURCE_IB:
				{
					sprintf(buffer, "%s : IBU  : %s", g_curr_time_stamp, log_buf);
					break;
				}
				case LOG_SOURCE_SUMMARY:
				{
					sprintf(buffer, "%s", log_buf);
					break;
				}
			}
	
			if((write(g_debug_log_file_desc, buffer, strlen(buffer))) == -1) {
				printf("LOG Write error %d : %s\n", errno, strerror(errno));
			}
		}
	}

	return TRUE;
}

int GetTestFailureLogsFromDUT(void) 
{
	#if EXTRA_TEST_CASES
		char gpio_module_failure_search_done = FALSE;
		char power_section_failure_search_done = FALSE;
		
		for (int test = GREEN_LED_TEST; test < SQL_DB_TEST_RESULTS_COUNT; test++) 
		{
			//if (g_test_results_to_db.Test_Results[test] == TEST_FAIL) 
			//{
				if ((test == BG22_RF_EN_TEST
					|| test == BG22_RF_DIS_TEST
					|| test == RESERVED_1_TEST
					|| test == RESERVED_2_TEST
					|| test == CAMERA_POWER_TEST
					|| test == BRAKEPAD_TEST
					|| test == CLEARANCE_LIGHT_TEST)
					&& !gpio_module_failure_search_done) 
				{
					//c SendDUTMsgOnUART(failure_logs_search_patterns[TEST_ID_GPIO_MODULES_TEST - 1], FALSE);
					gpio_module_failure_search_done = TRUE;
				} 
				else if ((test == FUEL_GAUGE_TEST
					|| test == VEHICLE_POWER_TEST
					|| test == SOLAR_POWER_TEST
					|| test == BATTERY_POWER_TEST)
					&& !power_section_failure_search_done) 
				{
					SendDUTMsgOnUART(failure_logs_search_patterns[TEST_ID_RESERVED_1_TEST - 1], FALSE);
					power_section_failure_search_done = TRUE;

				} 
				else if (test == ANALOG_SENSORS_TEST) 
				{
					SendDUTMsgOnUART(failure_logs_search_patterns[TEST_ID_BG22_RF_DIS_TEST - 1], FALSE);
					sleep(2);

				} 
				else if (test == BT_STOP_MG26_TEST) 
				{
					SendDUTMsgOnUART(failure_logs_search_patterns[TEST_ID_BT_STOP_MG26_TEST - GREEN_LED_TEST], FALSE);
					sleep(2);
				} 
				else if (test >= GREEN_LED_TEST && test <= BG22_SLEEP_WAKEUP_TEST) 
				{
					SendDUTMsgOnUART(failure_logs_search_patterns[test - GREEN_LED_TEST], FALSE);
				}
				sleep(1);
			//}
		}
	#else
		#if DUT_EN
			for (int test = GREEN_LED_TEST; test < SQL_DB_TEST_RESULTS_COUNT; test++) 
			{
				//if (g_test_results_to_db.Test_Results[test] == TEST_FAIL) 
				//{
					if (test == BT_STOP_MG26_TEST) 
					{
						SendDUTMsgOnUART(failure_logs_search_patterns[TEST_ID_BT_STOP_MG26_TEST - GREEN_LED_TEST], FALSE);
						#if MY_DEBUG
							CLIPrint(0, "\t\t --------------myDebug_SendDUTMsgOnUART_BT_STOP_MG26_TEST Hitted!!! \n\r");	//c	
						#endif
						sleep(2);
					} 
					else if (test >= GREEN_LED_TEST && test <= BG22_SLEEP_WAKEUP_TEST) 
					{
						SendDUTMsgOnUART(failure_logs_search_patterns[test - GREEN_LED_TEST], FALSE);
						#if MY_DEBUG
							CLIPrint(0, "\t\t --------------myDebug_SendDUTMsgOnUART_BG22_Sleep_Wakeup Hitted!!! \n\r");	//c	
						#endif
					}
					sleep(1);
				//}
			}
		#endif
	#endif

	

	return TRUE;
}

int CloseDebugLogFile(void) 
{
	close(g_debug_log_file_desc);
	g_debug_log_file_desc = -1;
	return TRUE;
}

/* g_testjig_id */
extern int ret;	//c

int is_mounted(char* ip)
{
	int ret_status = 0;
	memset(buffer_1,'0',sizeof(buffer_1));
	//CMD -> findmnt /home/akshar/Akshar
	if(snprintf(buffer_1, sizeof(buffer_1),"findmnt %s >/dev/null 2>&1",FTP_SYSTEM_MOUNT)>=sizeof(buffer_1))
	{   
		printf("ftp buffer fail\r\n");
	    return -1; 
	}
	else
	{
	   	ret_status = system(buffer_1);
	    if (ret_status == 0)
	    {
			CLIPrint(DEBUG, "ftp filesystem is already Mounted\n");	 
		}
	    else
		{
		
 			memset(buffer_1,'0',sizeof(buffer_1));
			sprintf(buffer_1,"sudo umount -l %s",FTP_SYSTEM_MOUNT);
			if(system(buffer_1));

			sleep(2);

			memset(buffer_1,'0',sizeof(buffer_1));
			/*sudo curlftpfs 192.168.1.93 /media/ftp -o user=vt_drov:IT#26008,connect_timeout=5,allow_other*/
			if(snprintf(buffer_1, sizeof(buffer_1),"sudo curlftpfs %s %s -o user=%s:%s,connect_timeout=5,allow_other >/dev/null 2>&1",ip,FTP_SYSTEM_MOUNT,FTP_USER,FTP_PASS)>=sizeof(buffer_1))
			{//printf("ftp buffer fail \r\n");
				return -1; 
			}
			else
			{
				ret_status = system(buffer_1);
				if(ret_status  == 0){
					CLIPrint(DEBUG, "successfully mounted ftp filesystem\n");
				}
				else
				{
					CLIPrint(DEBUG, "mount ftp filesystem failed so unmounting!!!\n");
					memset(buffer_1,'0',sizeof(buffer_1));
					sprintf(buffer_1,"sudo umount -l %s",FTP_SYSTEM_MOUNT);
					if(system(buffer_1));
					return -1;	
				}
			}
	    }
	}
return ret_status;
}

int ftp_connect(char* ip)
{
	int ret_status = 0;
	memset(buffer_1,'0',sizeof(buffer_1));

	//CMD -> wget --tries=1 --connect-timeout=5 -q --ftp-user="FTP_USER" --ftp-password=FTP_PASS  ftp://IP.IP.IP.IP
	if(snprintf(buffer_1, sizeof(buffer_1),"wget -O /tmp/index.html --tries=2 --connect-timeout=1 -q --ftp-user=\"%s\" --ftp-password=%s ftp://%s", FTP_USER,FTP_PASS,ip)>=sizeof(buffer_1))
	//if(snprintf(buffer_1, sizeof(buffer_1),"wget -O /home/chinmay/Projects/RVRCMTesting/tmp/index.html --tries=2 --connect-timeout=1 -q --ftp-user=\"%s\" --ftp-password=%s ftp://%s", FTP_USER,FTP_PASS,ip)>=sizeof(buffer_1))	//c - replaced 
	{   
		printf("ftp buffer fail \r\n"); 
	    return -1; 
	}
	else
	{   
		ret_status = system(buffer_1);
	   	if(ret_status  == 0)
	   	{
			CLIPrint(DEBUG, "ftp server [%s] is available\r\n",ip);
	        ret_status = is_mounted(ip);
	        if( ret_status == 0)
	        {
				 return 1; 
	        } 
	        else
	        {
				return -1;
	        }
	    }
	    else
	    {  
		   //printf("ftp server [%s] is not available\r\n",ip); 
	       return -1;  
	    } 
      }
 
}

/**  connect to ftp server and create folder in subdirectory and copy all data 
* -1 = ftp fail 
*  0 = success
*  1 = Directory Level Fail
*  2 = copy Fail or already file present
*  3 = Buffer Overflow
*/
int ftp_push_pcba_logs(char* testjig_ID, char* Pcb_ID, char *filename, char* SRC_PATH)
{
	char buffer[1024];
	int retry = 5;

    /*Api Connect to ftp server */

	while(retry--)
	{
		ret = ftp_connect(FTP_EXTERNAL_IP);
		if(ret == -1 )
		{
		  	ret = 0;
	    	ret = ftp_connect(FTP_INTERNAL_IP);
			if(ret == 1 ){
				break;
			}
		}
		else
		{
			break;
		}
		sleep(1);
	}
	if(ret == -1)
	{
		return -1;
	}
	

	///////////Master Path 
	memset(buffer,'0',sizeof(buffer));
	if(snprintf(buffer, sizeof(buffer),"mkdir -p %s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR)>=sizeof(buffer))
	{  
		ret =3;
		CLIPrint(ERROR,"testjig folder fail \r\n");
	}
	else
	{ 
	    ret = system(buffer);
	    if(ret != 0)
	    {
			ret = 1; 
	       	//printf("Unable to create directory [%s]\n",buffer);
	    }
	}

   	/////create and Check mount_dir Folder//////////////// 
	memset(buffer,'0',sizeof(buffer));
	if(snprintf(buffer, sizeof(buffer),"mkdir -p %s/%s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID)>=sizeof(buffer))
	{ 
		ret =3;
		CLIPrint(ERROR,"testjig folder fail \r\n");
	} 
	else
	{	
	  	ret = system(buffer);
	    if(ret != 0)
	    {
			ret = 1;
	    	//printf("Unable to create directory [%s]\n",buffer);
	    }

		memset(buffer,'0',sizeof(buffer));
		sprintf(buffer,"%s/%s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID);
		if (buffer != NULL) 
		{
			DIR* dir = opendir(buffer);
			if (dir) 
			{
				closedir(dir);
			} 
			else if (ENOENT == errno) 
			{
				CLIPrint(ERROR,"Directory [%s] cannot be created!\n",buffer);
				return 1;
			}
		}
	}
   

   	/////create Pcb_id  Folder//////////////// 
	memset(buffer,'0',sizeof(buffer));   
	if(snprintf(buffer, sizeof(buffer),"mkdir -p %s/%s/%s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID,Pcb_ID)>=sizeof(buffer))
	{
	   ret =3;
	   CLIPrint(ERROR,"buffer overflow\r\n");
	}
	else
	{ 
	  	ret = system(buffer);
	    if(ret != 0)
	    {
			ret = 1;
	    	//printf("Unable to create directory [%s]\n",buffer);
	    }
	}


	/////////////Copy Report Opereation Perform////////////
	memset(buffer,'0',sizeof(buffer)); 
	if(snprintf(buffer, sizeof(buffer),"sudo cp %s%s %s/%s/%s/",SQLITE_DB_FILE_LOCATION,SQLITE_DB_FILE_NAME,
												FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID)>=sizeof(buffer))
	{
	   ret =3;
	   CLIPrint(ERROR,"buffer overflow\r\n");
	}
	else
	{  
	  	ret= system(buffer);
	    if(ret != 0)
	    {
			ret = 2;
	    	//CLIPrint(ERROR,"Unable to Report copy log file [%s]\n",buffer);
	    }     
	}

	/////////////Copy Logs Opereation Perform////////////
	memset(buffer,'0',sizeof(buffer)); 
	if(snprintf(buffer, sizeof(buffer),"sudo cp %s %s/%s/%s/%s/",SRC_PATH,FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID,Pcb_ID)>=sizeof(buffer))
	{
	   ret =3;
	   CLIPrint(ERROR,"buffer overflow\r\n");
	}
	else
	{  
	  	ret= system(buffer);
	    if(ret != 0)
	    {
			memset(buffer,'0',sizeof(buffer));
			sprintf(buffer,"%s/%s/%s/%s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID,Pcb_ID,filename);
			if (access(buffer, F_OK) != 0) {
				ret = 2; 
	    		CLIPrint(ERROR,"Unable to Upload the log file\n");				
			} else {
				ret = 0;
			}
	    }  
	}
	
	return ret;
}

int ftp_push_testjig_report(char* testjig_ID, char *filename, char* SRC_PATH)
{
	char buffer[1024];
    /*Api Connect to ftp server */
	//ret = ftp_connect();
	//ret = ftp_connect(FTP_INTERNAL_IP);
	ret = ftp_connect(FTP_EXTERNAL_IP);
	if(ret == -1 )
	{
	  	ret = 0;
	    ret = ftp_connect(FTP_INTERNAL_IP);
		//ret = ftp_connect(FTP_EXTERNAL_IP);
		if(ret == -1  ) 
		{
			return ret;
		}
	} 

	///////////Master Path 
	memset(buffer,'0',sizeof(buffer));
	if(snprintf(buffer, sizeof(buffer),"mkdir -p %s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR)>=sizeof(buffer))
	{  
		ret =3;
		CLIPrint(ERROR,"testjig folder fail \r\n");
	}
	else
	{
	    ret = system(buffer);
	    if(ret != 0)
	    {
			ret = 1; 
	       	//printf("Unable to create directory [%s]\n",buffer);
	    }
	}

   	/////create and Check mount_dir Folder//////////////// 
	memset(buffer,'0',sizeof(buffer));
	if(snprintf(buffer, sizeof(buffer),"mkdir -p %s/%s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID)>=sizeof(buffer))
	{ 
		ret =3;
		CLIPrint(ERROR,"testjig folder fail \r\n");
	} 
	else
	{	
	  	ret = system(buffer);
	    if(ret != 0)
	    {
			ret = 1; 
	    	//printf("Unable to create directory [%s]\n",buffer);
	    }
	}
   
	/////////////Copy Opereation Perform////////////
	memset(buffer,'0',sizeof(buffer)); 
	if(snprintf(buffer, sizeof(buffer),"sudo cp -r %s %s/%s/%s/",SRC_PATH,FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID)>=sizeof(buffer))
	{
	   ret =3;
	   CLIPrint(ERROR,"buffer overflow\r\n");
	}
	else
	{ 
	  	ret= system(buffer);
	    if(ret != 0)
	    {
			memset(buffer,'0',sizeof(buffer));
			sprintf(buffer,"%s/%s/%s/%s",FTP_SYSTEM_MOUNT,FTP_MOUNT_ROOT_DIR,testjig_ID,filename);
			if (access(buffer, F_OK) != 0) {
				ret = 2; 
				CLIPrint(ERROR,"Unable to copy report file\n");
			}
	    }     
	}
	
	return ret;
}