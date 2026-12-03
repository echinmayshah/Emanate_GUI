#if 0
	- we have commented out on-fly pointer updation iinside ReceiveMsgFromQueue() # TJ_Host_UARTHandler.c
	- 
#endif

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <signal.h>
#include <termios.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#include "TJ_Host_App.h"
#include "TJ_Host_DBHandler.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_UARTHandler.h"
#include "TJ_Host_TimerHandler.h"
#include "TJ_Host_BarcodeHandler.h"
#include "TJ_Host_FlashingHandler.h"
#include "TJ_Host_DebugLogHandler.h"
#include "TJ_Host_GUIHandler.h"

#include "var.h"
//#include <ui_mainwindow.h>
//#include "../GUI_App/mainwindow.h"

#include "../GUI_App/include/gui_interface.h"


uint8_t myVar = 0;


#define INPUT_PROC_RETRY			3
#define INPUT_PROC_MQ_RETRY			3
#define MSG_QUEUE_PROJ_ID			65
#define RS485_BUF_SIZE				256
#define CLI_REQ_BUFF_SIZE			256
#define CLI_RESP_BUFF_SIZE			256
#define IP_ADDR_LEN					15
#define DB_BUF_SIZE					2048
#define SMALL_BUF_SIZE				32

uint8_t init_HOST_STATE_IMP_VOL_TEST = 0;
uint8_t init_HOST_STATE_FUNC_TEST = 0;

typedef struct 
{
	long msg_type;
	char yes_or_no;			//'y' / 'Y' / 'n' / 'N'
	int menu_input;
	char input_buf[INPUT_BUF_SIZE];
} menu_input_msg_t;

host_state_machine_t g_host_state_machine;

char g_open_gui = FALSE;
char g_barcode_available = FALSE;
char g_barcode_read = BARCODE_NOT_SCANNED;
char g_lever_state = LEVER_STATE_INVALID;
char g_dut_state = DUT_PLACEMENT_INVALID;
int g_testjig_id = 0;
char g_uniq_tid[5] = {0};
char g_do_imp_and_volt_testing = 0;
char my_g_do_imp_and_volt_testing = 0;
//char g_do_dut_testing_fw_flashing = 0;
char g_do_functional_testing = 0;
char my_g_do_functional_testing = 0;
char g_do_functional_testing_items_selection = 0;
char g_do_dut_retest = 0;
// char g_do_dut_production_fw_flashing = 0;
// char g_did_dut_production_fw_flashing_ran = 0;
char g_test_progress = FALSE;
char g_end_test_uart_idle = FALSE;
//c char g_check_dut_uart_comm = FALSE;
char g_check_ib_uart_comm = FALSE;
char IB_UART_Failed = 0;	//c - added 
char g_led_daughter_board_test_performed = FALSE;
char g_power_section_test_started = FALSE;
char g_final_test_result = FALSE;
char g_only_barcode_reader_not_available = FALSE;
char g_do_user_want_to_skip_retest_and_get_menu = FALSE;
char g_temp_pcba_number[SQL_DB_PCBA_NUMBER_SIZE] = {0};
char g_barcode_reader_dev_file_name[DEV_FILENAME_SIZE] = {0};
char g_rs485_dev_file_name[DEV_FILENAME_SIZE] = {0};
char g_dut_uart_dev_file_name[DEV_FILENAME_SIZE] = {0};
char g_ib_uart_dev_file_name[DEV_FILENAME_SIZE] = {0};
char ethernet_test_ip_addr[IP_ADDR_LEN + 1] = {0};
char g_funct_test_menu_selected_items[MAX_TEST_ID] = {0};
char g_funct_test_menu_input[INPUT_BUF_SIZE] = {0};
char g_temp_ftp_message[INPUT_BUF_SIZE] = {0};
char calc_md5sum_production_binary[INPUT_BUF_SIZE * 2] = {0};
int g_menu_input = 0;
int g_mq_scanf_proc = -1;
int g_scanf_proc_pid = -1;
int g_rs485_fd = -1;
int g_rs485_fd_init_comp = 0;
long g_dut_test_timer = 0;
long g_ib_test_timer = 0;
FILE *barcode_handle = NULL;
pthread_t g_uart_recv_ib;
pthread_t g_uart_idle_ib;
pthread_t g_uart_recv_dut;
pthread_t g_uart_idle_dut;
pthread_t g_barcode_reader_th;
pthread_t g_progress_bar_thread;
struct timeval g_test_start_time = {0};
struct timeval g_test_end_time = {0};
struct timeval g_production_flash_start_time = {0};
struct timeval g_production_flash_end_time = {0};
gui_test_cmd_t g_gui_resp;

extern char g_temp_file_path[256];
extern char g_temp_file_name[128];
extern char g_dut_uart_comm_idle;
extern char g_ib_uart_comm_idle;
extern char g_exit_progress_bar_thread;
extern db_buff_t g_test_results_to_db;
extern char g_sqlite_db_name[SQL_DB_WIFI_MAC_SIZE];
extern char g_gui_msg_popup_info[POPUP_MSG_SIZE];
extern char g_exit_gui_progress_bar_thread;
extern char g_pause_gui_progress_bar_thread;
extern pthread_t g_gui_progress_bar_thread;


void ChangeState(unsigned char new_state)
{
	g_host_state_machine.prev_state = g_host_state_machine.state;
	g_host_state_machine.state = new_state;
}

int GetTimeDiff(struct timeval *start, struct timeval *end)
{
	int sec = 0;
	sec = (end->tv_usec - start->tv_usec) / 1000000;
	sec += (end->tv_sec - start->tv_sec);
	return sec;
}

void ConvertTimeMinSec(int time, int *time_min, int *time_sec)
{
	*time_min = time/60;
	*time_sec = time%60;
}

int InitRS485(void)
{
	struct termios tty;

	//fcntl(fd, F_SETFL, 0);
	g_rs485_fd = open(g_rs485_dev_file_name, O_RDWR);
	if(tcgetattr(g_rs485_fd, &tty) != 0) {
		CLIPrint(ERROR, "Error %i from RS485 tcgetattr: %s\n", errno, strerror(errno));
		return FALSE;
	}

	tty.c_cflag &= ~PARENB; // Clear parity bit, disabling parity (most common)
	tty.c_cflag &= ~CSTOPB; // Clear stop field, only one stop bit used in communication (most common)
	tty.c_cflag &= ~CSIZE; // Clear all bits that set the data size 
	tty.c_cflag |= CS8; // 8 bits per byte (most common)
	tty.c_cflag &= ~CRTSCTS; // Disable RTS/CTS hardware flow control (most common)
	tty.c_cflag |= CREAD | CLOCAL; // Turn on READ & ignore ctrl lines (CLOCAL = 1)

	tty.c_lflag &= ~ICANON;
	tty.c_lflag &= ~ECHO; // Disable echo
	tty.c_lflag &= ~ECHOE; // Disable erasure
	tty.c_lflag &= ~ECHONL; // Disable new-line echo
	tty.c_lflag &= ~ISIG; // Disable interpretation of INTR, QUIT and SUSP
	tty.c_iflag &= ~(IXON | IXOFF | IXANY); // Turn off s/w flow ctrl
	tty.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL); // Disable any special handling of received bytes

	tty.c_oflag &= ~OPOST; // Prevent special interpretation of output bytes (e.g. newline chars)
	tty.c_oflag &= ~ONLCR; // Prevent conversion of newline to carriage return/line feed
	tty.c_cc[VTIME] = 10;    // Wait for up to 1s (10 deciseconds), returning as soon as any data is received.
	tty.c_cc[VMIN] = 0;

	cfsetispeed(&tty, B115200);
	cfsetospeed(&tty, B115200);

	if (tcsetattr(g_rs485_fd, TCSANOW, &tty) != 0) {
		CLIPrint(ERROR, "Error %d from RS485 tcsetattr: %s\n", errno, strerror(errno));
		return FALSE;
	}

	return TRUE;
}

int ReadRS485(char *read_buf)
{
	if(read(g_rs485_fd, read_buf, RS485_BUF_SIZE));
	return (int) strlen(read_buf);
}

int WriteRS485(char *write_buf)
{
	return write(g_rs485_fd, write_buf, strlen(write_buf));
}

int DeInitRS485(void)
{
	if (g_rs485_fd_init_comp && close(g_rs485_fd) < 0) {
		CLIPrint(ERROR, "Error %d from RS485 close: %s\n", errno, strerror(errno));
		return FALSE;
	}

	g_rs485_fd_init_comp = 0;

	return TRUE;
}

void ReinitRS485(void)
{
	char req_buff[CLI_REQ_BUFF_SIZE] = {0};
	char res_buff[CLI_RESP_BUFF_SIZE] = {0};

	memset(res_buff, 0, sizeof(res_buff));
	sprintf(req_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_RS485_INDEX]);
	if (CLIRequest(req_buff, res_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) 
	{
		CLIPrint(ERROR, "Connect RS485 convertor to the TestJig Setup and Restart!\n");
		GUIPublishUserStatus("Connect RS485 convertor to the TestJig Setup and Restart!");
	} 
	else 
	{
		DeInitRS485();
		if (!g_rs485_fd_init_comp) 
		{
			strcpy(g_rs485_dev_file_name, res_buff);
			g_rs485_fd_init_comp = InitRS485();
			CLIPrint(INFO, "RS485 : interface:%s g_rs485_fd:%d\n",g_rs485_dev_file_name,g_rs485_fd);
		} 
		else 
		{
			CLIPrint(ERROR_BOLD, "RS485 USB device restart detected!\nPlease close the current application and launch again!!!\n");
			GUIPublishUserStatus("RS485 USB device restart detected!");
		}
	}	
}

int wait_on_fd_for_data_available(int file_desc, int seconds) 
{
		fd_set set;
		struct timeval timeout = { seconds, 0 };

		FD_ZERO(&set);
		FD_SET(file_desc, &set);
		return select(file_desc + 1, &set, NULL, NULL, &timeout) == 1;
}

void AddSummaryOfTestCycleInLogFile()
{
	char db_buff[DB_BUF_SIZE] = {0}, result_buff[SMALL_BUF_SIZE] = {0};
	memset(db_buff, 0, sizeof(db_buff));

	if(strlen(g_test_results_to_db.Test_Conduct_Time) == 0) 
	{
		return;
	}
	sprintf(db_buff,"\n========= Emanate Test Cycle Summary ========\n");
	AppendToDebugLogFile(LOG_SOURCE_SUMMARY, db_buff);


	memset(db_buff, 0, sizeof(db_buff));
	#if 0	//c
	sprintf(db_buff, "Test_Conduct_Time : %s\nPCBA_Number : %s\nTesting_Firmware_Version : %s\nProduction_Firmware_Version : %s\nHardware_Revision: %s\nCellular_IMEI: %s\nWiFi_MAC: %s\nTotal_Test_Time: %s\n",
		g_test_results_to_db.Test_Conduct_Time,
		strlen(g_test_results_to_db.PCBA_Number)?g_test_results_to_db.PCBA_Number:"N.A.",
		strlen(g_test_results_to_db.Testing_Firmware_Version)?g_test_results_to_db.Testing_Firmware_Version:"N.A.",
		strlen(g_test_results_to_db.Production_Firmware_Version)?g_test_results_to_db.Production_Firmware_Version:"N.A.",
		strlen(g_test_results_to_db.Hardware_Revision)?g_test_results_to_db.Hardware_Revision:"N.A.",
		strlen(g_test_results_to_db.Cellular_IMEI)?g_test_results_to_db.Cellular_IMEI:"N.A.",
		strlen(g_test_results_to_db.WiFi_MAC)?g_test_results_to_db.WiFi_MAC:"N.A.",
		strlen(g_test_results_to_db.Total_Test_Time)?g_test_results_to_db.Total_Test_Time:"N.A.");
	#endif

	#if 1	//c
	sprintf(db_buff, "Test_Conduct_Time : %s\nPCBA_Number : %s\nTesting_Firmware_Version : %s\nProduction_Firmware_Version : %s\nHardware_Revision: %s\nWiFi_MAC: %s\nTotal_Test_Time: %s\n",
		g_test_results_to_db.Test_Conduct_Time,
		strlen(g_test_results_to_db.PCBA_Number)?g_test_results_to_db.PCBA_Number:"N.A.",
		strlen(g_test_results_to_db.Testing_Firmware_Version)?g_test_results_to_db.Testing_Firmware_Version:"N.A.",
		strlen(g_test_results_to_db.Production_Firmware_Version)?g_test_results_to_db.Production_Firmware_Version:"N.A.",
		strlen(g_test_results_to_db.Hardware_Revision)?g_test_results_to_db.Hardware_Revision:"N.A.",
		strlen(g_test_results_to_db.WiFi_MAC)?g_test_results_to_db.WiFi_MAC:"N.A.",
		strlen(g_test_results_to_db.Total_Test_Time)?g_test_results_to_db.Total_Test_Time:"N.A.");
	#endif

	AppendToDebugLogFile(LOG_SOURCE_SUMMARY, db_buff);

	memset(db_buff, 0, sizeof(db_buff));
	sprintf(db_buff,"\n==========================================\n");
	AppendToDebugLogFile(LOG_SOURCE_SUMMARY, db_buff);

	for (unsigned int test = 0; test < SQL_DB_TEST_RESULTS_COUNT; test++)
	{
		memset(db_buff, 0, sizeof(db_buff));
		memset(result_buff, 0, sizeof(result_buff));

		if (g_test_results_to_db.Test_Results[test] == TEST_NOT_PERFORMED) 
		{
			strcpy(result_buff,"N.A.");
		} 
		else if (g_test_results_to_db.Test_Results[test] == TEST_PASS) 
		{
			strcpy(result_buff,"PASS");
		} 
		else if (g_test_results_to_db.Test_Results[test] == TEST_FAIL) 
		{
			strcpy(result_buff,"FAIL");
		} 
		else if (g_test_results_to_db.Test_Results[test] == TEST_ABORT) 
		{
			strcpy(result_buff,"ABORT");
		} 
		else 
		{
			strcpy(result_buff,"N.A.");
		}
		//c sprintf(db_buff, "[%02d]%-*s%-10s\n", test+1, 30 - 4, NameOfTest[test], result_buff);
		sprintf(db_buff, "[%02d]%-*s%-10s\n", test+1, 30, NameOfTest[test], result_buff);
		AppendToDebugLogFile(LOG_SOURCE_SUMMARY, db_buff);
	}

	memset(db_buff, 0, sizeof(db_buff));
	sprintf(db_buff,"\n==========================================\n");
	AppendToDebugLogFile(LOG_SOURCE_SUMMARY, db_buff);
}

int GetEthernetIP(char *ip_addr_str)
{
	struct ifreq s;
	struct sockaddr_in* ip_addr;
	char cli_req_buf[CLI_REQ_BUFF_SIZE] = {0};
	char cli_resp_buf[CLI_REQ_BUFF_SIZE] = {0};
	int fd = -1;
	int retry_count = 2;

	memset(ip_addr_str, '\0', IP_ADDR_LEN + 1);
	strcpy(ip_addr_str,"0.0.0.0");

	if ((fd = socket(AF_INET, SOCK_DGRAM, 0)) != -1) {
		if (CLIRequest(ETHERNET_INTERFACE_NAME_CMD, cli_resp_buf, CLI_REQ_BUFF_SIZE) == CL_SUCCESS) {
			strncpy(s.ifr_name, cli_resp_buf, IFNAMSIZ - 1);
			s.ifr_name[sizeof(s.ifr_name) - 1] = '\0'; // Guarantees null-termination	//c - added
			s.ifr_addr.sa_family = AF_INET;

GET_ETHERNET_IP:
			if (ioctl(fd, SIOCGIFADDR, &s) == 0) {
				ip_addr = (struct sockaddr_in*)&s.ifr_addr;
				strcpy(ip_addr_str, inet_ntoa(ip_addr->sin_addr));
				close(fd);
				return TRUE;
			} else {
				if (retry_count--) {
					sprintf(cli_req_buf, "%s %s", ETHERNET_SET_STATIC_IP_CMD, cli_resp_buf);
					if(system(cli_req_buf) != 0) {
						if (g_open_gui) {
							strcat(g_gui_msg_popup_info, "Cannot set Ethernet Interface IP for testing!\n");
						}
						CLIPrint(ERROR, "Cannot set Ethernet Interface IP for testing! [%s]\n",cli_req_buf);
						
						g_only_barcode_reader_not_available = FALSE;
						return FALSE;
					} else {
						memset(cli_req_buf, '\0' , sizeof(cli_req_buf));
						//sprintf(cli_req_buf, "ps -aux |grep while |grep -av \"%s\" |awk '{print $2}' |xargs sudo kill -9",cli_resp_buf);
						//sprintf(cli_req_buf, "ps -aux |grep while |grep -a \"eth1\" |awk '{print $2}' |xargs sudo kill -9");
						sprintf(cli_req_buf, "ps -aux |grep while |grep -a \"enx\" |awk '{print $2}' |xargs sudo kill -9");
						if(system(cli_req_buf));
						memset(cli_req_buf, '\0' , sizeof(cli_req_buf));
			
						sprintf(cli_req_buf, "while true; do %s %s >/dev/null 2>&1; sleep 20; done &", ETHERNET_SET_STATIC_IP_CMD, cli_resp_buf);
						if (system(cli_req_buf));
					}

					//sleep(1);
					goto GET_ETHERNET_IP;
				} else {
					if (g_open_gui) {
						strcat(g_gui_msg_popup_info, "Cannot set Ethernet Interface IP for testing!\n");
					}
					CLIPrint(ERROR, "Cannot set Ethernet Interface IP for testing!\n");
					g_only_barcode_reader_not_available = FALSE;
					return FALSE;
				}
			}
		} else {
			if (g_open_gui) {
				strcat(g_gui_msg_popup_info, "Insert Ethernet cable to the TestJig Setup using the Ethernet to USB converter!\n");
			}
			CLIPrint(ERROR, "Insert Ethernet cable to the TestJig Setup using the Ethernet to USB converter!\n");
			g_only_barcode_reader_not_available = FALSE;
		}
	}

	close(fd);

	return FALSE;
}

int CheckAllRequiredUSBConnections(void)
{
	#define USB_BARCODE 	1
	#define USB_RS485 		1
	#define USB_UART_DUT 	1	//USBtoUART
	#define USB_UART_STM 	1	//stm/ib

	int dut_uart_connected = FALSE;
	int ib_uart_connected = FALSE;

	char request_buff[CLI_REQ_BUFF_SIZE] = {0};
	char response_buff[CLI_RESP_BUFF_SIZE] = {0};

	#if EMANATE_TEMP
		g_barcode_available = TRUE;		
		//g_rs485_fd_init_comp = TRUE;	//rs485

		//dut_uart_connected = TRUE;	//DUT-uart
		//ib_uart_connected = TRUE;		//stm
	#endif

	#if 0//EMANATE_TEMP.
		g_only_barcode_reader_not_available = FALSE;
	#endif
	#if EMANATE_TEMP
		g_only_barcode_reader_not_available = TRUE;
	#endif

	if (g_open_gui) 
	{
		memset(&g_gui_msg_popup_info, '0', POPUP_MSG_SIZE);
		strcpy(g_gui_msg_popup_info, "Please do the following to proceed further:\n\n");	//yes
		strcat(g_gui_msg_popup_info, "[Tips]:Please Connect Testjig USB to the PC and power On the Testjig if not already\n\n");
	}

	printf("\n\n");

	#if USB_BARCODE
		//Check if Barcode Reader is connected to Host Machine
		#if 0
		sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_BARCODE_INDEX]);
		if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) 
		{
			if (g_open_gui) 
			{
				strcat(g_gui_msg_popup_info, "Connect Barcode Reader to the TestJig Setup if available (optional)!\n");	//yes
			}
			CLIPrint(INFO, "ADDED_2 Connect Barcode Reader to the TestJig Setup if available!\n");	//n
			g_only_barcode_reader_not_available = TRUE;
		} 
		else 
		{
			if (strcmp(g_barcode_reader_dev_file_name, response_buff)) 
			{
				if (!g_barcode_available) 
				{
					strcpy(g_barcode_reader_dev_file_name, response_buff);
					g_barcode_available = TRUE;
				} 
				else 
				{
					if (g_open_gui) 
					{
						strcat(g_gui_msg_popup_info, "Barcode USB device restart detected!\nPlease close the current application and launch again!!!\n");	//n
					}
					CLIPrint(ERROR_BOLD, "Barcode USB device restart detected!\nPlease close the current application and launch again!!!\n");	//n
				}
			} 
			else 
			{
				g_barcode_available = TRUE;
			}
		}
		#endif

		#if EMANATE_TEMP
			sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_BARCODE_INDEX]);
			if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) 
			{
				if (g_open_gui) 
				{
					//strcat(g_gui_msg_popup_info, "Connect Barcode Reader to the TestJig Setup if available (optional)!\n");	//yes
				}
				CLIPrint(INFO, "ADDED_20 Connect Barcode Reader to the TestJig Setup if available!\n");	//n
				//g_only_barcode_reader_not_available = TRUE;
			} 
			else 
			{
				if(g_barcode_available == FALSE) 
				{
					if (strcmp(g_barcode_reader_dev_file_name, response_buff)) 
					{
						if (!g_barcode_available) 
						{
							strcpy(g_barcode_reader_dev_file_name, response_buff);
							g_barcode_available = TRUE;
						} 
						else 
						{
							if (g_open_gui) 
							{
								strcat(g_gui_msg_popup_info, "Barcode USB device restart detected!\nPlease close the current application and launch again!!!\n");	//n
							}
							CLIPrint(ERROR_BOLD, "Barcode USB device restart detected!\nPlease close the current application and launch again!!!\n");	//n
						}
					} 
					else 
					{
						g_barcode_available = TRUE;
					}
				}
			}
		#endif
	#endif

	#if USB_RS485
		//Check if rs485 UART Converter is connected to Host Machine
		#if 0
		memset(response_buff, 0, sizeof(response_buff));
		sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_RS485_INDEX]);
		if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) {
			if (g_open_gui) {
				strcat(g_gui_msg_popup_info, "Connect RS485 convertor to the TestJig Setup!\n");
			}
			CLIPrint(ERROR, "Connect RS485 convertor to the TestJig Setup!\n");
			g_only_barcode_reader_not_available = FALSE;
		} else {
			if (strcmp(g_rs485_dev_file_name, response_buff)) {
				if (!g_rs485_fd_init_comp) {
					strcpy(g_rs485_dev_file_name, response_buff);
					CLIPrint(INFO, "RS485 is assigned with %s\n",g_rs485_dev_file_name);
					g_rs485_fd_init_comp = InitRS485();
				} else {
					if (g_open_gui) {
						strcat(g_gui_msg_popup_info, "RS485 USB device restart detected!\nPlease close the current application and launch again!!!\n");
					}
					CLIPrint(ERROR_BOLD, "RS485 USB device restart detected!\nPlease close the current application and launch again!!!\n");
				}
			} else {
				g_rs485_fd_init_comp = TRUE;
			}
		}
		#endif
		#if EMANATE_TEMP //rs485
			memset(response_buff, 0, sizeof(response_buff));
			sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_RS485_INDEX]);
			
			//{
				int temp;
				
				temp = CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE);
			//}

			if (temp == CL_NORESPONSE)
			{
				if (g_open_gui) 
				{
					//strcat(g_gui_msg_popup_info, "Connect RS485 convertor to the TestJig Setup!\n");
				}
				InitRS485();
				CLIPrint(ERROR, "ADDED_21 Connect RS485 convertor to the TestJig Setup!\n");
				//g_only_barcode_reader_not_available = FALSE;
			} 
			else 
			{
				if(g_rs485_fd_init_comp == FALSE)
				{
					if (strcmp(g_rs485_dev_file_name, response_buff)) 
					{
						if (!g_rs485_fd_init_comp) 
						{
							strcpy(g_rs485_dev_file_name, response_buff);
							CLIPrint(INFO, "RS485 is assigned with %s\n",g_rs485_dev_file_name);
							g_rs485_fd_init_comp = InitRS485();
						} 
						else 
						{
							if (g_open_gui) 
							{
								strcat(g_gui_msg_popup_info, "RS485 USB device restart detected!\nPlease close the current application and launch again!!!\n");
							}
							CLIPrint(ERROR_BOLD, "RS485 USB device restart detected!\nPlease close the current application and launch again!!!\n");
						}
					} 
					else 
					{
						g_rs485_fd_init_comp = TRUE;
					}
				}
			}
		#endif
	#endif

	#if USB_UART_DUT
		//Check if DUT UART Converter is connected to Host Machine
		#if 0
		memset(response_buff, 0, sizeof(response_buff));
		sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_DUT_UART_INDEX]);
		if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) {
			if (g_open_gui) {
				strcat(g_gui_msg_popup_info, "Connect DUT UART to the TestJig Setup!\n");
			}
			CLIPrint(ERROR, "Connect DUT UART to the TestJig Setup!\n");
			g_only_barcode_reader_not_available = FALSE;
		} else {
			if (strcmp(g_dut_uart_dev_file_name, response_buff)) {
				if (!dut_uart_connected) {
					strcpy(g_dut_uart_dev_file_name, response_buff);
					dut_uart_connected = TRUE;
				} else {
					if (g_open_gui) {
						strcat(g_gui_msg_popup_info, "DUT-UART USB device restart detected!\nPlease close the current application and launch again!!!\n");
					}
					CLIPrint(ERROR_BOLD, "DUT-UART USB device restart detected!\nPlease close the current application and launch again!!!\n");
				}
			} else {
				dut_uart_connected = TRUE;
			}
		}
		#endif

		#if EMANATE_TEMP
			memset(response_buff, 0, sizeof(response_buff));
			sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_DUT_UART_INDEX]);
			
			temp = CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE);
			
			if (temp == CL_NORESPONSE) 
			{
				if (g_open_gui) 
				{
					//strcat(g_gui_msg_popup_info, "Connect DUT UART to the TestJig Setup!\n");
				}
				CLIPrint(ERROR, "ADDED_22 Connect DUT UART to the TestJig Setup!\n");
				//g_only_barcode_reader_not_available = FALSE;
			} 
			else 
			{
				if(dut_uart_connected == FALSE)
				{
					if (strcmp(g_dut_uart_dev_file_name, response_buff)) 
					{
						if (!dut_uart_connected) 
						{
							strcpy(g_dut_uart_dev_file_name, response_buff);
							dut_uart_connected = TRUE;
						} 
						else 
						{
							if (g_open_gui) 
							{
								strcat(g_gui_msg_popup_info, "DUT-UART USB device restart detected!\nPlease close the current application and launch again!!!\n");
							}
							CLIPrint(ERROR_BOLD, "DUT-UART USB device restart detected!\nPlease close the current application and launch again!!!\n");
						}
					} 
					else 
					{
						dut_uart_connected = TRUE;
					}
				}
			}
		#endif
	#endif

	#if USB_UART_STM
		//Check if STM32 IB UART Converter is connected to Host Machine
		#if 0
		memset(response_buff, 0, sizeof(response_buff));
		sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_IB_UART_INDEX]);
		if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) {
			if (g_open_gui) {
				strcat(g_gui_msg_popup_info, "Connect STM32 to the TestJig Setup!\n");
			}
			CLIPrint(ERROR, "Connect STM32 to the TestJig Setup!\n");
			g_only_barcode_reader_not_available = FALSE;
		} else {
			if (strcmp(g_ib_uart_dev_file_name, response_buff)) {
				if (!ib_uart_connected) {
					strcpy(g_ib_uart_dev_file_name, response_buff);
					ib_uart_connected = TRUE;
				} else {
					if (g_open_gui) {
						strcat(g_gui_msg_popup_info, "IB-Nucleo USB restart detected!\nPlease close the current application and launch again!!!\n");
					}
					CLIPrint(ERROR_BOLD, "IB-Nucleo USB restart detected!\nPlease close the current application and launch again!!!\n");
				}
			} else {
				ib_uart_connected = TRUE;
			}
		}
		#endif
		#if EMANATE_TEMP
			memset(response_buff, 0, sizeof(response_buff));
			sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_IB_UART_INDEX]);
			
			//int temp;
			
			temp = CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE);
			
			if (temp == CL_NORESPONSE) 
			{
				if (g_open_gui) 
				{
					//strcat(g_gui_msg_popup_info, "Connect STM32 to the TestJig Setup!\n");
				}
				CLIPrint(ERROR, "ADDED_23 Connect STM32 to the TestJig Setup!\n");
				//g_only_barcode_reader_not_available = FALSE;
			} 
			else 
			{
				if(ib_uart_connected == FALSE)
				{
					if (strcmp(g_ib_uart_dev_file_name, response_buff)) 
					{
						if (!ib_uart_connected) 
						{
							strcpy(g_ib_uart_dev_file_name, response_buff);
							ib_uart_connected = TRUE;
						} 
						else 
						{
							if (g_open_gui) 
							{
								strcat(g_gui_msg_popup_info, "IB-Nucleo USB restart detected!\nPlease close the current application and launch again!!!\n");
							}
							CLIPrint(ERROR_BOLD, "IB-Nucleo USB restart detected!\nPlease close the current application and launch again!!!\n");
						}
					} 
					else 
					{
						ib_uart_connected = TRUE;
					}
				}
			}
		#endif
	#endif

	//return (GetEthernetIP(ethernet_test_ip_addr) && g_rs485_fd_init_comp && dut_uart_connected && ib_uart_connected);
	return TRUE;	//(GetEthernetIP(ethernet_test_ip_addr) && g_rs485_fd_init_comp && dut_uart_connected && ib_uart_connected);
}

#if TO_REMOVE_FLASHING_N_OTHER
int CheckAllRequiredFlashingUSBConnections(void)
{
	int a2a_cable_mpu_flashing_connected = FALSE;
	int j_link_mcu_ble_sub_1_ghz_connected = FALSE;
	char request_buff[CLI_REQ_BUFF_SIZE] = {0};
	char response_buff[CLI_RESP_BUFF_SIZE] = {0};

	if (g_open_gui) {
		memset(&g_gui_msg_popup_info, '0', POPUP_MSG_SIZE);
		strcpy(g_gui_msg_popup_info, "Please do the following to proceed further:\n\n");
	}

	//Check if A2A Cable is connected to Host Machine for MPU Flashing
	sprintf(request_buff, SEARCH_ALL_USB_FLASHING_DEVICES" | grep \"%s\"", g_device_search_in_device_list[USB_DEVICE_A2A_CABLE_INDEX]);
	if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) {
		if (g_open_gui) {
			strcat(g_gui_msg_popup_info, "Connect A2A Cable to the TestJig Setup for MPU Flashing!\n\tHint: Remove the jumpers J11|J14|J15|J17 on the DUT if connected!\n\tHint: Erase STM32 MCU if DUT is not fresh\n");
		}
		CLIPrint(ERROR, "\nConnect A2A Cable to the TestJig Setup for MPU Flashing!\n");
		CLIPrint(INFO, "Hint: Remove the jumpers J11|J14|J15|J17 on the DUT if connected!\n");
		CLIPrint(INFO, "Hint: Erase STM32 MCU if DUT is not fresh!\n");
	} else {
		a2a_cable_mpu_flashing_connected = TRUE;
	}

	//Check if J-Link is connected to Host Machine for MCU, BLE and Sub-1 GHz Modules Flashing
	memset(response_buff, 0, sizeof(response_buff));
	sprintf(request_buff, SEARCH_ALL_USB_FLASHING_DEVICES" | grep \"%s\"", g_device_search_in_device_list[USB_DEVICE_J_LINK_INDEX]);
	if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) {
		if (g_open_gui) {
			strcat(g_gui_msg_popup_info, "Connect J-Link to the TestJig Setup for MCU, BLE and Sub-1 GHz Modules Flashing!\n");
		}
		CLIPrint(ERROR, "\nConnect J-Link to the TestJig Setup for MCU, BLE and Sub-1 GHz Modules Flashing!\n");
	} else {
		j_link_mcu_ble_sub_1_ghz_connected = TRUE;
	}

	return (a2a_cable_mpu_flashing_connected && j_link_mcu_ble_sub_1_ghz_connected);
}
#endif

void InitProcMsgQueue(void)
{
	key_t key = -1;	

	key = ftok(__FILE__, MSG_QUEUE_PROJ_ID);
	g_mq_scanf_proc = msgget(key, 0666 | IPC_CREAT);
}

void DeInitProcMsgQueue(void)
{
	msgctl(g_mq_scanf_proc, IPC_RMID, 0);
}

#if TO_REMOVE_FLASHING_N_OTHER
	int PerformProductionFlashingOnDUT(void)
	{
		char uart_buff[MAX_UART_BUF_SIZE] = {0};
		char md5sum_production_binary[INPUT_BUF_SIZE * 2] = {0};
		char stored_md5sum_production_binary[INPUT_BUF_SIZE * 2] = {0};
		char fw_ver_production_binary[INPUT_BUF_SIZE] = {0};
		char mpu_ver_production_binary[INPUT_BUF_SIZE] = {0};
		char mcu_ver_production_binary[INPUT_BUF_SIZE] = {0};
		int flash_again = MPU_PRODUCTION_FW_UPDATE_TIMES;
		int mpu_production_fw_flashing_comp;
		int retry_until_md5sum_match = 3;
		int is_copy_succeed = 0;

		g_did_dut_production_fw_flashing_ran = TRUE;
		mpu_production_fw_flashing_comp = FALSE;
		memset(md5sum_production_binary,'\0',sizeof(md5sum_production_binary));
		memset(stored_md5sum_production_binary,'\0',sizeof(stored_md5sum_production_binary));
		CLIRequest(GET_MD5SUM_OF_FW_UPDATE_FILE_ON_HOST, md5sum_production_binary, sizeof(md5sum_production_binary));
		CLIRequest(GET_MD5SUM_OF_FW_UPDATE_FILE_STORED_ON_HOST, stored_md5sum_production_binary, sizeof(stored_md5sum_production_binary));
		if (!strcmp(md5sum_production_binary, stored_md5sum_production_binary)) {
			if (strlen(md5sum_production_binary)) {
	SWUPDATE_MPU_AGAIN:
				if (g_open_gui) {
					GUIPublishUserStatus(" ");
					GUIPublishUserAction(" ", FALSE);
				}
				if (flash_again--) {
					GetEthernetIP(ethernet_test_ip_addr);
					sleep(1);
					if(system(REMOVE_DUT_FROM_KNOWN_HOST_SSH));
					if(system(KILL_OLD_SCP_PROCESS_IF_ANY));
					sleep(1);
					if(is_DUT_pingable_over_eth()){
						if (g_open_gui) {
							GUIPublishUserStatus("Ping to DUT working fine...");
						}
						CLIPrint(INFO, "Ping to DUT working fine...\n");
						if (g_open_gui) {
							GUIPublishUserAction("Copying Production MPU FW, Please wait...", TRUE);
						}
						CLIPrint(INFO, "Copying Production MPU FW, Please wait...\n");

						SendDUTMsgOnUART("/etc/init.d/sshd start", FALSE);
						sleep(1);

						do{
							is_copy_succeed = !system(COPY_FW_UPDATE_FILE_TO_DUT);

							if(is_copy_succeed == 0){
								if (g_open_gui) {
									GUIPublishUserStatus("Copying Failed... Retrying...");
								}							
								CLIPrint(INFO, "Copying Failed (%d)... retry left (%d)\n",is_copy_succeed,retry_until_md5sum_match);
								GetEthernetIP(ethernet_test_ip_addr);
								sleep(1);
								if(system(REMOVE_DUT_FROM_KNOWN_HOST_SSH));
								sleep(1);
								if(system(KILL_OLD_SCP_PROCESS_IF_ANY));
								sleep(1);
							} else {
								break;
							}
							sleep(2);
						}while(retry_until_md5sum_match--);

						if(!is_copy_succeed){
							// Bypass failed copy operation as it should fail at md5sum validation
							CLIPrint(INFO, "Failed to copy Production FW to DUT!\n");
							is_copy_succeed = 1;
						}

						if (is_copy_succeed) {
							int wait_for_response = 10;
							int ret_md5 = 0;
							if (g_open_gui) {
								GUIPublishUserStatus(" ");
								GUIPublishUserAction(" ", FALSE);
							}
							sleep(1);
							SendDUTMsgOnUART(GET_MD5SUM_OF_FW_UPDATE_FILE_ON_DUT, FALSE);
							do {
								if (!wait_for_response) {
									break;
								}
								memset(uart_buff,'\0',sizeof(uart_buff));
								ret_md5 = ReceiveMsgFromQueue(uart_buff);

								if((strlen(calc_md5sum_production_binary) < 5) && (ret_md5 == DUT_PRODUCTION_FW_MD5SUM))
									strcpy(calc_md5sum_production_binary,uart_buff);
								sleep(1);
								wait_for_response--;
								if ((ret_md5 != DUT_PRODUCTION_FW_MD5SUM) && (wait_for_response == 5)) {
									SendDUTMsgOnUART(GET_MD5SUM_OF_FW_UPDATE_FILE_ON_DUT, FALSE);
								}
							} while (ret_md5 != DUT_PRODUCTION_FW_MD5SUM);
							
							if (!strcmp(md5sum_production_binary, calc_md5sum_production_binary)) {
								int wait_for_response;
								int ret;

								CLIPrint(INFO, "Target MPU Firmware MD5Sum Match : %s\n",md5sum_production_binary);
								
								if (flash_again == 1) {
									if (g_open_gui) {
										GUIPublishUserStatus("Upgrading Production MPU Firmware in Partition:2");
									}
									CLIPrint(INFO, "Upgrading Production MPU Firmware in Partition:2\n");
								} else {
									if (g_open_gui) {
										GUIPublishUserStatus("Upgrading Production MPU Firmware in Partition:1");
									}
									CLIPrint(INFO, "Upgrading Production MPU Firmware in Partition:1\n");
								}
								g_exit_progress_bar_thread = FALSE;
								if (g_open_gui) {
									GUIInitProgressBar("Please wait, Flashing MPU Production Firmware!", MPU_FIRMWARE_UPDATE_TIME);
									pthread_create(&g_gui_progress_bar_thread, NULL, GUIProgressBarThread, NULL);
								} else {
									SetProgressBarTotalTime(MPU_FIRMWARE_UPDATE_TIME);
									pthread_create(&g_progress_bar_thread, NULL, (void *)DisplayProgressBar, NULL);
								}
								wait_for_response = 120;
								ret = 0;
								SendDUTMsgOnUART(INSTALL_FW_UPDATE_FILE_ON_DUT, FALSE);
								do {
									if (!wait_for_response) {
										break;
									}
									ret = ReceiveMsgFromQueue(uart_buff);
									sleep(1);
									wait_for_response--;
								} while (ret != DUT_FW_UPDATE);
								if (g_open_gui) {
									g_exit_gui_progress_bar_thread = TRUE;
								} else {
									g_exit_progress_bar_thread = TRUE;
								}
								if (g_open_gui) {
									GUIPublishUserStatus(" ");
									GUIPublishUserAction(" ", FALSE);
								}

								if (ret != DUT_FW_UPDATE) {
									// Retry to check whether swupdate got succeed or not
									SendDUTMsgOnUART(VERIFY_FW_UPDATE_ON_DUT, FALSE);
									wait_for_response = 5;
									ret = 0;
									do {
										if (!wait_for_response) {
											break;
										}
										ret = ReceiveMsgFromQueue(uart_buff);
										sleep(1);
										wait_for_response--;
									} while (ret != DUT_FW_UPDATE);
								}

								if (ret == DUT_FW_UPDATE) {
									if (strstr(uart_buff, OPERATION_SUCCESSFUL) != NULL) {
										if (g_open_gui) {
											GUIPublishUserStatus("Production FW Update on DUT MPU:PASS!");
										}
										CLIPrint(INFO, "Production FW Update on DUT MPU:PASS!\n");
										mpu_production_fw_flashing_comp = TRUE;
										retry_until_md5sum_match = 3;
										if (g_open_gui) {
											GUIPublishUserStatus(" ");
											GUIPublishUserAction(" ", FALSE);
										}
										if (flash_again == 1) {
											SendDUTMsgOnUART("reboot -f", FALSE);
											if (g_open_gui) {
												GUIPublishUserAction("Wait for DUT power ON\n", FALSE);
												GUIPublishUserStatus("Rebooted DUT MPU");
											}
											CLIPrint(INFO, "Rebooting DUT MPU, Please wait...\n");
											CLIPrint(INFO, "\nWait for DUT power ON!\n");
											sleep(DUT_POWER_ON_DURING_PROD);
											SendDUTMsgOnUART(LOGIN_AS_ROOT_DUT, FALSE);
											sleep(2);
											SendDUTMsgOnUART(STOP_KERNEL_PRINTS, FALSE);
											sleep(2);
										}
										goto SWUPDATE_MPU_AGAIN;
									} else if (strstr(uart_buff, OPERATION_FAILED) != NULL) {
										if (g_open_gui) {
											GUIPublishUserStatus("Production FW Update on DUT MPU:FAIL");
										}
										CLIPrint(ERROR, "Production FW Update on DUT MPU:FAIL!\n");
										mpu_production_fw_flashing_comp = FALSE;
									}
								} else {
									if (g_open_gui) {
										GUIPublishUserStatus("Production FW Update on DUT MPU:FAIL (due to timeout)!");
									}
									CLIPrint(ERROR, "Production FW Update on DUT MPU:FAIL (due to timeout)!\n");
								}
							} else {
								if (g_open_gui) {
									GUIPublishUserStatus("Production FW file md5sum mismatch!");
								}
								CLIPrint(ERROR, "Production FW file md5sum mismatch [%s/%s]!\n",calc_md5sum_production_binary,md5sum_production_binary);
							}
						} else {
							if (g_open_gui) {
								GUIPublishUserStatus("Failed to copy Production FW to DUT!");
							}
							CLIPrint(ERROR, "Failed to copy Production FW to DUT!\n");
						}
					}else{
						if (g_open_gui) {
							GUIPublishUserStatus("Failed to Ping DUT to copy Production FW!");
						}
						CLIPrint(ERROR, "Failed to Ping DUT to copy Production FW!\n");
					}
				}
			} else {
				if (g_open_gui) {
					GUIPublishUserStatus("Failed to find MPU Production FW file's md5sum on Host Machine!");
					GUIPublishUserAction("Install the latest TestJigEXE again and try!", TRUE);
				}
					CLIPrint(ERROR, "Failed to find MPU Production FW file's md5sum on Host Machine!\n");
					CLIPrint(INFO, "Install the latest TestJigEXE again and try!\n");
			}
		} else {
			if (g_open_gui) {
				GUIPublishUserStatus("MPU Production FW file's md5sum did not match with the one stored in MD5Sum.txt on Host Machine!");
				GUIPublishUserAction("Install the latest TestJigEXE again and try!", TRUE);
			}
			CLIPrint(ERROR, "MPU Production FW file's md5sum did not match with the one stored in MD5Sum.txt on Host Machine!\n");
			CLIPrint(INFO, "Install the latest TestJigEXE again and try!\n");
		}

		if (mpu_production_fw_flashing_comp) {
			if (g_open_gui) {
				GUIPublishUserStatus(" ");
				GUIPublishUserAction(" ", FALSE);
			}
			CLIRequest(GET_MPU_PRODUCTION_FILE_VER, fw_ver_production_binary, sizeof(fw_ver_production_binary));
			FlashDev(FLASH_MCU, PRODUCTION_FW_FLASHING);
			sleep(3);
			if (FlashDev(FLASH_MCU, PRODUCTION_FW_FLASHING)) {
				int wait_for_response = 10;
				int ret_mpu_ver = 0;
				int ret_mcu_ver = 0;

				if (g_open_gui) {
					GUIPublishUserAction("Wait for DUT power ON\n", FALSE);
					GUIPublishUserStatus("Rebooted DUT MPU");
				}
				CLIPrint(INFO, "Rebooting DUT MPU, Please wait...\n");
				CLIPrint(INFO, "\nWait for DUT power ON!\n");
				sleep(DUT_POWER_ON_DURING_PROD);

				if (g_open_gui) {
					GUIPublishUserStatus(" ");
					GUIPublishUserAction(" ", FALSE);
				}
				SendDUTMsgOnUART(LOGIN_AS_ROOT_DUT, FALSE);
				sleep(2);
				SendDUTMsgOnUART(STOP_KERNEL_PRINTS, FALSE);
				sleep(2);
				SendDUTMsgOnUART(GET_PRODUCTION_FW_VER_DUT_MPU, FALSE);
				sleep(4);
				SendDUTMsgOnUART(GET_PRODUCTION_FW_VER_DUT_MCU, FALSE);
				sleep(4);

				do {
					ret_mcu_ver = ReceiveMsgFromQueue(uart_buff);
					if (ret_mcu_ver == MPU_PRODUCTION_FW_VER) {
						memset(mpu_ver_production_binary,'\0',sizeof(mpu_ver_production_binary));
						strncpy(mpu_ver_production_binary,uart_buff,sizeof(mpu_ver_production_binary));
						mpu_ver_production_binary[sizeof(mpu_ver_production_binary) - 1] = '\0'; // Guarantees null-termination //c - added
						ret_mpu_ver = ret_mcu_ver;
					} else if(ret_mcu_ver == MCU_PRODUCTION_FW_VER){
						memset(mcu_ver_production_binary,'\0',sizeof(mcu_ver_production_binary));
						strncpy(mcu_ver_production_binary,uart_buff,sizeof(mcu_ver_production_binary));
						mcu_ver_production_binary[sizeof(mcu_ver_production_binary) - 1] = '\0'; // Guarantees null-termination //c - added
					}
					sleep(1);
					
				} while((ret_mpu_ver != MPU_PRODUCTION_FW_VER || ret_mcu_ver != MCU_PRODUCTION_FW_VER) && wait_for_response--);

				if (ret_mpu_ver != MPU_PRODUCTION_FW_VER || ret_mcu_ver != MCU_PRODUCTION_FW_VER) {
					if (g_open_gui) {
						GUIPublishUserStatus("MPU/MCU Production FW Flash Failed : Could not fetch new FW version");
					}
					CLIPrint(ERROR, "MPU/MCU Production FW Flash Failed : Could not fetch new FW version\n");
					strcat(g_test_results_to_db.Remarks, "MPU/MCU Production FW Flash Failed\n");
				} else {
					CLIPrint(INFO, "Production Version: | %s | %s | %s |\n",fw_ver_production_binary,g_test_results_to_db.Production_Firmware_Version,mcu_ver_production_binary);
					if (strcmp(g_test_results_to_db.Production_Firmware_Version, fw_ver_production_binary)) {
						if (g_open_gui) {
							GUIPublishUserStatus("MPU Production FW Flash Failed : FW version from DUT mismatch");
						}
						CLIPrint(ERROR, "MPU Production FW Flash Failed : FW version from DUT mismatch\n");
						strcat(g_test_results_to_db.Remarks, "MPU Production FW Flash Failed : FW version from DUT mismatch\n");
					} else {
						if (0/*strcmp(mcu_ver_production_binary, fw_ver_production_binary)*/) {
							/* It is observed that sometime MPU takes random time to fetch MCU version... as long as MCU flashing succeed we should be good */
							if (g_open_gui) {
								GUIPublishUserStatus("MCU Production FW Flash Failed : FW version from DUT mismatch");
							}
							CLIPrint(ERROR, "MCU Production FW Flash Failed : FW version from DUT mismatch\n");
							strcat(g_test_results_to_db.Remarks, "MCU Production FW Flash Failed : FW version from DUT mismatch\n");
						} else {
							CLIPrint(INPUT,"Production Firmware Version Verified : %s\n", fw_ver_production_binary);
							if (FlashDev(FLASH_BLE, PRODUCTION_FW_FLASHING)) {
								sleep(2);
								if (FlashDev(FLASH_SUB1GHZ, PRODUCTION_FW_FLASHING)) {
									g_test_results_to_db.Test_Results[PRODUCTION_FLASHING] = TEST_PASS;
									GUIPublishTestStatus(PRODUCTION_FLASHING, TEST_PASS);
								} else {
									if (g_open_gui) {
										GUIPublishUserStatus("Sub-1 GHz Production FW Flash Failed");
									}
									strcat(g_test_results_to_db.Remarks, "Sub-1 GHz Production FW Flash Failed\n");
								}
							} else {
								if (g_open_gui) {
									GUIPublishUserStatus("BLE Production FW Flash Failed");
								}
								strcat(g_test_results_to_db.Remarks, "BLE Production FW Flash Failed\n");
							}
						}
					}
				}
			} else {
				if (g_open_gui) {
					GUIPublishUserStatus("MCU Production FW Flash Failed");
				}
				strcat(g_test_results_to_db.Remarks, "MCU Production FW Flash Failed\n");
			}
		} else {
			if (g_open_gui) {
				GUIPublishUserStatus("MPU Production FW Flash Failed");
			}
			strcat(g_test_results_to_db.Remarks, "MPU Production FW Flash Failed\n");
		}

		if (g_test_results_to_db.Test_Results[PRODUCTION_FLASHING] != TEST_PASS) {
			g_test_results_to_db.Test_Results[PRODUCTION_FLASHING] = TEST_FAIL;
			GUIPublishTestStatus(PRODUCTION_FLASHING, TEST_FAIL);
		}

		if (g_test_results_to_db.Test_Results[PRODUCTION_FLASHING] == TEST_PASS) {
			return TRUE;
		} else if (g_test_results_to_db.Test_Results[PRODUCTION_FLASHING] == TEST_FAIL) {
			return FALSE;
		}

		return FALSE;
	}
#endif

void ShowTestjigMenu()
{
	g_menu_input = 0;
	char menu_inp[INPUT_BUF_SIZE] = {0};

	printf("\n");
	CLIPrint(INFO_BOLD, "-------------------------------------------------------------------\n");
	CLIPrint(INFO_BOLD, "------------------------ABO-SBS-DUT-Testjig------------------------\n");
	CLIPrint(INFO_BOLD, "-------------------------------------------------------------------\n");
	CLIPrint(INFO_BOLD, "-------------1.Start Testing(or scan barcode to start)-------------\n");
	CLIPrint(INFO_BOLD, "------------------2.Change Testjig configurations------------------\n");
	CLIPrint(INFO_BOLD, "-------------------3.Show Test Results Database--------------------\n");
	CLIPrint(INFO_BOLD, "-------------------4.Copy Test Results Database--------------------\n");
	CLIPrint(INFO_BOLD, "------------------5.Delete Test Results Database-------------------\n");
	CLIPrint(INFO_BOLD, "------------------------------6.Exit-------------------------------\n");
	CLIPrint(INFO_BOLD, "-------------------------------------------------------------------\n\n");

	if (g_barcode_available) {
		int fork_retry = INPUT_PROC_RETRY;

		g_barcode_read = BARCODE_NOT_SCANNED;

Menu_Fork_Retry:
		if (fork_retry) {
			g_scanf_proc_pid = fork();
			if (g_scanf_proc_pid < 0) {
				fork_retry--;
				goto Menu_Fork_Retry;
			} else if (g_scanf_proc_pid == 0) {
				int mq_retry = INPUT_PROC_MQ_RETRY;
				menu_input_msg_t input = {0};
				input.msg_type = 1;
				CLIPrint(INPUT, "Enter input: ");
				if (scanf(" %s", menu_inp));
				input.menu_input = atoi(menu_inp);

				do {
					if (msgsnd(g_mq_scanf_proc, &input, sizeof(input), IPC_NOWAIT) == -1) {
						perror("Error sending menu input to parent process!");
					} else {
						exit(EXIT_SUCCESS);
					}
				} while (--mq_retry);

				exit(EXIT_FAILURE);
			} else {
				int wstatus;
				int ret;
				menu_input_msg_t input;

				while(g_barcode_read != BARCODE_SCANNED) {
					sleep(1);
					if (msgrcv(g_mq_scanf_proc, &input, sizeof(input), 1, IPC_NOWAIT) != -1) {
						g_menu_input = input.menu_input;
						break;
					}

					if (waitpid(g_scanf_proc_pid, &wstatus, WNOHANG)) {
						break;
					}
				}
				ret = kill(g_scanf_proc_pid, SIGKILL);
				if (ret == -1) {
					perror("Could not kill child process for menu input!");
					sleep(1);
					exit(EXIT_FAILURE);
				}

				if (waitpid(g_scanf_proc_pid, &wstatus, WUNTRACED | WCONTINUED) == -1) {
					perror("Waitpid failed on killing child proc for menu input!");
					sleep(1);
					exit(EXIT_FAILURE);
				}
			}
		} else {
			printf("Could not create child process for menu input!");
			sleep(1);
			exit(EXIT_FAILURE);
		}
	} else {
		CLIPrint(INPUT, "Enter input: ");
		if (scanf(" %s", menu_inp));
		g_menu_input = atoi(menu_inp);
	}

	if (g_menu_input == 1 && g_barcode_read != BARCODE_SCANNED) {
		if (g_barcode_available) {
			CLIPrint(INPUT, "Please scan PCBA Number using Barcode Reader or enter manually:\n");
		}
		ChangeState(HOST_STATE_WAIT_FOR_BARCODE);
	} else if (g_barcode_read == BARCODE_SCANNED) {
		CLIPrint(INPUT, "Please place a DUT into the Testjig Setup !!!\n\n");
		g_barcode_read = BARCODE_NOT_SCANNED;
		memset(&g_temp_pcba_number, 0, sizeof(g_temp_pcba_number));
		strcpy(g_temp_pcba_number,g_test_results_to_db.PCBA_Number);
		ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
	} else if (g_menu_input == 2) {
		ChangeState(HOST_STATE_CONFIG_TESTJIG);
	} else if (g_menu_input == 3) {
		ChangeState(HOST_STATE_SHOW_TEST_RESULTS);
	} else if (g_menu_input == 4) {
		ChangeState(HOST_STATE_COPY_TEST_RESULTS);
	} else if (g_menu_input == 5) {
		ChangeState(HOST_STATE_DELETE_TEST_RESULTS);
	} else if (g_menu_input == 6) {
		ChangeState(HOST_STATE_EXIT);
	}
}

void SIGHandler(int sig_num)
{
	if (sig_num == SIGINT) {
		CLIPrint(ERROR, "CTRL+C termination disabled!\nTo abort current testing cycle pull plunger/lever UP.\n");
/*
		CLIPrint(INFO, "Exiting Testjig App.!\n\n");
		DeInitRS485();
		DeInitProcMsgQueue();
		DeInitMsgQueue();
		DeInitFlashing();
		DeInitDB();
		exit(0);
*/
	}
}

#if 0 //c - commented
int read_battery_voltage(void)
{
	FILE *file_pointer = NULL;
	int size = 0;
	int battery_volt = 0;

	file_pointer = fopen("/tmp/battery_voltage","r");

	if(file_pointer!= NULL) {
		fseek(file_pointer, 0L, SEEK_END);
		size = ftell(file_pointer);

		fseek(file_pointer,0,SEEK_SET);
		if (size > 0) { 
			if(fscanf(file_pointer,"%d", &battery_volt))
				printf("Information: Battery Voltage %d mV\n",battery_volt);
		}else{
			battery_volt = 0;
		}
		fclose(file_pointer);
	} else {
		battery_volt = 0;
	}

	return battery_volt;
}	
#endif

int is_DUT_pingable_over_eth(void)
{
	FILE *fp = NULL;
	int is_eth_ping_working = 0;
	int _retry = 2;

	do {
		fp = popen("ping -c 3 -W 3 192.168.30.34 |grep -aie \" 0% packet loss\" |wc -l", "r");
    	if (fp != NULL) {
	        if(fscanf(fp, "%d", &is_eth_ping_working))
				printf("Ping to DUT success\n");
			pclose(fp);
        	fp = NULL;
			if(is_eth_ping_working){
				break;
			}
		}
		sleep(1);
	} while(_retry--);
	return is_eth_ping_working;
}

int main(int argc, char** argv)
{
	if (argc > 2) 
	{
		CLIPrint(ERROR, "Invalid number of arguments!\n");
		exit(0);
	} 
	else if (argc == 2) 
	{
		g_open_gui = atoi(argv[1]);
		if (g_open_gui != 0 && g_open_gui != 1) 
		{
			CLIPrint(ERROR, "Invalid argument!\n");
			exit(0);
		}
	}

	volatile int ret = 0;
	int total_test_time = 0;
	int total_test_time_min = 0;
	int total_test_time_sec = 0;
	int total_production_flash_time = 0;
	//c int battery_voltage = 0;
	char dut_cli_utility_args[INPUT_BUF_SIZE] = {0};
	char input_buf[INPUT_BUF_SIZE] = {0};
	char uart_buff[MAX_UART_BUF_SIZE] = {0};
	char response_buff[CLI_RESP_BUFF_SIZE] = {0};

	time_t raw_time = 0;
	struct tm *time_now = NULL;

	g_host_state_machine.state = HOST_STATE_INIT;
	
	CLIRequest(TESTJIG_APP_ALREADY_RUNNING, response_buff, CLI_RESP_BUFF_SIZE);
	if (atoi(response_buff) > 1) 
	{
		CLIPrint(ERROR, "Another instance of Testing application is already running!\n");
		CLIPrint(INFO, "To close it forcefully use command :\n\tsudo killall testjig\n");
		CLIPrint(INFO, "\nExiting!!!\n");
		sleep(5);

		return 0;
	}

	CLIPrint(INPUT, "Please wait... configuring Application...\n");
	signal(SIGINT, SIGHandler);

	if(system("pidof minicom >/dev/null 2>&1 || pidof picocom >/dev/null 2>&1;") == 0)
	{
		CLIPrint(WARNING, "---------------------------------------------------------\n");
		CLIPrint(WARNING, "\t\t\tWarning!!! \n\tMinicom console is open in the x86 Host\n");
		CLIPrint(WARNING, "\tIt may affect the Flashing/Validation of DUT\n");
		CLIPrint(WARNING, "\t\tTerminating similar processes\n");
		CLIPrint(WARNING, "----------------------------------------------------------\n");
		ret = system("killall -9 minicom >/dev/null 2>&1; killall -9 picocom >/dev/null 2>&1");
	}

	if(system("ps -aux |grep -aie \"cat /dev/tty\" |awk '{print $2}' |xargs sudo kill -9 > /dev/null 2>&1"));

	if (g_open_gui) 
	{
		if(system("sudo lsof -i:3030 | grep -v PID | awk '{print $2}' | xargs sudo kill -9 > /dev/null 2>&1"));
		sleep(2);
		CreateGUIProcess();
	}

	GUIInitProgressBar("Please wait, loading application!", 10);
	pthread_create(&g_gui_progress_bar_thread, NULL, GUIProgressBarThread, NULL);

	while(!CheckAllRequiredUSBConnections()) 
	{
		g_pause_gui_progress_bar_thread = TRUE;

		char user_input[20] = {0};

		if (g_open_gui) 
		{
			//c 2026.12.02 sleep(1);
			strcat(g_gui_msg_popup_info, "\n\nMake changes and click 'go' to proceed further : ");
			if (g_only_barcode_reader_not_available) 
			{
				GUIPublishMsgWithYesNoPopup("USB Devices Connection Report", g_gui_msg_popup_info, "Go", NULL, 5);
				sleep(6);
				break;
			} 
			else 
			{
				GUIPublishMsgWithYesNoPopup("USB Devices Connection Report", g_gui_msg_popup_info, "Go", "Exit", 0);
			}

			do 
			{
				ReadFromGUISocket(&g_gui_resp);
				gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
				
				if (app_cmd->info_id == RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP) 
				{
					if (app_cmd->info_int) 
					{
						break;
					} 
					else 
					{
						return 0;
					}
				}
			} while(TRUE);
			continue;
		} 
		else 
		{
			CLIPrint(INPUT, "Make changes and enter 'go' to proceed further : ");
			if (scanf("%s", user_input));
		}

		if (!strcmp(user_input, "go")) 
		{
			continue;
		}
	}

	g_pause_gui_progress_bar_thread = FALSE;

	if (g_open_gui) 
	{
		GUIPublishUserStatus(" ");
		GUIPublishUserAction(" ", FALSE);
	}

	InitProcMsgQueue();	//c?

	#if FTP_EN 
		/* Creating Directory for FTP mounting point */
		//c - oc if(system("sudo mkdir -p /media/ftp"));
		
		if(system("sudo mkdir -p /media/ftp"))
		{
			CLIPrint(ERROR, "Failed to create directory for FTP mounting point!\n");
		}
	#endif

	while (1) 
	{
		sleep(1);

		if (g_test_progress == TRUE) 
		{
			#if 0 //c - commented
			if (g_end_test_uart_idle) 
			{
				#if EXTRA_TEST_CASES
					if (g_power_section_test_started) 
					{
						g_test_results_to_db.Test_Results[BATTERY_POWER_TEST] = TEST_FAIL;
					}
				#endif
				//c SendIBMsgOnUART(TEST_COMPLETE_STR, TRUE);

				IB_UART_Failed = 1;
				ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
			}
			#endif

			if (g_lever_state == LEVER_STATE_UP) 
			{
				if (g_open_gui) 
				{
					GUIPublishUserAction(" ", FALSE);
					GUIPublishUserStatus("Test Aborted by lever UP!");
				}

				CLIPrint(ERROR, "Test Aborted by lever UP!\n");

			//c	g_check_dut_uart_comm = FALSE;
				g_check_ib_uart_comm = FALSE;
				IB_UART_Failed = FALSE;

				//c 2026.11.30 if (g_do_imp_and_volt_testing == 'Y' || g_do_imp_and_volt_testing == 'y') 
				if(my_g_do_imp_and_volt_testing == 1)
				{
					if (g_test_results_to_db.Test_Results[IMPEDANCE_TEST] == TEST_NOT_PERFORMED) 
					{
						g_test_results_to_db.Test_Results[IMPEDANCE_TEST] = TEST_ABORT;
						g_final_test_result = FALSE;
					}
					if (g_test_results_to_db.Test_Results[VOLTAGE_TEST] == TEST_NOT_PERFORMED) 
					{
						g_test_results_to_db.Test_Results[VOLTAGE_TEST] = TEST_ABORT;
						g_final_test_result = FALSE;
					}
				}

				#if TO_REMOVE_FLASHING_N_OTHER
					if (g_do_dut_testing_fw_flashing == 'Y' || g_do_dut_testing_fw_flashing == 'y') 
					{
						if (g_test_results_to_db.Test_Results[FLASHING] == TEST_NOT_PERFORMED) 
						{
							g_test_results_to_db.Test_Results[FLASHING] = TEST_ABORT;
							g_test_results_to_db.Test_Results[USB_HOST_TEST] = TEST_ABORT;
							g_test_results_to_db.Test_Results[DDR_TEST] = TEST_ABORT;
							g_test_results_to_db.Test_Results[EMMC_TEST] = TEST_ABORT;
							g_test_results_to_db.Test_Results[MICROSD_CARD_TEST] = TEST_ABORT;
							g_final_test_result = FALSE;
						}
						
					}
				#endif

				//c 2026.11.30 if (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') 
				if (my_g_do_functional_testing == 1)
				{
					for (int test = GREEN_LED_TEST; test < SQL_DB_TEST_RESULTS_COUNT; test++) 
					{
						if (g_test_results_to_db.Test_Results[test] == TEST_NOT_PERFORMED) 
						{
							g_test_results_to_db.Test_Results[test] = TEST_ABORT;
							g_final_test_result = FALSE;
						}
					}
				}

				ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
			}
		} 
		else 
		{
			ReceiveMsgFromQueue(uart_buff);
		}

		switch (g_host_state_machine.state) 
		{
			case HOST_STATE_INIT:					//c state_0: init all UART_task
			{
				#if (EMANATE_TEMP == 1)
					if (!InitDB()) 
					{
						if (g_open_gui) 
						{
							GUIPublishUserAction("HOST APP: Failed on initializing SQLite DB!", TRUE);
						}
						CLIPrint(ERROR, "HOST APP: Failed on initializing SQLite DB!\n");
						ChangeState(HOST_STATE_EXIT);
						break;
					}

					#if TO_REMOVE_FLASHING_N_OTHER
						if (!InitFlashing()) 
						{
							if (g_open_gui) 
							{
								GUIPublishUserAction("HOST APP: Failed on initializing DUT Flashing!", TRUE);
							}
							CLIPrint(ERROR, "HOST APP: Failed on initializing DUT Flashing!\n");
							ChangeState(HOST_STATE_EXIT);
							break;
						}
					#endif
				#endif

				#if (EMANATE_TEMP == 1)
					if (!InitMsgQueue()) 
					{
						if (g_open_gui) 
						{
							GUIPublishUserAction("HOST APP: Failed on initializing UART message queue!", TRUE);
						}
						CLIPrint(ERROR, "HOST APP: Failed on initializing UART message queue!\n");
						ChangeState(HOST_STATE_EXIT);
						break;
					}
				#endif
				
				pthread_create(&g_uart_recv_ib, NULL, ReceiveIBMsgOnUART, NULL);
				#if DUTN_EN
					pthread_create(&g_uart_recv_dut, NULL, ReceiveDUTMsgOnUART, NULL);
					pthread_create(&g_uart_idle_dut, NULL, DUTCommIdleCheck, NULL);
				#endif
				pthread_create(&g_uart_idle_ib, NULL, IBCommIdleCheck, NULL);

				memset(&g_test_results_to_db, 0, sizeof(g_test_results_to_db));

Barcode_Retry:
				if ((barcode_handle = FindAndConnectBarcodeReader()) == NULL) 
				{
					g_pause_gui_progress_bar_thread = TRUE;

					char user_input[20] = {0};

					if (g_open_gui) 
					{
						sleep(1);
						memset(&g_gui_msg_popup_info, '0', POPUP_MSG_SIZE);
						strcpy(g_gui_msg_popup_info, "Please connect Barcode Reader and click '"FIND_BARCODE_READER_STR"' to scan again or click '"CANCEL_BARCODE_READER_SEARCH_STR"' if no Barcode Reader is available:");
						GUIPublishMsgWithYesNoPopup("USB Devices Connection Report", g_gui_msg_popup_info, FIND_BARCODE_READER_STR, CANCEL_BARCODE_READER_SEARCH_STR, 0);
						do {
							ReadFromGUISocket(&g_gui_resp);
							gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
							if (app_cmd->info_id == RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP) {
								if (app_cmd->info_int) {
									strcpy(user_input, FIND_BARCODE_READER_STR);
								} else {
									strcpy(user_input, CANCEL_BARCODE_READER_SEARCH_STR);
								}
								break;
							}
						} while(TRUE);
					} 
					else 
					{
						CLIPrint(ERROR, "Barcode Reader not found!!!\n");

	Barcode_Retry_Print:
						CLIPrint(INPUT, "\nPlease connect Barcode Reader and type '"FIND_BARCODE_READER_STR"' to scan again or type '"CANCEL_BARCODE_READER_SEARCH_STR"' if no Barcode Reader is available: ");
						if (scanf("%s", user_input));
					}

					if (!strcmp(user_input, FIND_BARCODE_READER_STR)) 
					{
						char request_buff[CLI_REQ_BUFF_SIZE] = {0};
						char response_buff[CLI_RESP_BUFF_SIZE] = {0};

						//Check if Barcode Reader is connected to Host Machine
						sprintf(request_buff, SEARCH_ALL_USB_DEVICES" | grep \"%s\" | awk '{print $1}'", g_device_search_in_device_list[USB_DEVICE_BARCODE_INDEX]);
						if (CLIRequest(request_buff, response_buff, CLI_RESP_BUFF_SIZE) == CL_NORESPONSE) 
						{
							//CLIPrint(ERROR, "Connect Barcode Reader to the TestJig Setup!\n");
							CLIPrint(INPUT, "Connect Barcode Reader to the TestJig Setup if available!\n");
						} 
						else 
						{
							strcpy(g_barcode_reader_dev_file_name, response_buff);
							g_barcode_available = TRUE;
						}
						goto Barcode_Retry;
					} 
					else if (!strcmp(user_input, CANCEL_BARCODE_READER_SEARCH_STR)) 
					{
						g_barcode_available = FALSE;

						goto Barcode_Cancel;
					} 
					else 
					{
						goto Barcode_Retry_Print;
					}
				} 
				else 
				{
					pthread_create(&g_barcode_reader_th, NULL, BarcodeReaderHandler, NULL);
				}
Barcode_Cancel:
				g_pause_gui_progress_bar_thread = FALSE;
			//c 2026.12.01	sleep(3);
				//c SendIBMsgOnUART(IB_RESET_STR, TRUE);
			//c 2026.12.01	sleep(1);
				printf("\n");
				if (ReadConfigsFromDB()) 
				{
					if (g_funct_test_menu_selected_items[0]) 
					{
						strcpy(dut_cli_utility_args, " 0");
					} 
					else 
					{
						for(int items_selected = 0; items_selected < sizeof(g_funct_test_menu_selected_items); items_selected++) 
						{
							if (g_funct_test_menu_selected_items[items_selected]) 
							{
								sprintf(dut_cli_utility_args, "%s %d", dut_cli_utility_args, items_selected);
							}
						}
					}

					GUIInitAsPerTestConfig();
					ChangeState(HOST_STATE_SHOW_MENU);
					CLIPrint(WARNING, "\t\t HOST_STATE_SHOW_MENU_Req\n");	//c
				} 
				else 
				{
					g_funct_test_menu_selected_items[0] = TRUE;
					ChangeState(HOST_STATE_CONFIG_TESTJIG);
					CLIPrint(WARNING, "\t\t HOST_STATE_CONFIG_TESTJIG_Req\n");	//c
				}
				g_exit_gui_progress_bar_thread = TRUE;

				CLIPrint(WARNING, "\t\t Barcode_Cancel_Exit\n");	//c

				break;
			}
			
			case HOST_STATE_CONFIG_TESTJIG:			//c state_1: use to edit numOfTest
			{
				if (g_open_gui) 
				{
					#if SKIP_to_U
						while (g_testjig_id == 0) 
						{
							GUIPublishIntInputPopup("TestJig Configuration", "Enter a unique TestJig ID for the current setup [4 digits]:");
							sleep(1);
							do 
							{
								ReadFromGUISocket(&g_gui_resp);
								gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
								if (app_cmd->info_id == RESPONSE_OF_INT_INPUT_POPUP) 
								{
									break;
								}
							} while (1);

							g_testjig_id = g_gui_resp.u.app.info_int;
							memset(g_uniq_tid,'\0',sizeof(g_uniq_tid));
							sprintf(g_uniq_tid,"%04d",g_testjig_id);
							//printf("GOT ID: %d\n",g_testjig_id);
						}

						GUIPublishMainConfigDialog(TRUE);
						//c 2026.12.01 sleep(2);

						do 
						{
							ReadFromGUISocket(&g_gui_resp);
							gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
							if (app_cmd->info_id == RESPONSE_OF_MAIN_CONFIG_DIALOG) 
							{
								break;
							}
						} while (1);
					#endif

					if (g_gui_resp.u.app.info_int) 
					{ 
						#if(DEFAULT == 1)
							g_do_imp_and_volt_testing 		= g_gui_resp.u.app.info_msg[0];
							g_do_dut_testing_fw_flashing 	= g_gui_resp.u.app.info_msg[1];
							g_do_dut_production_fw_flashing = g_gui_resp.u.app.info_msg[2];
							g_do_functional_testing 		= g_gui_resp.u.app.info_msg[3];

							//for(int tt = 0; tt<4; tt++){
							//	CLIPrint(INFO,"[%d] Status: %c\n",tt,g_gui_resp.u.app.info_msg[tt]);
							//}
							CLIPrint(INFO,"\n\n_________C_O_N_F_I_G_U_R_A_T_I_O_N___________\n");
							CLIPrint(INFO,"V and I Test is%s selected\n",g_gui_resp.u.app.info_msg[0]=='y'?" ":" Not");
							CLIPrint(INFO,"Test FW Flash is%s selected\n",g_gui_resp.u.app.info_msg[1]=='y'?" ":" Not");
							CLIPrint(INFO,"Prod FW Flash is%s selected\n",g_gui_resp.u.app.info_msg[2]=='y'?" ":" Not");
							CLIPrint(INFO,"Functional Test is%s selected\n",g_gui_resp.u.app.info_msg[3]=='y'?" ":" Not");
						#elif(GUI_EMENATE == 1)
							g_do_imp_and_volt_testing 		= g_gui_resp.u.app.info_msg[0];
							g_do_functional_testing 		= g_gui_resp.u.app.info_msg[1];

							my_info_msg_0 					= g_gui_resp.u.app.my_info_msg[0];
							my_info_msg_1 					= g_gui_resp.u.app.my_info_msg[1];
							my_info_msg_2 					= g_gui_resp.u.app.my_info_msg[2];

							rx_ack 							= g_gui_resp.u.app.my_info_msg[0];
							rx_var_Imp_n_Volt				= g_gui_resp.u.app.my_info_msg[1];
							rx_var_Func 					= g_gui_resp.u.app.my_info_msg[2];

							my_g_do_imp_and_volt_testing 	= g_gui_resp.u.app.my_info_msg[1];
							my_g_do_functional_testing 		= g_gui_resp.u.app.my_info_msg[2];

							#if MY_DEBUG
								CLIPrint(0, "myDebug_my_info_msg_0 = %d \n\r", my_info_msg_0);	//c
								CLIPrint(0, "myDebug_my_info_msg_1 = %d \n\r", my_info_msg_1);	//c
								CLIPrint(0, "myDebug_my_info_msg_2 = %d \n\r", my_info_msg_2);	//c
							#endif

							CLIPrint(INFO,"\n\n_________C_O_N_F_I_G_U_R_A_T_I_O_N___________\n");
							CLIPrint(INFO,"V and I Test is%s selected\n",g_gui_resp.u.app.info_msg[0]=='y'?" ":" Not");
							CLIPrint(INFO,"Functional Test is%s selected\n",g_gui_resp.u.app.info_msg[1]=='y'?" ":" Not");
						#endif

						memset(g_funct_test_menu_selected_items, FALSE, sizeof(g_funct_test_menu_selected_items));
			
						if(rx_var_Imp_n_Volt == 0 && rx_var_Func == 0)
						{	//c no-test situation

							#if MY_DEBUG
								CLIPrint(0, "myDebug_NoTest Selected \n\r");	//c
							#endif

							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);

							break;
						}
						else if(g_gui_resp.u.app.info_msg[1]== 'y')	//c
						{
							//c 2026.11.30 for (int funct_test_items = 0; funct_test_items < MAX_TEST_ID; funct_test_items++)
							for (int funct_test_items = 0; funct_test_items < (MAX_TEST_ID - 1); funct_test_items++)	//c - -1 to remove reserved_1 test from the slection while all the test are selected
							{
								//c - oc if (g_gui_resp.u.app.info_msg[4 + funct_test_items] == 1) 
								if (g_gui_resp.u.app.info_msg[2 + funct_test_items] == 1) //c 
								{
									g_funct_test_menu_selected_items[funct_test_items] = TRUE;
								} 
								//c - oc else if (g_gui_resp.u.app.info_msg[4+funct_test_items] == -1) 
								else if (g_gui_resp.u.app.info_msg[2 + funct_test_items] == -1) //c
								{
									g_funct_test_menu_selected_items[funct_test_items] = FALSE;
								}

								if (g_funct_test_menu_selected_items[funct_test_items]) 
								{
									CLIPrint(INFO, "\t%s selected for testing\n", test_menu[funct_test_items]);
								}
							}
						}
					}
					else 	//c if no user id given/sel
					{
						ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
						break;
					}

					memset(&dut_cli_utility_args, '\0', sizeof(dut_cli_utility_args));
				} 
				else	//c cli-part 
				{
					CLIPrint(INFO, "-------------------------------------------------------------------\n");
					CLIPrint(INFO, "----------------ABO-SBS-DUT-Testjig-Configuration------------------\n");
					CLIPrint(INFO, "-------------------------------------------------------------------\n");

					if (g_testjig_id == 0) {
						char user_input[20] = {0};
						do {
							CLIPrint(INPUT, "\nEnter a unique TestJig ID for the current setup [4 digits]:");
							if (scanf("%s", user_input));
							g_testjig_id = atoi(user_input);
						} while ((g_testjig_id < 1000) || (g_testjig_id > 9999));
						memset(g_uniq_tid,'\0',sizeof(g_uniq_tid));
						sprintf(g_uniq_tid,"%04d",g_testjig_id);
					}

					g_do_imp_and_volt_testing = 0;
					do {
						CLIPrint(INPUT, "\nDo Impedance and Voltage testing for all DUTs [y/n]:");
						if (scanf(" %c%*c", &g_do_imp_and_volt_testing));
					} while (g_do_imp_and_volt_testing != 'Y' && g_do_imp_and_volt_testing != 'y' 
						&& g_do_imp_and_volt_testing != 'N' && g_do_imp_and_volt_testing != 'n');

					#if TO_REMOVE_FLASHING_N_OTHER
						g_do_dut_testing_fw_flashing = 0;
						do 
						{
							CLIPrint(INPUT, "\nDo Testing FW Flashing for all DUTs [y/n]:");
							if (scanf(" %c%*c", &g_do_dut_testing_fw_flashing));
						} while (g_do_dut_testing_fw_flashing != 'Y' && g_do_dut_testing_fw_flashing != 'y' 
							&& g_do_dut_testing_fw_flashing != 'N' && g_do_dut_testing_fw_flashing != 'n');

						g_do_dut_production_fw_flashing = 0;
						do 
						{
							CLIPrint(INPUT, "\nDo Production FW Flashing for all DUTs [y/n]:");
							if (scanf(" %c%*c", &g_do_dut_production_fw_flashing));
						} while (g_do_dut_production_fw_flashing != 'Y' && g_do_dut_production_fw_flashing != 'y' 
							&& g_do_dut_production_fw_flashing != 'N' && g_do_dut_production_fw_flashing != 'n');
					#endif

					g_do_functional_testing = 0;				
					do 
					{
						CLIPrint(INPUT, "\nDo Functional Testing for all DUTs [y/n]:");
						if (scanf(" %c%*c", &g_do_functional_testing));
					} while (g_do_functional_testing != 'Y' && g_do_functional_testing != 'y' 
						&& g_do_functional_testing != 'N' && g_do_functional_testing != 'n');

					g_do_functional_testing_items_selection = 0;
					if (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') {
FUNCT_TEST_MENU_RETRY:
						printf("\n");
						for(int items_selected = 0; items_selected < sizeof(g_funct_test_menu_selected_items); items_selected++) {
							if (g_funct_test_menu_selected_items[items_selected]) {
								CLIPrint(INFO, "%s selected for testing\n", test_menu[items_selected]);
							}
						}
						do {
							CLIPrint(INPUT, "\nWant to change the functional testing items to be tested? [y/n]:");
							if (scanf(" %c%*c", &g_do_functional_testing_items_selection));
						} while (g_do_functional_testing_items_selection != 'Y' && g_do_functional_testing_items_selection != 'y' 
							&& g_do_functional_testing_items_selection != 'N' && g_do_functional_testing_items_selection != 'n');

						if (g_do_functional_testing_items_selection == 'Y' || g_do_functional_testing_items_selection == 'y') 
						{
							int test_menu_input;
							memset(&g_funct_test_menu_selected_items, FALSE, sizeof(g_funct_test_menu_selected_items));
							for(int items_selected = 0; items_selected < sizeof(g_funct_test_menu_selected_items); items_selected++) {
								CLIPrint(INFO, "%d. %s\n", items_selected, test_menu[items_selected]);
							}
							CLIPrint(INPUT, "Select functional tests to be done (enter comma seperated values: e.g. 1,3,5,15 or ASSEMBLY or OUTOF-ASSEMBLY): ");
							if(scanf("%s", g_funct_test_menu_input));

							if (!strcasecmp(g_funct_test_menu_input, "ASSEMBLY")) 
							{
								g_funct_test_menu_selected_items[TEST_ID_RED_LED_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_ECHO_BG22_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BT_START_MG26_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_PIR_MOTION_LOG_STOP_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_VBATT_SNS_HW_REV_DIS_TEST] = TRUE;
							} 
							else if (!strcasecmp(g_funct_test_menu_input, "OUTOF-ASSEMBLY")) 
							{
								g_funct_test_menu_selected_items[TEST_ID_GREEN_LED_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BT_STOP_MG26_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_PIR_MOTION_LOG_START_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_PIR_START_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_PIR_STOP_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_VBATT_SNS_HW_REV_EN_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_ETHERNET_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_FLASH_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BT_START_BG22_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BG22_RESET_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BG22_FW_DOWNLOAD_SIGNAL_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BG22_SLEEP_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BG22_SLEEP_WAKEUP_TEST] = TRUE;
								//c g_funct_test_menu_selected_items[TEST_ID_GPIO_MODULES_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_BG22_RF_DIS_TEST] = TRUE;
								g_funct_test_menu_selected_items[TEST_ID_RESERVED_1_TEST] = TRUE;
							} 
							else 
							{
								char* token = strtok(g_funct_test_menu_input, " , ");

								while (token != NULL) 
								{
									test_menu_input = atoi(token);
									if (test_menu_input >= TEST_ID_ALL_TEST && test_menu_input < MAX_TEST_ID) 
									{
										g_funct_test_menu_selected_items[test_menu_input] = TRUE;
									} 
									else 
									{
										CLIPrint(ERROR, "Invalid test item entered!!!\n");
										memset(&g_funct_test_menu_selected_items, FALSE, sizeof(g_funct_test_menu_selected_items));
										g_funct_test_menu_selected_items[0] = TRUE;
										goto FUNCT_TEST_MENU_RETRY;
									}
									token = strtok(NULL, " , ");
								}
							}
							memset(&dut_cli_utility_args, '\0', sizeof(dut_cli_utility_args));
							goto FUNCT_TEST_MENU_RETRY;
						} 
						else 
						{
							memset(&dut_cli_utility_args, '\0', sizeof(dut_cli_utility_args));
						}
					}
				}

				if (g_funct_test_menu_selected_items[0]) 
				{
					strcpy(dut_cli_utility_args, " 0");
				} 
				else 
				{
					for(int items_selected = 0; items_selected < sizeof(g_funct_test_menu_selected_items); items_selected++) 
					{
						if (g_funct_test_menu_selected_items[items_selected]) 
						{
							sprintf(dut_cli_utility_args, "%s %d", dut_cli_utility_args, items_selected);
						}
					}
				}

				InsertConfigsToDB();
				#if 1//(GUI_EMENATE == 0)	//default
					GUIInitAsPerTestConfig();	//c this fun gives run-time error(program collapse) as we have reduced the test-cases
				#endif

				#if 0 //MY_DEBUG
					//CLIPrint(0, "\t\t myDebug_g_config_items_value = %s \n", globalString);	//c - added
					ReadFromGUISocket(&g_gui_resp);
					gui_test_info_msg_t *gapp_cmd = &(g_gui_resp.u.app);
					CLIPrint(WARNING, "---------->%s\n", gapp_cmd->info_msg);
				#endif

				ChangeState(HOST_STATE_SHOW_MENU);
				//c 2026.12.01 sleep(2);

				break;
			}
			
			case HOST_STATE_SHOW_MENU:				//c state_2: KIM: it divert the code-flow as per the userInput
			{
				CheckAllRequiredUSBConnections();

				#if MY_DEBUG
					CLIPrint(0, "\t\t myDebug_\"before cancle?_0 \" \n");	//c
				#endif

				#if INTERNET_MUST
					if (g_open_gui) 
					{
						if(Block_on_no_connectivity())
						{
							//c 2026.12.01 sleep(2);
							GUIPublishUserStatus("Active Internet Connection available");
							GUIPublishUserAction(" ", FALSE);
						} 
						else 
						{
							//c 2026.12.01 sleep(2);
							GUIPublishUserStatus(" ");
							GUIPublishUserAction(" ", FALSE);
						}
					}
					else	//c cli
					{
						Block_on_no_connectivity();
						//c 2026.12.01 sleep(2);
					}
				#endif

				if (g_open_gui) 
				{
					GUIPublishMainMenuDialog();
					ReadFromGUISocket(&g_gui_resp);
					gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
					if (app_cmd->info_id == RESPONSE_OF_MAIN_MENU_DIALOG) 
					{
						if (app_cmd->info_int == 1 && g_barcode_read != BARCODE_SCANNED) 
						{
							ChangeState(HOST_STATE_WAIT_FOR_BARCODE);
							#if MY_DEBUG
								CLIPrint(0, "\t\t myDebug_\"BARCODE_SCANNED - not scanned\" \n");	//c
							#endif
						} 
						else if (g_barcode_read == BARCODE_SCANNED) 
						{
							GUIPublishUserStatus(" ");
							GUIPublishUserAction("Please place a DUT into the Testjig Setup !!!", TRUE);
							g_barcode_read = BARCODE_NOT_SCANNED;
						        memset(&g_temp_pcba_number, 0, sizeof(g_temp_pcba_number));
						        strcpy(g_temp_pcba_number,g_test_results_to_db.PCBA_Number);
							GUIPublishPCBANumber();
							ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
							#if MY_DEBUG
								CLIPrint(0, "\t\t myDebug_\"BARCODE_SCANNED - scanned\" \n");	//c - hitted
							#endif
							sleep(1);
						} 
						else if (app_cmd->info_int == 2) 
						{
							ChangeState(HOST_STATE_CONFIG_TESTJIG);
						} 
						else if (app_cmd->info_int == 3) 
						{
							ChangeState(HOST_STATE_SHOW_TEST_RESULTS);
						} 
						else if (app_cmd->info_int == 4) 
						{
							ChangeState(HOST_STATE_COPY_TEST_RESULTS);
						} 
						else if (app_cmd->info_int == 5) 
						{
							ChangeState(HOST_STATE_DELETE_TEST_RESULTS);
						} 
						else if (app_cmd->info_int == 6) 
						{
							ChangeState(HOST_STATE_EXIT);
						}
					}
				} 
				else //c cli
				{
					ShowTestjigMenu();
				}
				
				break;
			}

			case HOST_STATE_WAIT_FOR_BARCODE:		//c state_3: get barCodeNum
			{
				if (g_barcode_available) 
				{
					#if MY_DEBUG
						CLIPrint(0, "\t\t myDebug_\"g_barcode_available - true\" \n");	//c
					#endif

					if (!g_open_gui) 	//c cli
					{
						int fork_retry = INPUT_PROC_RETRY;
	Barcode_Fork_Retry:
						if (fork_retry) 
						{
							g_scanf_proc_pid = fork();
							if (g_scanf_proc_pid < 0) {
								fork_retry--;
								goto Barcode_Fork_Retry;
							} else if (g_scanf_proc_pid == 0) {
								int mq_retry = INPUT_PROC_MQ_RETRY;
								menu_input_msg_t input;
								input.msg_type = 1;
								input.yes_or_no = 0;
								memset(&input.input_buf, '\0', INPUT_BUF_SIZE);
								if (scanf("%s", input.input_buf));

								do {
									if (msgsnd(g_mq_scanf_proc, &input, sizeof(input), IPC_NOWAIT) == -1) {
										perror("Error sending menu barcode input to parent process!");
									} else {
										exit(EXIT_SUCCESS);
									}
								} while (--mq_retry);

								exit(EXIT_FAILURE);
							} else {

								int wstatus;
								int ret;
								menu_input_msg_t input;

								while(g_barcode_read != BARCODE_SCANNED) {
									sleep(1);
									if (msgrcv(g_mq_scanf_proc, &input, sizeof(input), 1, IPC_NOWAIT) != -1) {
										if (IsBarcodeValid(input.input_buf)){
											strncpy(g_test_results_to_db.PCBA_Number, input.input_buf, SQL_DB_PCBA_NUMBER_SIZE);
											g_test_results_to_db.PCBA_Number[sizeof(g_test_results_to_db.PCBA_Number) - 1] = '\0'; // Guarantees null-termination //c - added
											CLIPrint(INPUT, "Please place a DUT into the Testjig Setup !!!\n\n");
											ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
											break;
										} else {
											CLIPrint(ERROR, "\nInvalid PCBA Number! Check Again\n");
										}
										break;
									}

									if (waitpid(g_scanf_proc_pid, &wstatus, WNOHANG)) {
										break;
									}
								}
								ret = kill(g_scanf_proc_pid, SIGKILL);
								if (ret == -1) {
									perror("Could not kill child process for barcode input!");
									sleep(1);
									exit(EXIT_FAILURE);
								}

								if (waitpid(g_scanf_proc_pid, &wstatus, WUNTRACED | WCONTINUED) == -1) {
									perror("Waitpid failed on killing child proc for barcode input!");
									sleep(1);
									exit(EXIT_FAILURE);
								}
							}

							if (g_barcode_read == BARCODE_SCANNED) {
								CLIPrint(INPUT, "Please place a DUT into the Testjig Setup !!!\n\n");
								g_barcode_read = BARCODE_NOT_SCANNED;
								ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
							}
						} 
						else {
							printf("Could not create child process for barcode input!");
							sleep(1);
							exit(EXIT_FAILURE);
						}
					} 
					else 	//c gui
					{
						GUIPublishTextInputPopup("DUT PCBA Input", "Please scan PCBA Number using Barcode Reader or enter manually:", "Continue", "Go Back", 0);
						if (g_barcode_read == BARCODE_SCANNED) 
						{
							#if MY_DEBUG
								CLIPrint(0, "\t\t myDebug_\"g_barcode_available - true -> BARCODE_SCANNED\" \n");	//c
							#endif

							if (g_open_gui) 
							{
								GUIPublishUserStatus(" ");
								GUIPublishUserAction("Please place a DUT into the Testjig Setup !!!", TRUE);
							}
							CLIPrint(INPUT, "Please place a DUT into the Testjig Setup !!!\n\n");
							g_barcode_read = BARCODE_NOT_SCANNED;
							ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
						} 
						else 
						{
							#if MY_DEBUG
								CLIPrint(0, "\t\t myDebug_\"g_barcode_available - true -> BARCODE_NOT_SCANNED\" \n");	//c
							#endif

							ReadFromGUISocket(&g_gui_resp);
							gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
							if (app_cmd->info_id == RESPONSE_OF_TEXT_INPUT_POPUP) 
							{
								if (app_cmd->info_int) 
								{
									menu_input_msg_t input;
									input.msg_type = 1;
									input.yes_or_no = 0;
									memset(&input.input_buf, '\0', INPUT_BUF_SIZE);

									strcpy(input.input_buf, app_cmd->info_msg);

									if (IsBarcodeValid(input.input_buf))
									{
										strncpy(g_test_results_to_db.PCBA_Number, input.input_buf, SQL_DB_PCBA_NUMBER_SIZE);
										g_test_results_to_db.PCBA_Number[sizeof(g_test_results_to_db.PCBA_Number) - 1] = '\0'; // Guarantees null-termination //c - added
										GUIPublishUserStatus(" ");
										GUIPublishUserAction("Please place a DUT into the Testjig Setup !!!", TRUE);
										ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
									} 
									else 
									{
										GUIPublishMsgWithYesNoPopup("PCBA Error", "Invalid PCBA Number!\nCheck Again", "Go to Main Menu", NULL, 3);
										sleep(4);
										ChangeState(HOST_STATE_SHOW_MENU);
										goto END_PCBA_INPUT;
									}

								} 
								else 
								{
									ChangeState(HOST_STATE_SHOW_MENU);
									sleep(1);
									break;
								}
							}
						}
					}
				} 
				else 
				{
					do 
					{
						if (g_open_gui) 
						{
							GUIPublishTextInputPopup("DUT PCBA Input", "Please enter PCBA number:", "Continue", "Go Back", 0);
							ReadFromGUISocket(&g_gui_resp);
							gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
							if (app_cmd->info_id == RESPONSE_OF_TEXT_INPUT_POPUP) 
							{
								if (app_cmd->info_int) 
								{
									strcpy(input_buf, app_cmd->info_msg);
								} 
								else 
								{
									ChangeState(HOST_STATE_SHOW_MENU);
									//c 2026.12.02 sleep(1);
									goto END_PCBA_INPUT;
								}
							}
						} 
						else 
						{
							CLIPrint(INPUT, "\nPlease enter PCBA number:");
							if (scanf("%s", input_buf));
						}

						if (IsBarcodeValid(input_buf))
						{
							strncpy(g_test_results_to_db.PCBA_Number, input_buf, SQL_DB_PCBA_NUMBER_SIZE);
							g_test_results_to_db.PCBA_Number[sizeof(g_test_results_to_db.PCBA_Number) - 1] = '\0'; // Guarantees null-termination //c - added
							if (g_open_gui) 
							{
								GUIPublishUserStatus(" ");
								GUIPublishUserAction("Please place a DUT into the Testjig Setup !!!", TRUE);
							}
							CLIPrint(INPUT, "Please place a DUT into the Testjig Setup!!!\n\n");
							break;
						} 
						else 
						{
							CLIPrint(ERROR, "\nInvalid PCBA Number! Check Again\n");
							if (g_open_gui) 
							{
								GUIPublishMsgWithYesNoPopup("PCBA Error", "Invalid PCBA Number!\nCheck Again", "Go to Main Menu", NULL, 3);
								sleep(4);
								ChangeState(HOST_STATE_SHOW_MENU);
								goto END_PCBA_INPUT;
							}
						}
					} while(1);
					ChangeState(HOST_STATE_WAIT_FOR_DUT_IN);
				}
				
				memset(&g_temp_pcba_number, 0, sizeof(g_temp_pcba_number));
				strcpy(g_temp_pcba_number,g_test_results_to_db.PCBA_Number);
				
				if (g_open_gui) 
				{
					GUIPublishPCBANumber();
				}
END_PCBA_INPUT:
				break;
			}

			case HOST_STATE_WAIT_FOR_DUT_IN:		//c state_4: just inter-state - DUT plugge-in
			{
				#if EMANATE_TEMP	//added to hit below if condition 
					g_dut_state = DUT_PLACEMENT_IN_SETUP;
				#endif

				if (g_dut_state == DUT_PLACEMENT_IN_SETUP) 	//c DUT plugged-in
				{
					if (g_open_gui) 
					{
						GUIPublishUserStatus(" ");
						GUIPublishUserAction("Please pull plunger/lever DOWN!!!", TRUE);
					}
					CLIPrint(INPUT, "Please pull plunger/lever DOWN!!!\n\n");
					ChangeState(HOST_STATE_WAIT_FOR_LEVER_DOWN);
				}/* else {	//Improvement to be added, include after testing with IB
					printf("Checking DUT IN!\n");
                                	SendIBMsgOnUART(DUT_GET_POS_STR, TRUE);
				}*/
				
				break;
			}

			case HOST_STATE_WAIT_FOR_LEVER_DOWN:	//c state_5: just inter-state - LEVER down
			{
				#if EMANATE_TEMP	//added to hit below if condition 
					g_lever_state = LEVER_STATE_DOWN;
				#endif
				
				if (g_lever_state == LEVER_STATE_DOWN) 
				{
					if (g_open_gui) 
					{
						GUIPublishUserAction(" ", FALSE);
						GUIPublishUserStatus("Tests started!");
					}
					CLIPrint(INFO, "Tests started!\n");
					ChangeState(HOST_STATE_INIT_TESTS);
				} 
				else if (g_dut_state == DUT_PLACEMENT_OUT_OF_SETUP) 
				{
					ChangeState(HOST_STATE_SHOW_MENU);
				} /* else {	//Improvement to be added, include after testing with IB
					printf("Checking LEVER DOWN!\n");
                                	SendIBMsgOnUART(DUT_GET_LEVER_STR, TRUE);
				}*/
				
				break;
			}

			case HOST_STATE_INIT_TESTS:				//c state_6: testDecision
			{
				memset(&g_test_start_time, 0, sizeof(g_test_start_time));
				memset(&g_test_end_time, 0, sizeof(g_test_end_time));
				char temp_buffer [256] = {0};
				memset(temp_buffer, 0, sizeof(temp_buffer));

				total_test_time = 0;
				total_test_time_min = 0;
				total_test_time_sec = 0;
				total_production_flash_time = 0;
				g_dut_test_timer = 0;
				g_ib_test_timer = 0;
				g_end_test_uart_idle = FALSE;
			//c	g_check_dut_uart_comm = FALSE;
				g_check_ib_uart_comm = FALSE;
				IB_UART_Failed = FALSE;
				g_dut_uart_comm_idle = TRUE;
				g_ib_uart_comm_idle = TRUE;
				g_power_section_test_started = FALSE;
				g_led_daughter_board_test_performed = FALSE;
				//c  g_did_dut_production_fw_flashing_ran = FALSE;
				g_final_test_result = TRUE;
				g_do_user_want_to_skip_retest_and_get_menu = FALSE;
				
				time(&raw_time);
				time_now = localtime(&raw_time);
				strftime(g_test_results_to_db.Test_Conduct_Time, SQL_DB_TEST_TIMESTAMP_SIZE, "%Y-%b-%d_%H-%M-%S", time_now);

				gettimeofday(&g_test_start_time, NULL);

				//c SendIBMsgOnUART(TEST_START_STR, TRUE);	//c - first sent to IB
				//c 2026.12.01 sleep(1);

				if (g_do_dut_retest == 'Y' || g_do_dut_retest == 'y') 	//c - SKIP_to_U for now
				{
					strcpy(g_test_results_to_db.PCBA_Number,g_temp_pcba_number);
					if (g_open_gui) 
					{
						GUIPublishPCBANumber();
					}
					OpenDebugLogFile(g_test_results_to_db.PCBA_Number);
					
					for (int test = GREEN_LED_TEST; test < (SQL_DB_TEST_RESULTS_COUNT - 1); test++) 
					{
						g_test_results_to_db.Test_Results[test] = TEST_NOT_PERFORMED;
					}

					if (g_open_gui) 
					{
						GUIPublishUserAction(" ", FALSE);
						GUIPublishUserStatus("Testing Restarted!");
					}
					CLIPrint(INFO, "Testing Restarted!\n");
					//c SendIBMsgOnUART(IMP_AND_VOLT_TEST_NOT_TO_BE_DONE_STR, TRUE);
					sleep(2);

					#if 0 //c - commented  
					battery_voltage = read_battery_voltage();
					if(battery_voltage != 0)
					{
						if(battery_voltage >= 3700)
						{
							CLIPrint(WARNING,"Disconnecting the Battery as it is charged enough\n");
							SendIBMsgOnUART(DISCONNECT_BATTERY_STR_TO_IB, TRUE);
							sleep(2);
						}
					}
					SendIBMsgOnUART(FLASH_COMPLETE_STR_TO_IB, TRUE);
					#endif

					if (g_open_gui) 
					{
						GUIPublishUserAction("Wait for DUT power ON!", TRUE);
					}

					CLIPrint(INFO, "Wait for DUT power ON!\n");
					sleep(DUT_POWER_ON_COMP);
					#if DUT_EN
						SendDUTMsgOnUART(LOGIN_AS_ROOT_DUT, FALSE);		//c - 0th-uart_sent
						sleep(2);

						#if MY_DEBUG
							CLIPrint(0, "\t\t --------------myDebug_SendDUTMsgOnUART_Hitted!!! \n\r");	//c	
						#endif
					
						SendDUTMsgOnUART(STOP_KERNEL_PRINTS, FALSE);	//c - 1th-uart_sent
						sleep(2);
					#endif

					//SendDUTMsgOnUART(DUT_TEST_UTILITY_FILE" "DUT_TEST_UTILITY_TEST_ALL, FALSE);

					if (!strcmp(dut_cli_utility_args, " 0")) 
					{
						char temp_buf[INPUT_BUF_SIZE] = {0};
						sprintf(temp_buf, "%s%s", DUT_TEST_UTILITY_FILE, dut_cli_utility_args);
						#if DUT_EN
							#if MY_DEBUG
								CLIPrint(0, "\t\t myDebug_before SendDUTMsgOnUART %s \n", DUT_TEST_UTILITY_FILE);	//c	- hitted
							#endif
							SendDUTMsgOnUART(temp_buf, FALSE);
						#endif
					} 
					else 
					{
						char temp_buf[INPUT_BUF_SIZE] = {0};
						sprintf(temp_buf, "%s 99%s", DUT_TEST_UTILITY_FILE, dut_cli_utility_args);
						#if DUT_EN
							#if MY_DEBUG
								CLIPrint(0, "\t\t myDebug_\"before SendDUTMsgOnUART %s \" \n", DUT_TEST_UTILITY_FILE);	//c
							#endif
							SendDUTMsgOnUART(temp_buf, FALSE);
						#endif
					}
					#if DUT_EN
						SetTestTimer(&g_dut_test_timer, DUT_IDLE_TIMEOUT);
					#endif
				//c	g_check_dut_uart_comm = TRUE;

					if (g_open_gui) 
					{
						GUIPublishUserStatus(" ");
						GUIPublishUserAction("Functional Testing Started!\nTests are running in background... Please wait for results to appear!", TRUE);
					}

					CLIPrint(INFO_BOLD, "\n\n");
					CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++\n");
					CLIPrint(INFO_BOLD, "|   Functional Testing Started   |\n");
					CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++\n");
					CLIPrint(INFO, "Tests are running in background... Please wait for results to appear!\n");
					g_test_progress = TRUE;

					ChangeState(HOST_STATE_FUNC_TEST);
					break;
				}
				
				OpenDebugLogFile(g_test_results_to_db.PCBA_Number);

				sprintf(temp_buffer,"###PCBA: %s\n", g_test_results_to_db.PCBA_Number);
				AppendToDebugLogFile(LOG_SOURCE_HOST_CLI, temp_buffer);

				memset(temp_buffer, 0, sizeof(temp_buffer));
				sprintf(temp_buffer,"###HOST MACHINE VERSION: %s\n", HOST_MACHINE_FIRMWARES_VERSION);
				AppendToDebugLogFile(LOG_SOURCE_HOST_CLI, temp_buffer);


				//c 2026.11.30 if (g_do_imp_and_volt_testing == 'Y' || g_do_imp_and_volt_testing == 'y') 
				if(my_g_do_imp_and_volt_testing == 1)
				{
					//c SendIBMsgOnUART(IMP_AND_VOLT_TEST_TO_BE_DONE_STR, TRUE);	//c - 2nd sent to IB
					GUIPublishTestStatus(IMPEDANCE_TEST, TEST_START);
					GUIPublishTestStatus(VOLTAGE_TEST, TEST_START);
					#if 0	//c
					GUIPublishTestStatus(CONN_MODULE_POWER, TEST_START);
					#endif

					if (g_open_gui) 
					{
						GUIPublishUserStatus("Impedance and Voltage Testing Running");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(INFO_BOLD, "\n\n");
					CLIPrint(INFO_BOLD, "+++++++++++++++++++++++++++++++++++++++++\n");
					CLIPrint(INFO_BOLD, "| Impedance and Voltage Testing Started |\n");
					CLIPrint(INFO_BOLD, "+++++++++++++++++++++++++++++++++++++++++\n");
					SetTestTimer(&g_ib_test_timer, IB_IDLE_TIMEOUT);
					g_check_ib_uart_comm = TRUE;

					init_HOST_STATE_IMP_VOL_TEST = 0;

					ChangeState(HOST_STATE_IMP_VOL_TEST);
				} 
				else 
				{
					//c SendIBMsgOnUART(IMP_AND_VOLT_TEST_NOT_TO_BE_DONE_STR, TRUE);
					//sleep(DUT_POWER_ON_COMP);
					//c 2026.12.01 sleep(2);

					#if TO_REMOVE_FLASHING_N_OTHER
						if (g_do_dut_testing_fw_flashing == 'Y' || g_do_dut_testing_fw_flashing == 'y') 
						{
							if (g_open_gui) 
							{
								GUIPublishUserStatus("Test Firmware Flashing Running!");
								//GUIPublishUserAction("Test Firmware Flashing Running!", TRUE);
							}
							CLIPrint(INFO_BOLD, "\n\n");
							CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++++++\n");
							CLIPrint(INFO_BOLD, "|   Test Firmware Flashing Started   |\n");
							CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++++++\n");
						}
					#endif

					ChangeState(HOST_STATE_FLASH);
				}

				g_test_progress = TRUE;
				
				break;
			}
			
			case HOST_STATE_IMP_VOL_TEST:
			{
				if(init_HOST_STATE_IMP_VOL_TEST == 0)
				{	
					GUIPublishTestStatus(IMPEDANCE_TEST, TEST_START);

					#if UART_FAIL_DETECTION
						static uint8_t ret = 0;

						ret = SendIBMsgOnUART(c_IMPEDANCE_TEST_STR_TO_IB, TRUE);
						if(ret == TRUE)
						{
							init_HOST_STATE_IMP_VOL_TEST = 1;
						}
						else 
						{
							#if 1//MY_DEBUG
								CLIPrint(0, "myDebug_SendIBMsgOnUART_return_false\n\r");
							#endif

							IB_UART_Failed = 1;
							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);

							break;
						}
					#else
						SendIBMsgOnUART(c_IMPEDANCE_TEST_STR_TO_IB, TRUE);
						init_HOST_STATE_IMP_VOL_TEST = 1;
					#endif
				}
				else //if(init_HOST_STATE_IMP_VOL_TEST == 1)
				{
					ret = ReceiveMsgFromQueue(uart_buff);
					
					#if (UART_FAIL_DETECTION == 0)
						if(g_end_test_uart_idle)
						{
							IB_UART_Failed = 1;
							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
							break;
						}
					#endif

					if(ret == (10 + IMPEDANCE_TEST))	//individual-test-success
					{
						g_test_results_to_db.Test_Results[IMPEDANCE_TEST] = TEST_PASS;
						GUIPublishTestStatus(IMPEDANCE_TEST, TEST_PASS);

						GUIPublishTestStatus(VOLTAGE_TEST, TEST_START);
						
						#if UART_FAIL_DETECTION
							if(SendIBMsgOnUART(c_VOLTAGE_TEST_STR_TO_IB, TRUE) != TRUE)
							{
								#if 1//MY_DEBUG
									CLIPrint(0, "myDebug_SendIBMsgOnUART_return_false\n\r");
								#endif

								IB_UART_Failed = 1;
								ChangeState(HOST_STATE_SAVE_TEST_RESULTS);

								break;
							}
						#else
							SendIBMsgOnUART(c_VOLTAGE_TEST_STR_TO_IB, TRUE);
						#endif
					}
					else if(ret == (10 + VOLTAGE_TEST))
					{
						g_test_results_to_db.Test_Results[VOLTAGE_TEST] = TEST_PASS;
						GUIPublishTestStatus(VOLTAGE_TEST, TEST_PASS);

						g_check_ib_uart_comm = FALSE;
						IB_UART_Failed = FALSE;
						//sleep(DUT_POWER_ON_COMP);

						//c 2026.12.01 sleep(2);
						ChangeState(HOST_STATE_FLASH);
					}
					else if(ret == (50 + IMPEDANCE_TEST))
					{
						g_final_test_result = FALSE;	//c - added
						g_test_results_to_db.Test_Results[IMPEDANCE_TEST] = TEST_FAIL;
						GUIPublishTestStatus(IMPEDANCE_TEST, TEST_FAIL);

						//g_check_ib_uart_comm = FALSE;
						ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
					}
					else if(ret == (50 + VOLTAGE_TEST))
					{
						g_final_test_result = FALSE;	//c - added
						g_test_results_to_db.Test_Results[VOLTAGE_TEST] = TEST_FAIL;
						GUIPublishTestStatus(VOLTAGE_TEST, TEST_FAIL);

						g_check_ib_uart_comm = FALSE;
						IB_UART_Failed = FALSE;
						ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
					}
				}
				
				break;
			}
			
			case HOST_STATE_FLASH:					//c state_7: testDecision
			{	
				#if TO_REMOVE_FLASHING_N_OTHER
				if (g_do_dut_testing_fw_flashing == 'Y' || g_do_dut_testing_fw_flashing == 'y') 
				{
					char cancel_flashing = FALSE;
					int sleep_before_flashing = 10;
					sleep(sleep_before_flashing);

					while(!CheckAllRequiredFlashingUSBConnections()) 
					{
						char user_input[20] = {0};

						if (g_open_gui) {
							strcat(g_gui_msg_popup_info, "\n\nMake changes and click 'go' to proceed further or 'cancel' to exit testing: ");
							GUIPublishMsgWithYesNoPopup("USB Devices Connection Report", g_gui_msg_popup_info, "go", "cancel", 0);
							do {
								ReadFromGUISocket(&g_gui_resp);
								gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
								if (app_cmd->info_id == RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP) {
									if (app_cmd->info_int) {
										strcpy(user_input, "go");
									} else {
										strcpy(user_input, "cancel");
									}
									break;
								}
							} while(TRUE);
						} else {
							CLIPrint(INPUT, "Make changes and enter 'go' to proceed further or 'cancel' to exit testing: ");
							if (scanf("%s", user_input));
						}

						if (!strcmp(user_input, "go")) {
							SendIBMsgOnUART(FLASH_MPU_STR_TO_IB, TRUE);
                            sleep(sleep_before_flashing);
							continue;
						} else if (!strcmp(user_input, "cancel")) {
							cancel_flashing = TRUE;

							#if 1//(GUI_EMENATE == 0)	//DEFAULT
								#if TO_REMOVE_FLASHING_N_OTHER
									g_test_results_to_db.Test_Results[FLASHING] = TEST_FAIL;
									g_test_results_to_db.Test_Results[USB_HOST_TEST] = TEST_FAIL;
									g_test_results_to_db.Test_Results[DDR_TEST] = TEST_FAIL;
									g_test_results_to_db.Test_Results[EMMC_TEST] = TEST_FAIL;
								#endif
								g_test_results_to_db.Test_Results[MICROSD_CARD_TEST] = TEST_FAIL;
								#if TO_REMOVE_FLASHING_N_OTHER
									GUIPublishTestStatus(FLASHING, TEST_FAIL);
									GUIPublishTestStatus(USB_HOST_TEST, TEST_FAIL);
									GUIPublishTestStatus(DDR_TEST, TEST_FAIL);
									GUIPublishTestStatus(EMMC_TEST, TEST_FAIL);
								#endif
								GUIPublishTestStatus(MICROSD_CARD_TEST, TEST_FAIL);
							#elif (GUI_EMENATE == 1)
								g_test_results_to_db.Test_Results[MB_FLASHING] = TEST_FAIL;
								g_test_results_to_db.Test_Results[RB_FLASHING] = TEST_FAIL;
								g_test_results_to_db.Test_Results[GREEN_LED_TEST] = TEST_FAIL;
								g_test_results_to_db.Test_Results[RED_LED_TEST] = TEST_FAIL;
								g_test_results_to_db.Test_Results[BLE_EN_TEST] = TEST_FAIL;
								GUIPublishTestStatus(MB_FLASHING, TEST_FAIL);
								GUIPublishTestStatus(RB_FLASHING, TEST_FAIL);
								GUIPublishTestStatus(GREEN_LED_TEST, TEST_FAIL);
								GUIPublishTestStatus(RED_LED_TEST, TEST_FAIL);
								GUIPublishTestStatus(BLE_EN_TEST, TEST_FAIL);
							#endif

							SendIBMsgOnUART(FLASH_COMPLETE_STR_TO_IB, TRUE);
							sleep(1);
							SendIBMsgOnUART(TEST_COMPLETE_STR, TRUE);
							sleep(1);
							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
							break;
						}
					}

					if (cancel_flashing) {
						break;
					}

					sleep(2);
					
					#if 1//(GUI_EMENATE == 0)	//default
						#if TO_REMOVE_FLASHING_N_OTHER
							GUIPublishTestStatus(FLASHING, TEST_START);
							GUIPublishTestStatus(USB_HOST_TEST, TEST_START);
							GUIPublishTestStatus(DDR_TEST, TEST_START);
							GUIPublishTestStatus(EMMC_TEST, TEST_START);
						#endif
						GUIPublishTestStatus(MICROSD_CARD_TEST, TEST_START);
					#elif (GUI_EMENATE == 1)
						GUIPublishTestStatus(MB_FLASHING, TEST_START);
						GUIPublishTestStatus(RB_FLASHING, TEST_START);
						GUIPublishTestStatus(GREEN_LED_TEST, TEST_START);
						GUIPublishTestStatus(RED_LED_TEST, TEST_START);
						GUIPublishTestStatus(BLE_EN_TEST, TEST_START);
					#endif

					#if SKIP_to_U
					if (FlashDev(FLASH_MCU, TESTING_FW_FLASHING)) 
					{
						sleep(2);
						if (FlashDev(FLASH_MPU, TESTING_FW_FLASHING)) 
						{
							sleep(2);
							if (FlashDev(FLASH_BLE, TESTING_FW_FLASHING)) 
							{
								sleep(2);
								if (FlashDev(FLASH_SUB1GHZ, TESTING_FW_FLASHING)) 
								{
									#if 1//(GUI_EMENATE == 0)	//DEFAULT
										#if TO_REMOVE_FLASHING_N_OTHER
											g_test_results_to_db.Test_Results[FLASHING] = TEST_PASS;
											GUIPublishTestStatus(FLASHING, TEST_PASS);
										#endif
									#elif (GUI_EMENATE == 1)
										g_test_results_to_db.Test_Results[MB_FLASHING] = TEST_PASS;
										GUIPublishTestStatus(MB_FLASHING, TEST_PASS);
									#endif

									sleep(1);
									battery_voltage = read_battery_voltage();
									if(battery_voltage != 0){
										if(battery_voltage >= 3700){
											if (g_open_gui) {
												GUIPublishUserAction(" ", FALSE);
												GUIPublishUserStatus("Disconnecting the Battery as it is charged enough");
											}
											CLIPrint(WARNING,"Disconnecting the Battery as it is charged enough\n");
											SendIBMsgOnUART(DISCONNECT_BATTERY_STR_TO_IB, TRUE);
											sleep(2);
										}
									}
									SendIBMsgOnUART(FLASH_COMPLETE_STR_TO_IB, TRUE);
									if (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') {
										if (g_open_gui) {
											GUIPublishUserStatus(" ");
											GUIPublishUserAction("Wait for DUT power ON", TRUE);
										}
										CLIPrint(INFO, "Wait for DUT power ON!\n");
										sleep(DUT_POWER_ON_COMP);
										
										
										SendDUTMsgOnUART(LOGIN_AS_ROOT_DUT, FALSE);
										sleep(2);

									
										SendDUTMsgOnUART(STOP_KERNEL_PRINTS, FALSE);
										sleep(2);
										//SendDUTMsgOnUART(DUT_TEST_UTILITY_FILE" "DUT_TEST_UTILITY_TEST_ALL, FALSE);
										if (!strcmp(dut_cli_utility_args, " 0")) {
											char temp_buf[INPUT_BUF_SIZE] = {0};
											sprintf(temp_buf, "%s%s", DUT_TEST_UTILITY_FILE, dut_cli_utility_args);
										
											SendDUTMsgOnUART(temp_buf, FALSE);
										} 
										else
										{
											char temp_buf[INPUT_BUF_SIZE] = {0};
											sprintf(temp_buf, "%s 99%s", DUT_TEST_UTILITY_FILE, dut_cli_utility_args);
											
											SendDUTMsgOnUART(temp_buf, FALSE);
										}
										SetTestTimer(&g_dut_test_timer, DUT_IDLE_TIMEOUT);
					                                        g_check_dut_uart_comm = TRUE;

										if (g_open_gui) {
											GUIPublishUserStatus(" ");
											GUIPublishUserAction("Functional Testing Started!\nTests are running in background... Please wait for results to appear!", TRUE);
										}
										CLIPrint(INFO_BOLD, "\n\n");
										CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++\n");
										CLIPrint(INFO_BOLD, "|   Functional Testing Started   |\n");
										CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++\n");
										CLIPrint(INFO, "Tests are running in background... Please wait for results to appear!\n");
										ChangeState(HOST_STATE_FUNC_TEST);
									} else {
										sleep(2);
										//SendIBMsgOnUART(TEST_COMPLETE_STR, TRUE);
										ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
									}
									break;
								} else {
									if (g_open_gui) {
										GUIPublishUserAction(" ", FALSE);
										GUIPublishUserStatus("Sub-1 GHz Flash Failed");
									}
									strcat(g_test_results_to_db.Remarks, "Sub-1 GHz Flash Failed\n");
								}
							} else {
								if (g_open_gui) {
									GUIPublishUserAction(" ", FALSE);
									GUIPublishUserStatus("BLE Flash Failed");
								}
								strcat(g_test_results_to_db.Remarks, "BLE Flash Failed\n");
							}
						} else {
							if (g_open_gui) {
								GUIPublishUserAction(" ", FALSE);
								GUIPublishUserStatus("MPU Flash Failed");
							}
							strcat(g_test_results_to_db.Remarks, "MPU Flash Failed\n");
						}
					} 
					else 
					{
						if (g_open_gui) {
							GUIPublishUserAction(" ", FALSE);
							GUIPublishUserStatus("MCU Flash Failed");
						}
						strcat(g_test_results_to_db.Remarks, "MCU Flash Failed\n");
					}
					#endif

					#if 1//(GUI_EMENATE == 0)	//DEFAULT
						#if TO_REMOVE_FLASHING_N_OTHER
							g_test_results_to_db.Test_Results[FLASHING] = TEST_FAIL;
							GUIPublishTestStatus(FLASHING, TEST_FAIL);
						#endif
					#elif (GUI_EMENATE == 1)
						#if TO_REMOVE_FLASHING_N_OTHER
							g_test_results_to_db.Test_Results[MB_FLASHING] = TEST_FAIL;
							GUIPublishTestStatus(MB_FLASHING, TEST_FAIL);
						#endif
					#endif

					SendIBMsgOnUART(FLASH_COMPLETE_STR_TO_IB, TRUE);
					sleep(1);
					SendIBMsgOnUART(TEST_COMPLETE_STR, TRUE);
					sleep(1);
					ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
				} 
				#endif
				//else 
				{
				//c commented	sleep(1);

					#if 0 //c - commented
					//c 2026.11.30 if (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') 
					if (my_g_do_functional_testing == 1)
					{
						CLIPrint(0, "\t\t myDebug_\"g_do_functional_testing_0 - yes \" \n");	//c - hitted

						#if SEEMS_NOT_REQ	//c 
						battery_voltage = read_battery_voltage();
						if(battery_voltage != 0)
						{
							if(battery_voltage >= 3700)
							{
								if (g_open_gui) {
									GUIPublishUserAction(" ", FALSE);
									GUIPublishUserStatus("Disconnecting the Battery as it is charged enough");
								}
								CLIPrint(WARNING,"Disconnecting the Battery as it is charged enough\n");
								SendIBMsgOnUART(DISCONNECT_BATTERY_STR_TO_IB, TRUE);
								sleep(2);
							}
						}
						#endif
					}
					

					//c commented SendIBMsgOnUART(FLASH_COMPLETE_STR_TO_IB, TRUE);	//c - 3rd sent to IB
					CLIPrint(0, "\t\t myDebug_3rd sent to IB \n");	//c
				//c commented	sleep(1);
					//c SendIBMsgOnUART(c_START_FUN_TEST_STR_TO_IB, TRUE);	//c - added
					
					#endif

					//c 2026.11.30 if (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') 
					if (my_g_do_functional_testing == 1)
					{
						if (g_open_gui) 
						{
							GUIPublishUserStatus(" ");
							GUIPublishUserAction("Wait for DUT power ON", TRUE);
						}

						#if 0 //c - commented
					//c - oc CLIPrint(INFO, "Wait for DUT power ON!\n");
						CLIPrint(INFO, "\nWait for DUT power ON_1!\n");	//c
						CLIPrint(INFO, "Wait for DUT power ON_2!\n");	//c
					//c - oc	sleep(DUT_POWER_ON_COMP);
						CLIPrint(INFO, "Wait for DUT power ON_3!\n");
						
						SendDUTMsgOnUART(LOGIN_AS_ROOT_DUT, FALSE);
						CLIPrint(INFO, "Wait for DUT power ON_4!\n");
						sleep(2);
						
						SendDUTMsgOnUART(STOP_KERNEL_PRINTS, FALSE);
						sleep(2);
						CLIPrint(INFO, "Wait for DUT power ON_5!\n");
						//SendDUTMsgOnUART(DUT_TEST_UTILITY_FILE" "DUT_TEST_UTILITY_TEST_ALL, FALSE);
						if (!strcmp(dut_cli_utility_args, " 0")) 
						{
							char temp_buf[INPUT_BUF_SIZE] = {0};
							sprintf(temp_buf, "%s%s", DUT_TEST_UTILITY_FILE, dut_cli_utility_args);
						
							SendDUTMsgOnUART(temp_buf, FALSE);
						} 
						else 
						{
							char temp_buf[INPUT_BUF_SIZE] = {0};
							sprintf(temp_buf, "%s 99%s", DUT_TEST_UTILITY_FILE, dut_cli_utility_args);
							
							SendDUTMsgOnUART(temp_buf, FALSE);
						}
						#endif

						//c SetTestTimer(&g_dut_test_timer, DUT_IDLE_TIMEOUT);
					    //c g_check_dut_uart_comm = TRUE;

						if (g_open_gui) 
						{
							GUIPublishUserStatus(" ");
							GUIPublishUserAction("Functional Testing Started!\nTests are running in background... Please wait for results to appear!", TRUE);
						}
						CLIPrint(INFO_BOLD, "\n\n");
						CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++\n");
						CLIPrint(INFO_BOLD, "|   Functional Testing Started   |\n");
						CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++\n");
						CLIPrint(INFO, "Tests are running in background... Please wait for results to appear!\n");
												
						//SendIBMsgOnUART(c_START_FUN_TEST_STR_TO_IB, TRUE);	//c - added

						SetTestTimer(&g_ib_test_timer, IB_IDLE_TIMEOUT);
						g_check_ib_uart_comm = TRUE;

						ChangeState(HOST_STATE_FUNC_TEST);
						init_HOST_STATE_FUNC_TEST = 0;
					} 
					else 
					{
						//c 2026.12.01 sleep(2);

						ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
					}
				}
				
				break;
			}
			
			case HOST_STATE_FUNC_TEST:				//c state_8: testDecision
			{
				if(init_HOST_STATE_FUNC_TEST == 0)
				{
					#if MY_DEBUG
						CLIPrint(0, "\t\t myDebug_\"entered HOST_STATE_FUNC_TEST \" \n");	//c - added
					#endif

					init_HOST_STATE_FUNC_TEST = 1;
				}
				else //if(init_HOST_STATE_FUNC_TEST == 1)
				{
					#if !INDIVIDUAL_TEST_CASE
					{
						#if MY_DEBUG
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[0] = %d \r\n", g_funct_test_menu_selected_items[0]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[1] = %d \r\n", g_funct_test_menu_selected_items[1]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[2] = %d \r\n", g_funct_test_menu_selected_items[2]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[3] = %d \r\n", g_funct_test_menu_selected_items[3]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[4] = %d \r\n", g_funct_test_menu_selected_items[4]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[5] = %d \r\n", g_funct_test_menu_selected_items[5]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[6] = %d \r\n", g_funct_test_menu_selected_items[6]);	//c - added
							CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[7] = %d \r\n", g_funct_test_menu_selected_items[7]);	//c - added
						#endif

						static volatile uint8_t state = 0;
						static int n = 0, p = 0;

						for(volatile uint8_t i = 2; i < MAX_TEST_ID; )
						{
							ret = ReceiveMsgFromQueue(uart_buff);

							#if (UART_FAIL_DETECTION == 0)
								if(g_end_test_uart_idle)
								{
									IB_UART_Failed = 1;
									ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
									break;
								}
							#endif

							if(g_funct_test_menu_selected_items[i-1] == 1)
							{
								if(state == 0)
								{
									GUIPublishTestStatus(i, TEST_START);
									
									#if UART_FAIL_DETECTION
										if(SendIBMsgOnUART(c_str[i], TRUE) != TRUE)
										{
											IB_UART_Failed = 1;
											#if 1//MY_DEBUG
												CLIPrint(0, "myDebug_SendIBMsgOnUART_return_false\n\r");
											#endif
											
											break;
										}
									#else
										SendIBMsgOnUART(c_str[i], TRUE);	
									#endif

									sleep(1);
									state = 1;
								}
								else if(state == 1)
								{
									if( ret == 9 )	
									{
										//state = 2;
									}
									else if( ret == (10 + i) )	
									{
										g_test_results_to_db.Test_Results[i] = TEST_PASS;
										GUIPublishTestStatus(i, TEST_PASS);
										
										state = 2;
									}
									else if( ret == (50 + i) )
									{
										g_test_results_to_db.Test_Results[i] = TEST_FAIL;
										GUIPublishTestStatus(i, TEST_FAIL);
										
										state = 2;
										g_final_test_result = FALSE;	//c - added
									}
									else if( ret == 500 ){ }
									else if( ret == 5 )	{ /*time-out*/ }
									else
									{
										n = ret;
										if(n != p)
										{
											#if MY_DEBUG
												CLIPrint(0, "myDebug_ret received %d \r\n", ret);	//c - added
											#endif
											p = n;
										}

										#if MY_DEBUG
											CLIPrint(0, "myDebug_ret received %d \r\n", ret);	//c - added
										#endif
									}
								}
								else if(state == 2)
								{
									#if MY_DEBUG
										CLIPrint(0, "myDebug_i = %d \r\n", i);	//c - added
									#endif

									i++;
									//sleep(1);
									state = 0;
									n = p = ret;
								}
							}
							else 
							{
								#if MY_DEBUG
									CLIPrint(0, "myDebug_g_funct_test_menu_selected_items[%d] is not selected \r\n", (i - 1) );	//c - added
								#endif

								i++;
								state = 0;
								n = p = ret;
							}
						}

						{	//c test completion
							//c g_check_dut_uart_comm = FALSE;
							
							if(IB_UART_Failed == FALSE)
							{
								GUIPublishUserAction("Testing completed! Fetching the Logs from DUT. please wait...",TRUE);
							}
								
							g_check_ib_uart_comm = FALSE;
							//c 2026.12.02 sleep(2);
							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
						}
					}
					#endif
					
					#if INDIVIDUAL_TEST_CASE
						ret = ReceiveMsgFromQueue(uart_buff);
						//GUIPublishUserAction("Functional Testing Started!\nTests are running in background... Please wait for results to appear!", TRUE);
						if (ret == MSG_UART_FAIL) 
						{
							break;
						} 
						else if (ret == TEST_END_MISMATCH_HW_FW) 
						{
							g_check_dut_uart_comm = FALSE;
							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
						} 
						else if (ret == TEST_COMPLETE) 
						{
							//CLIPrint(0, "\t\t myDebug_\"Completed_HOST_STATE_FUNC_TEST_0 \" \n");	//c - added

							g_check_dut_uart_comm = FALSE;
							GUIPublishUserAction("Testing completed! Fetching the Logs from DUT. please wait...",TRUE);
							//CLIPrint(0, "\t\t myDebug_\"Completed_HOST_STATE_FUNC_TEST_1 \" \n");	//c - added
							//c - commented GetTestFailureLogsFromDUT();
							//CLIPrint(0, "\t\t myDebug_\"Completed_HOST_STATE_FUNC_TEST_2 \" \n");	//c - added
							sleep(2);
							//SendIBMsgOnUART(TEST_COMPLETE_STR, TRUE);
							//CLIPrint(0, "\t\t myDebug_\"Completed_HOST_STATE_FUNC_TEST_3 \" \n");	//c - added
							ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
							//CLIPrint(0, "\t\t myDebug_\"Completed_HOST_STATE_FUNC_TEST_4 \" \n");	//c - added
						} 
						else if(ret == 9)	
						{
							//GUIPublishTestStatus(0, TEST_START);

							GUIPublishTestStatus(GREEN_LED_TEST, TEST_START);
							SendIBMsgOnUART(c_GREEN_LED_TEST_STR_TO_IB, TRUE);
						}	
						else if( ret == (10 + IMPEDANCE_TEST) ){}
						else if( ret == (10 + VOLTAGE_TEST) ){}
						//2nd to 10th - begin
						else if( ret == (10 + GREEN_LED_TEST) )					//2nd
						{
							g_test_results_to_db.Test_Results[GREEN_LED_TEST] = TEST_PASS;
							GUIPublishTestStatus(GREEN_LED_TEST, TEST_PASS);

							GUIPublishTestStatus(RED_LED_TEST, TEST_START);
							SendIBMsgOnUART(c_RED_LED_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + RED_LED_TEST) )					//3rd
						{
							g_test_results_to_db.Test_Results[RED_LED_TEST] = TEST_PASS;
							GUIPublishTestStatus(RED_LED_TEST, TEST_PASS);

							GUIPublishTestStatus(ECHO_BG22_TEST, TEST_START);
							SendIBMsgOnUART(c_ECHO_BG22_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + ECHO_BG22_TEST) )					//4th
						{
							g_test_results_to_db.Test_Results[ECHO_BG22_TEST] = TEST_PASS;
							GUIPublishTestStatus(ECHO_BG22_TEST, TEST_PASS);

							GUIPublishTestStatus(BT_START_MG26_TEST, TEST_START);
							SendIBMsgOnUART(c_BT_START_MG26_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BT_START_MG26_TEST) )				//5th
						{
							g_test_results_to_db.Test_Results[BT_START_MG26_TEST] = TEST_PASS;
							GUIPublishTestStatus(BT_START_MG26_TEST, TEST_PASS);

							GUIPublishTestStatus(BT_STOP_MG26_TEST, TEST_START);
							SendIBMsgOnUART(c_BT_STOP_MG26_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BT_STOP_MG26_TEST) )				//6th
						{
							g_test_results_to_db.Test_Results[BT_STOP_MG26_TEST] = TEST_PASS;
							GUIPublishTestStatus(BT_STOP_MG26_TEST, TEST_PASS);

							GUIPublishTestStatus(PIR_MOTION_LOG_START_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_MOTION_LOG_START_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + PIR_MOTION_LOG_START_TEST) )		//7th
						{
							g_test_results_to_db.Test_Results[PIR_MOTION_LOG_START_TEST] = TEST_PASS;
							GUIPublishTestStatus(PIR_MOTION_LOG_START_TEST, TEST_PASS);

							GUIPublishTestStatus(PIR_MOTION_LOG_STOP_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_MOTION_LOG_STOP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + PIR_MOTION_LOG_STOP_TEST) )		//8th
						{
							g_test_results_to_db.Test_Results[PIR_MOTION_LOG_STOP_TEST] = TEST_PASS;
							GUIPublishTestStatus(PIR_MOTION_LOG_STOP_TEST, TEST_PASS);

							GUIPublishTestStatus(PIR_START_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_START_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + PIR_START_TEST) )						//9th
						{
							g_test_results_to_db.Test_Results[PIR_START_TEST] = TEST_PASS;
							GUIPublishTestStatus(PIR_START_TEST, TEST_PASS);

							GUIPublishTestStatus(PIR_STOP_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_STOP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + PIR_STOP_TEST) )				//10th
						{
							g_test_results_to_db.Test_Results[PIR_STOP_TEST] = TEST_PASS;
							GUIPublishTestStatus(PIR_STOP_TEST, TEST_PASS);

							GUIPublishTestStatus(VBATT_SNS_HW_REV_EN_TEST, TEST_START);
							SendIBMsgOnUART(c_VBATT_SNS_HW_REV_EN_TEST_STR_TO_IB, TRUE);	
						}
						//2nd to 10th - end
						//11th to 15th - begin
						else if( ret == (10 + VBATT_SNS_HW_REV_EN_TEST) )				//11th
						{
							g_test_results_to_db.Test_Results[VBATT_SNS_HW_REV_EN_TEST] = TEST_PASS;
							GUIPublishTestStatus(VBATT_SNS_HW_REV_EN_TEST, TEST_PASS);

							GUIPublishTestStatus(VBATT_SNS_HW_REV_DIS_TEST, TEST_START);
							SendIBMsgOnUART(c_VBATT_SNS_HW_REV_DIS_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + VBATT_SNS_HW_REV_DIS_TEST) )					//12th
						{
							g_test_results_to_db.Test_Results[VBATT_SNS_HW_REV_DIS_TEST] = TEST_PASS;
							GUIPublishTestStatus(VBATT_SNS_HW_REV_DIS_TEST, TEST_PASS);

							GUIPublishTestStatus(ETHERNET_TEST, TEST_START);
							SendIBMsgOnUART(c_ETHERNET_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + ETHERNET_TEST) )			//13th
						{
							g_test_results_to_db.Test_Results[ETHERNET_TEST] = TEST_PASS;
							GUIPublishTestStatus(ETHERNET_TEST, TEST_PASS);

							GUIPublishTestStatus(FLASH_TEST, TEST_START);
							SendIBMsgOnUART(c_FLASH_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + FLASH_TEST) )						//14th
						{
							g_test_results_to_db.Test_Results[FLASH_TEST] = TEST_PASS;
							GUIPublishTestStatus(FLASH_TEST, TEST_PASS);

							GUIPublishTestStatus(BT_START_BG22_TEST, TEST_START);
							SendIBMsgOnUART(c_BT_START_BG22_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BT_START_BG22_TEST) )							//15th
						{
							g_test_results_to_db.Test_Results[BT_START_BG22_TEST] = TEST_PASS;
							GUIPublishTestStatus(BT_START_BG22_TEST, TEST_PASS);

							GUIPublishTestStatus(BG22_RESET_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_RESET_TEST_STR_TO_IB, TRUE);	
						}
						//11th to 15th - end
						//15th to 20th - begin
						else if( ret == (10 + BG22_RESET_TEST) )							//16th
						{
							g_test_results_to_db.Test_Results[BG22_RESET_TEST] = TEST_PASS;
							GUIPublishTestStatus(BG22_RESET_TEST, TEST_PASS);

							GUIPublishTestStatus(BG22_FW_DOWNLOAD_SIGNAL_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_FW_DOWNLOAD_SIGNAL_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BG22_FW_DOWNLOAD_SIGNAL_TEST) )					//17th
						{
							g_test_results_to_db.Test_Results[BG22_FW_DOWNLOAD_SIGNAL_TEST] = TEST_PASS;
							GUIPublishTestStatus(BG22_FW_DOWNLOAD_SIGNAL_TEST, TEST_PASS);

							GUIPublishTestStatus(BG22_SLEEP_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_SLEEP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BG22_SLEEP_TEST) )									//18th
						{
							g_test_results_to_db.Test_Results[BG22_SLEEP_TEST] = TEST_PASS;
							GUIPublishTestStatus(BG22_SLEEP_TEST, TEST_PASS);

							GUIPublishTestStatus(BG22_SLEEP_WAKEUP_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_SLEEP_WAKEUP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BG22_SLEEP_WAKEUP_TEST) )						//19th
						{
							g_test_results_to_db.Test_Results[BG22_SLEEP_WAKEUP_TEST] = TEST_PASS;
							GUIPublishTestStatus(BG22_SLEEP_WAKEUP_TEST, TEST_PASS);

							GUIPublishTestStatus(BG22_RF_EN_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_RF_EN_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (10 + BG22_RF_EN_TEST) )							//20th
						{
							g_test_results_to_db.Test_Results[BG22_RF_EN_TEST] = TEST_PASS;
							GUIPublishTestStatus(BG22_RF_EN_TEST, TEST_PASS);

							GUIPublishTestStatus(BG22_RF_DIS_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_RF_DIS_TEST_STR_TO_IB, TRUE);	
						}
						//15th to 20th - end
						//21th to 25th - begin
						else if( ret == (10 + BG22_RF_DIS_TEST) )							//20th
						{
							g_test_results_to_db.Test_Results[BG22_RF_DIS_TEST] = TEST_PASS;
							GUIPublishTestStatus(BG22_RF_DIS_TEST, TEST_PASS);

							//GUIPublishTestStatus(DOOR_SENSOR_TEST, TEST_START);
							//SendIBMsgOnUART(c_DOOR_SENSOR_TEST_STR_TO_IB, TRUE);	

							{	//test-completed
								g_check_dut_uart_comm = FALSE;
								GUIPublishUserAction("Testing completed! Fetching the Logs from DUT. please wait...",TRUE);
								sleep(2);
								ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
							}
						}
						//...
						//21th to 25th - end

						
						//15th to 20th - end
						else if( ret == (50 + IMPEDANCE_TEST) ){}
						else if( ret == (50 + VOLTAGE_TEST) ){}
						//2nd to 10th - begin
						else if( ret == (50 + GREEN_LED_TEST) )			//2nd
						{
							g_test_results_to_db.Test_Results[GREEN_LED_TEST] = TEST_FAIL;
							GUIPublishTestStatus(GREEN_LED_TEST, TEST_FAIL);

							GUIPublishTestStatus(RED_LED_TEST, TEST_START);
							SendIBMsgOnUART(c_RED_LED_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + RED_LED_TEST) )			//3rd
						{
							g_test_results_to_db.Test_Results[RED_LED_TEST] = TEST_FAIL;
							GUIPublishTestStatus(RED_LED_TEST, TEST_FAIL);

							GUIPublishTestStatus(ECHO_BG22_TEST, TEST_START);
							SendIBMsgOnUART(c_ECHO_BG22_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + ECHO_BG22_TEST) )			//4th
						{
							g_test_results_to_db.Test_Results[ECHO_BG22_TEST] = TEST_FAIL;
							GUIPublishTestStatus(ECHO_BG22_TEST, TEST_FAIL);

							GUIPublishTestStatus(BT_START_MG26_TEST, TEST_START);
							SendIBMsgOnUART(c_BT_START_MG26_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BT_START_MG26_TEST) )			//5th
						{
							g_test_results_to_db.Test_Results[BT_START_MG26_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BT_START_MG26_TEST, TEST_FAIL);

							GUIPublishTestStatus(BT_STOP_MG26_TEST, TEST_START);
							SendIBMsgOnUART(c_BT_STOP_MG26_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BT_STOP_MG26_TEST) )		//6th
						{
							g_test_results_to_db.Test_Results[BT_STOP_MG26_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BT_STOP_MG26_TEST, TEST_FAIL);

							GUIPublishTestStatus(PIR_MOTION_LOG_START_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_MOTION_LOG_START_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + PIR_MOTION_LOG_START_TEST) )		//7th
						{
							g_test_results_to_db.Test_Results[PIR_MOTION_LOG_START_TEST] = TEST_FAIL;
							GUIPublishTestStatus(PIR_MOTION_LOG_START_TEST, TEST_FAIL);

							GUIPublishTestStatus(PIR_MOTION_LOG_STOP_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_MOTION_LOG_STOP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + PIR_MOTION_LOG_STOP_TEST) )			//8th
						{
							g_test_results_to_db.Test_Results[PIR_MOTION_LOG_STOP_TEST] = TEST_FAIL;
							GUIPublishTestStatus(PIR_MOTION_LOG_STOP_TEST, TEST_FAIL);

							GUIPublishTestStatus(PIR_START_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_START_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + PIR_START_TEST) )			//9th
						{
							g_test_results_to_db.Test_Results[PIR_START_TEST] = TEST_FAIL;
							GUIPublishTestStatus(PIR_START_TEST, TEST_FAIL);

							GUIPublishTestStatus(PIR_STOP_TEST, TEST_START);
							SendIBMsgOnUART(c_PIR_STOP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + PIR_STOP_TEST) )	//10th
						{
							g_test_results_to_db.Test_Results[PIR_STOP_TEST] = TEST_FAIL;
							GUIPublishTestStatus(PIR_STOP_TEST, TEST_FAIL);

							GUIPublishTestStatus(VBATT_SNS_HW_REV_EN_TEST, TEST_START);
							SendIBMsgOnUART(c_VBATT_SNS_HW_REV_EN_TEST_STR_TO_IB, TRUE);	
						}
						//2nd to 10th - end
						//11th to 15th - begin
						else if( ret == (50 + VBATT_SNS_HW_REV_EN_TEST) )				//11th
						{
							g_test_results_to_db.Test_Results[VBATT_SNS_HW_REV_EN_TEST] = TEST_FAIL;
							GUIPublishTestStatus(VBATT_SNS_HW_REV_EN_TEST, TEST_FAIL);

							GUIPublishTestStatus(VBATT_SNS_HW_REV_DIS_TEST, TEST_START);
							SendIBMsgOnUART(c_VBATT_SNS_HW_REV_DIS_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + VBATT_SNS_HW_REV_DIS_TEST) )					//12th
						{
							g_test_results_to_db.Test_Results[VBATT_SNS_HW_REV_DIS_TEST] = TEST_FAIL;
							GUIPublishTestStatus(VBATT_SNS_HW_REV_DIS_TEST, TEST_FAIL);

							GUIPublishTestStatus(ETHERNET_TEST, TEST_START);
							SendIBMsgOnUART(c_ETHERNET_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + ETHERNET_TEST) )			//13th
						{
							g_test_results_to_db.Test_Results[ETHERNET_TEST] = TEST_FAIL;
							GUIPublishTestStatus(ETHERNET_TEST, TEST_FAIL);

							GUIPublishTestStatus(FLASH_TEST, TEST_START);
							SendIBMsgOnUART(c_FLASH_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + FLASH_TEST) )						//14th
						{
							g_test_results_to_db.Test_Results[FLASH_TEST] = TEST_FAIL;
							GUIPublishTestStatus(FLASH_TEST, TEST_FAIL);

							GUIPublishTestStatus(BT_START_BG22_TEST, TEST_START);
							SendIBMsgOnUART(c_BT_START_BG22_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BT_START_BG22_TEST) )							//15th
						{
							g_test_results_to_db.Test_Results[BT_START_BG22_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BT_START_BG22_TEST, TEST_FAIL);

							GUIPublishTestStatus(BG22_RESET_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_RESET_TEST_STR_TO_IB, TRUE);	
						}
						//11th to 15th - end
						//15th to 20th - begin
						else if( ret == (50 + BG22_RESET_TEST) )								//16th
						{
							g_test_results_to_db.Test_Results[BG22_RESET_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BG22_RESET_TEST, TEST_FAIL);

							GUIPublishTestStatus(BG22_FW_DOWNLOAD_SIGNAL_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_FW_DOWNLOAD_SIGNAL_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BG22_FW_DOWNLOAD_SIGNAL_TEST) )							//17th
						{
							g_test_results_to_db.Test_Results[BG22_FW_DOWNLOAD_SIGNAL_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BG22_FW_DOWNLOAD_SIGNAL_TEST, TEST_FAIL);

							GUIPublishTestStatus(BG22_SLEEP_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_SLEEP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BG22_SLEEP_TEST) )									//18th
						{
							g_test_results_to_db.Test_Results[BG22_SLEEP_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BG22_SLEEP_TEST, TEST_FAIL);

							GUIPublishTestStatus(BG22_SLEEP_WAKEUP_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_SLEEP_WAKEUP_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BG22_SLEEP_WAKEUP_TEST) )						//19th
						{
							g_test_results_to_db.Test_Results[BG22_SLEEP_WAKEUP_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BG22_SLEEP_WAKEUP_TEST, TEST_FAIL);

							GUIPublishTestStatus(BG22_RF_EN_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_RF_EN_TEST_STR_TO_IB, TRUE);	
						}
						else if( ret == (50 + BG22_RF_EN_TEST) )							//20th
						{
							g_test_results_to_db.Test_Results[BG22_RF_EN_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BG22_RF_EN_TEST, TEST_FAIL);

							GUIPublishTestStatus(BG22_RF_DIS_TEST, TEST_START);
							SendIBMsgOnUART(c_BG22_RF_DIS_TEST_STR_TO_IB, TRUE);	
						}
						//15th to 20th - end
						//21st to 25th - begin
						else if( ret == (50 + BG22_RF_DIS_TEST) )							//20th
						{
							g_test_results_to_db.Test_Results[BG22_RF_EN_TEST] = TEST_FAIL;
							GUIPublishTestStatus(BG22_RF_EN_TEST, TEST_FAIL);
							
							{	//test-completed
								g_check_dut_uart_comm = FALSE;
								GUIPublishUserAction("Testing completed! Fetching the Logs from DUT. please wait...",TRUE);
								sleep(2);
								ChangeState(HOST_STATE_SAVE_TEST_RESULTS);
							}
						}
						//15th to 20th - end

						else if( ret >= 50 && ret < 80)				//individual-test-failed
						{
							GUIPublishTestStatus(ret, TEST_FAIL);
						}
					#endif
				}

				break;
			}
			
			case HOST_STATE_SAVE_TEST_RESULTS:
			{
				//c g_check_dut_uart_comm = FALSE;
				g_check_ib_uart_comm = FALSE;
				
				gettimeofday(&g_test_end_time, NULL);
				total_test_time = GetTimeDiff(&g_test_start_time, &g_test_end_time);

				#if 0	//c for LED pattern
				if ((g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') && g_led_daughter_board_test_performed) 
				{
					menu_input_msg_t input;
					input.msg_type = 1;
					input.menu_input = 0;
					memset(&input.input_buf, '\0', INPUT_BUF_SIZE);

					do 
					{
						
						if (g_open_gui) 
						{
							GUIPublishMsgWithYesNoPopup("Test Verification", "LED Daughter Board pattern correct:", "Yes", "No", 0);
							do 
							{
								ReadFromGUISocket(&g_gui_resp);
								gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
								if (app_cmd->info_id == RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP) 
								{
									if (app_cmd->info_int) 
									{
										strcpy(input.input_buf, "y");
									} 
									else 
									{
										strcpy(input.input_buf, "n");
									}
									break;
								}
							} while(TRUE);
						} 
						else 
						{
							CLIPrint(INPUT, "LED Daughter Board pattern correct [y/n]: ");
							if(scanf(" %[^ \n]", input.input_buf));
						}
                    } while ((strcmp(input.input_buf, "y")) && (strcmp(input.input_buf, "Y")) && (strcmp(input.input_buf, "N")) && (strcmp(input.input_buf, "n")));
					
                    if (!strcmp(input.input_buf, "Y") || !strcmp(input.input_buf, "y")) 
					{
                        g_test_results_to_db.Test_Results[BG22_SLEEP_WAKEUP_TEST] = TEST_PASS;
						if (g_open_gui) 
						{
							GUIPublishTestStatus(BG22_SLEEP_WAKEUP_TEST, TEST_PASS);
						}
						CLIPrint(INFO, "LED Daughter Board:PASS\n");
                    } 
					else 
					{
                        g_test_results_to_db.Test_Results[BG22_SLEEP_WAKEUP_TEST] = TEST_FAIL;
						if (g_open_gui) 
						{
							GUIPublishTestStatus(BG22_SLEEP_WAKEUP_TEST, TEST_FAIL);
						}
						CLIPrint(INFO, "LED Daughter Board:FAIL\n");
                    }
				}
				#endif

				#if 0 //c - commented
				if (g_final_test_result && (g_do_dut_retest != 'y' && g_do_dut_retest != 'Y') && 
					(g_do_imp_and_volt_testing == 'Y' || g_do_imp_and_volt_testing == 'y')) 
				{
					if (g_test_results_to_db.Test_Results[IMPEDANCE_TEST] != TEST_PASS) 
					{
						g_final_test_result = FALSE;
					}
					if (g_test_results_to_db.Test_Results[VOLTAGE_TEST] != TEST_PASS) 
					{
						g_final_test_result = FALSE;
					}
				}
				#endif

				#if TO_REMOVE_FLASHING_N_OTHER
					if (g_final_test_result && (g_do_dut_retest != 'y' && g_do_dut_retest != 'Y') && 
						(g_do_dut_testing_fw_flashing == 'Y' || g_do_dut_testing_fw_flashing == 'y')) 
					{
						if (g_test_results_to_db.Test_Results[FLASHING] != TEST_PASS) 
						{
							g_final_test_result = FALSE;
						}
					}
				#endif

				#if 0 //c - commented
				if (g_final_test_result && (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y')) 
				{
					for (int testing = GREEN_LED_TEST; testing < SQL_DB_TEST_RESULTS_COUNT; testing++) 
					{
						#if TO_REMOVE_FLASHING_N_OTHER
						if (testing == CONN_MODULE_POWER) 
						{
							continue;
						}
						#endif

						//printf("%d ; %d\n", testing - 5, g_funct_test_menu_selected_items[testing - 5]);
						//Getting Segfault on above printf
						if (g_test_results_to_db.Test_Results[testing] != TEST_PASS) 
						{
							#if EXTRA_TEST_CASES
								if (testing == BG22_RF_EN_TEST
								|| testing == BG22_RF_DIS_TEST
								|| testing == RESERVED_1_TEST
								|| testing == RESERVED_2_TEST
								|| testing == CAMERA_POWER_TEST
								|| testing == BRAKEPAD_TEST
								|| testing == CLEARANCE_LIGHT_TEST)
								{
									#if 0	//c - comment-out
									if (g_funct_test_menu_selected_items[TEST_ID_GPIO_MODULES_TEST]
									|| g_funct_test_menu_selected_items[0]) 
									{
										g_final_test_result = FALSE;
									}
									#endif
								} 
								else if (testing == FUEL_GAUGE_TEST
								|| testing == VEHICLE_POWER_TEST
								|| testing == SOLAR_POWER_TEST
								|| testing == BATTERY_POWER_TEST) 
								{
									if (g_funct_test_menu_selected_items[TEST_ID_RESERVED_1_TEST]
									|| g_funct_test_menu_selected_items[0]) 
									{
										g_final_test_result = FALSE;
									}

								} 
								else if (testing == ANALOG_SENSORS_TEST) 
								{
									if (g_funct_test_menu_selected_items[TEST_ID_BG22_RF_DIS_TEST]
									|| g_funct_test_menu_selected_items[0])
									{
										g_final_test_result = FALSE;
									}
								} 
							#else
								if (testing == BG22_RF_EN_TEST
								|| testing == BG22_RF_DIS_TEST
								|| testing == RESERVED_1_TEST)
								//|| testing == RESERVED_2_TEST)
								{
									#if 0	//c - comment-out
									if (g_funct_test_menu_selected_items[TEST_ID_GPIO_MODULES_TEST]
									|| g_funct_test_menu_selected_items[0]) 
									{
										g_final_test_result = FALSE;
									}
									#endif
								} 
							#endif
							#if TO_REMOVE_FLASHING_N_OTHER
							else if (testing == PRODUCTION_FLASHING) 
							{
								continue;
							} 
							#endif
							else if (g_funct_test_menu_selected_items[testing - 5] || g_funct_test_menu_selected_items[0]) 
							{
								g_final_test_result = FALSE;
							}
						}
					}
				}
				#endif

				#if 0
				if (g_final_test_result) 
				{
					//c char do_dut_production_fw_flashing = FALSE;
					SendIBMsgOnUART(ALL_TEST_PASS_STR, TRUE);
					if (g_open_gui) 
					{
						GUIPublishFinalTestResult(g_final_test_result);
					}
					CLIPrint(INPUT_BOLD, "\n\n -----------------------\n");
					CLIPrint(INPUT_BOLD, "|  FINAL RESULT : PASS  |\n");
					CLIPrint(INPUT_BOLD, " -----------------------\n");

					#if TO_REMOVE_FLASHING_N_OTHER
						if ((g_do_dut_production_fw_flashing == 'Y' || g_do_dut_production_fw_flashing == 'y')) 
						{
							if ((g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') && (g_funct_test_menu_selected_items[0])) {
								do_dut_production_fw_flashing = TRUE;
							} else {
													menu_input_msg_t input;
												input.msg_type = 1;
													input.menu_input = 0;
													memset(&input.input_buf, '\0', INPUT_BUF_SIZE);

													do {
									memset(&g_gui_msg_popup_info, '0', POPUP_MSG_SIZE);

									if ((g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') 
									&& (!g_funct_test_menu_selected_items[0])) {
										if (g_open_gui) {
											strcpy(g_gui_msg_popup_info, "Want to Flash Production FW?");
										}
																CLIPrint(INPUT, "Want to Flash Production FW? [y/n]: ");
									} else if (g_do_functional_testing == 'n' || g_do_functional_testing == 'N') {
										if (g_do_dut_testing_fw_flashing == 'Y' || g_do_dut_testing_fw_flashing == 'y') {
											if (g_open_gui) {
												strcpy(g_gui_msg_popup_info, "Functional Testing was not performed in the current cycle\n\nStill want to Flash Production FW?");
											}
																	CLIPrint(WARNING, "Functional Testing was not performed in the current cycle\n");
											CLIPrint(INPUT,"\\-> still want to Flash Production FW? [y/n]: ");
										}  else if (g_do_dut_testing_fw_flashing == 'N' || g_do_dut_testing_fw_flashing == 'n') {
											if (g_open_gui) {
												strcpy(g_gui_msg_popup_info, "Flashing and Functional Testing was not performed in the current cycle\n\nStill want to Flash Production FW?");
											}
																	CLIPrint(WARNING, "Flashing and Functional Testing was not performed in the current cycle\n");
											CLIPrint(INPUT,"\\-> still want to Flash Production FW? [y/n]: ");
										}
									}

									if (g_open_gui) {
										GUIPublishMsgWithYesNoPopup("Production FW Flashing", g_gui_msg_popup_info, "Yes", "No", 0);
										do {
											ReadFromGUISocket(&g_gui_resp);
											gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
											if (app_cmd->info_id == RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP) {
												if (app_cmd->info_int) {
													strcpy(input.input_buf, "y");
												} else {
													strcpy(input.input_buf, "n");
												}
												break;
											}
										} while(TRUE);
									} else {
																if(scanf(" %[^ \n]", input.input_buf));	
									}
													} while ((strcmp(input.input_buf, "y")) && (strcmp(input.input_buf, "Y"))
									&& (strcmp(input.input_buf, "N")) && (strcmp(input.input_buf, "n")));

								if ((!strcmp(input.input_buf, "y")) || (!strcmp(input.input_buf, "Y"))) {
									if (g_do_functional_testing == 'n' || g_do_functional_testing == 'N') {
										if (g_open_gui) {
											GUIPublishUserStatus(" ");
											GUIPublishUserAction("Wait for DUT power ON!", TRUE);
										}
										CLIPrint(INFO, "Wait for DUT power ON!\n");
										sleep(DUT_POWER_ON_COMP);
										SendDUTMsgOnUART(LOGIN_AS_ROOT_DUT, FALSE);
										sleep(2);
										SendDUTMsgOnUART(STOP_KERNEL_PRINTS, FALSE);
										sleep(2);
									}

									if (g_open_gui) {
										GUIPublishUserStatus("Production Firmware Flashing Started!");
										GUIPublishUserAction("", FALSE);
									}
									CLIPrint(INFO_BOLD, "\n\n");
									CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++++++++++++\n");
									CLIPrint(INFO_BOLD, "|   Production Firmware Flashing Started   |\n");
									CLIPrint(INFO_BOLD, "++++++++++++++++++++++++++++++++++++++++++++\n");
									do_dut_production_fw_flashing = TRUE;
								}
							}
						}
					#endif

					#if TO_REMOVE_FLASHING_N_OTHER
						if (do_dut_production_fw_flashing) 
						{
							memset(&g_test_start_time, 0, sizeof(g_test_start_time));
							memset(&g_test_end_time, 0, sizeof(g_test_end_time));

							gettimeofday(&g_production_flash_start_time, NULL);

							if (PerformProductionFlashingOnDUT()) {
								CLIPrint(INPUT_BOLD, "\n\n ------------------------------\n");
								CLIPrint(INPUT_BOLD, "|  PRODUCTION FLASHING : PASS  |\n");
								CLIPrint(INPUT_BOLD, " ------------------------------\n");
							} else {
								CLIPrint(ERROR_BOLD, "\n\n ------------------------------\n");
								CLIPrint(ERROR_BOLD, "|  PRODUCTION FLASHING : FAIL  |\n");
								CLIPrint(ERROR_BOLD, " ------------------------------\n");
							}
							gettimeofday(&g_production_flash_end_time, NULL);
							total_production_flash_time = GetTimeDiff(&g_production_flash_start_time, &g_production_flash_end_time);
						}
					#endif
				} 
				else 
				{
					#if 0
						SendIBMsgOnUART(ALL_TEST_FAIL_STR, TRUE);
						if (g_open_gui) {
							GUIPublishFinalTestResult(g_final_test_result);
						}
						CLIPrint(ERROR_BOLD, "\n\n -----------------------\n");
						CLIPrint(ERROR_BOLD, "|  FINAL RESULT : FAIL  |\n");
						CLIPrint(ERROR_BOLD, " -----------------------\n");
					#endif
					#if 1
						//if(g_do_imp_and_volt_testing == 0 && g_do_functional_testing == 0)
						if(rx_var_Imp_n_Volt == 0 && rx_var_Func == 0)
						{	//c - added
							SendIBMsgOnUART(ALL_TEST_DISABLED_STR, TRUE);
							if (g_open_gui) 
							{
								//c GUIPublishFinalTestResult(g_final_test_result);
							}
							CLIPrint(ERROR_BOLD, "\n\n -----------------------\n");
							CLIPrint(ERROR_BOLD, "|  FINAL RESULT : Select Test  |\n");
							CLIPrint(ERROR_BOLD, " -----------------------\n");
						}
						else 
						{
							SendIBMsgOnUART(ALL_TEST_FAIL_STR, TRUE);
							if (g_open_gui) 
							{
								GUIPublishFinalTestResult(g_final_test_result);
							}
							CLIPrint(ERROR_BOLD, "\n\n -----------------------\n");
							CLIPrint(ERROR_BOLD, "|  FINAL RESULT : FAIL  |\n");
							CLIPrint(ERROR_BOLD, " -----------------------\n");
						}
					#endif
				}
				#endif

				#if 1
					#if 1//UART_FAIL_DETECTION
						if(rx_var_Imp_n_Volt == 0 && rx_var_Func == 0)
						{	//c - added
							#if MY_DEBUG
								CLIPrint(0, "myDebug_NoTest Selected Final Result \n\r");	//c
							#endif

							GUIPublishUserAction("Please reconfigure and select the test!!!", TRUE);
							GUIPublishUserStatus("No Test Selected!!!");
							
							sleep(4);

							ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
							break;
						}
						else 
						{
							if(IB_UART_Failed == TRUE)
							{
								GUIPublishUserAction("Please connect Interface-Board properly!!!", TRUE);
								GUIPublishUserStatus("UART Communication Failed!!!");
								
								sleep(4);

								ChangeState(HOST_STATE_EXIT);
								break;
							}
							else 
							{
								if (g_final_test_result) 
								{
									//c char do_dut_production_fw_flashing = FALSE;
									//c SendIBMsgOnUART(ALL_TEST_PASS_STR, TRUE);
									if (g_open_gui) 
									{
										GUIPublishFinalTestResult(g_final_test_result);
									}
									CLIPrint(INPUT_BOLD, "\n\n -----------------------\n");
									CLIPrint(INPUT_BOLD, "|  FINAL RESULT : PASS  |\n");
									CLIPrint(INPUT_BOLD, " -----------------------\n");
								} 
								else 
								{
									//c SendIBMsgOnUART(ALL_TEST_FAIL_STR, TRUE);
									if (g_open_gui) 
									{
										GUIPublishFinalTestResult(g_final_test_result);
									}
									CLIPrint(ERROR_BOLD, "\n\n -----------------------\n");
									CLIPrint(ERROR_BOLD, "|  FINAL RESULT : FAIL  |\n");
									CLIPrint(ERROR_BOLD, " -----------------------\n");
								}
							}
						}
					#else
						if(rx_var_Imp_n_Volt == 0 && rx_var_Func == 0)
						{	//c - added
							#if MY_DEBUG
								CLIPrint(0, "myDebug_NoTest Selected Final Result \n\r");	//c
							#endif

							GUIPublishUserAction("Please reconfigure and select the test!!!", TRUE);
							GUIPublishUserStatus("Please reconfigure and select the test!!!");
							
							sleep(4);

							ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
							break;
						}
						else 
						{
							if (g_final_test_result) 
							{
								//c char do_dut_production_fw_flashing = FALSE;
								//c SendIBMsgOnUART(ALL_TEST_PASS_STR, TRUE);
								if (g_open_gui) 
								{
									GUIPublishFinalTestResult(g_final_test_result);
								}
								CLIPrint(INPUT_BOLD, "\n\n -----------------------\n");
								CLIPrint(INPUT_BOLD, "|  FINAL RESULT : PASS  |\n");
								CLIPrint(INPUT_BOLD, " -----------------------\n");
							} 
							else 
							{
								//c SendIBMsgOnUART(ALL_TEST_FAIL_STR, TRUE);
								if (g_open_gui) 
								{
									GUIPublishFinalTestResult(g_final_test_result);
								}
								CLIPrint(ERROR_BOLD, "\n\n -----------------------\n");
								CLIPrint(ERROR_BOLD, "|  FINAL RESULT : FAIL  |\n");
								CLIPrint(ERROR_BOLD, " -----------------------\n");
							}
						}
					#endif
				#endif

				IB_UART_Failed = FALSE;

				sleep(1);
				//c SendIBMsgOnUART(TEST_COMPLETE_STR, TRUE);

				ConvertTimeMinSec(total_test_time + total_production_flash_time, &total_test_time_min, &total_test_time_sec);
				snprintf(g_test_results_to_db.Total_Test_Time, SQL_DB_TEST_TIME_BUF_LEN, "%d mins %d secs", total_test_time_min, total_test_time_sec);

				if (g_open_gui) 
				{
					GUIPublishTestTime();
					GUIPublishTestRemarks();
				}
				InsertResultsToDB();
				g_do_dut_retest = 'n';
				//memset(&g_test_results_to_db, 0, sizeof(g_test_results_to_db));
				if (g_open_gui) 
				{
					//c 2026.12.01 sleep(2);
					GUIPublishUserStatus("Testing completed!");
					//GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
				}
				CLIPrint(INFO, "Testing completed!\n\n");
				CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n");
				//ChangeState(HOST_STATE_SHOW_MENU);
				//c 2026.12.01 sleep(5);
				//c 2026.12.02 sleep(2);	//c - 2026.12.01
				AddSummaryOfTestCycleInLogFile();
				CloseDebugLogFile();
				
				CLIPrint(INFO, "\nUploading the Logs and Report\n");
				if (g_open_gui) 
				{
					GUIPublishUserStatus("Testing completed!\nUploading the Logs and Report...");
				}

				#if FTP_EN
					int ret = ftp_push_pcba_logs(g_uniq_tid, g_temp_pcba_number, g_temp_file_name, g_temp_file_path);
					switch (ret)
					{
						case -1:
							strcpy(g_temp_ftp_message, "Failed to connect FTP server... log upload failed!!!\nPlease check your internet connection\n");
							break;
						case 0:
							strcpy(g_temp_ftp_message, "Uploaded log to FTP server...\n");
							break;
						case 1:
							strcpy(g_temp_ftp_message, "Directory create stage Level Fail... log upload fail!!!\n");
							break;
						case 2:
							strcpy(g_temp_ftp_message, "copy failed or file already present... log upload fail!!!\n");
							break;
						case 3:
							strcpy(g_temp_ftp_message, "Buffer Overflow... log upload fail!!!\n");
							break;
						default: 
							strcpy(g_temp_ftp_message, "Unknown Error... log upload fail!!!\n");
							break;
					}
					CLIPrint(DEBUG, g_temp_ftp_message);
				#endif

				if (g_open_gui) 
				{
					GUIPublishUserStatus("Testing completed!");
					GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
				}
				//if (g_open_gui) {
				//	GUIPublishMsgWithYesNoPopup("Logs Upload", g_temp_ftp_message, "Go to Main Menu", NULL, 120);
				//	sleep(1);
				//}

				ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
				g_test_progress = FALSE;
				
				break;
			}

			case HOST_STATE_RETEST_DUT:
			{
				#if MY_DEBUG
					CLIPrint(0, "\t\t myDebug_\"Entered_HOST_STATE_RETEST_DUT \" \n");	//c - added
				#endif

				g_do_dut_retest = 'n';
				int fork_retry = INPUT_PROC_RETRY;

Retest_Fork_Retry:
				if (g_open_gui) {
					GUIPublishUserStatus(" ");
					GUIPublishUserAction(" ", FALSE);
					GUIPublishMsgWithYesNoPopup("Functional Retest", "Retest the DUT?", "Yes", "Main Menu", 0);
					do {
						ReadFromGUISocket(&g_gui_resp);
						gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
						if (app_cmd->info_id == RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP) {
							if (app_cmd->info_int) {
								g_do_dut_retest = 'y';
							} else {
								g_do_dut_retest = 'n';
							}
							break;
						}
					} while(TRUE);
				} else {
					if (fork_retry) {
						g_scanf_proc_pid = fork();
						if (g_scanf_proc_pid < 0) {
							fork_retry--;
							goto Retest_Fork_Retry;
						} else if (g_scanf_proc_pid == 0) {
							int mq_retry = INPUT_PROC_MQ_RETRY;
							menu_input_msg_t input;
							input.msg_type = 1;
							input.menu_input = 0;
							memset(&input.input_buf, '\0', INPUT_BUF_SIZE);

							do {
								CLIPrint(INPUT, "\nRetest the DUT? [y/n]:");
								if (scanf(" %c%*c", &input.yes_or_no));
							} while (input.yes_or_no != 'Y' && input.yes_or_no != 'y' 
								&& input.yes_or_no != 'N' && input.yes_or_no != 'n');

							do {
								if (msgsnd(g_mq_scanf_proc, &input, sizeof(input), IPC_NOWAIT) == -1) {
									perror("Error sending retest input to parent process!");
								} else {
									exit(EXIT_SUCCESS);
								}
							} while (--mq_retry);

							exit(EXIT_FAILURE);
						} else {
							int wstatus;
							menu_input_msg_t input;

							while(g_lever_state != LEVER_STATE_UP) {
								sleep(1);

								if (msgrcv(g_mq_scanf_proc, &input, sizeof(input), 1, IPC_NOWAIT) != -1) {
									g_do_dut_retest = input.yes_or_no;
									break;
								}

								if (waitpid(g_scanf_proc_pid, &wstatus, WNOHANG)) {
									break;
								}

								ReceiveMsgFromQueue(uart_buff);
							}
							ret = kill(g_scanf_proc_pid, SIGKILL);
							if (ret == -1) {
								perror("Could not kill child process for retest input!");
								sleep(1);
								exit(EXIT_FAILURE);
							}

							if (waitpid(g_scanf_proc_pid, &wstatus, WUNTRACED | WCONTINUED) == -1) {
								perror("Waitpid failed on killing child proc for retest input!");
								sleep(1);
								exit(EXIT_FAILURE);
							}
						}

					} else {
						printf("Could not create child process for retest input!");
						sleep(1);
						exit(EXIT_FAILURE);
					}
				}

				if (g_do_dut_retest == 'Y' || g_do_dut_retest == 'y') 
				{
					//SendIBMsgOnUART(DUT_RETEST_STR, TRUE);

					#if TO_REMOVE_FLASHING_N_OTHER
						if(g_did_dut_production_fw_flashing_ran == TRUE)
						{
							if (g_open_gui) 
							{
								GUIPublishUserStatus("Cannot be retested as Production Flashing happened previously!");
								GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
							}
							CLIPrint(ERROR, "Cannot be retested as Production Flashing happened previously!\n");
							CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n\n");
							ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
							g_do_dut_retest = 'n';
							break;
						}
					#endif

					//c 2026.11.30 if (g_do_imp_and_volt_testing == 'Y' || g_do_imp_and_volt_testing == 'y') 
					if(my_g_do_imp_and_volt_testing == 1)
					{
						if (g_test_results_to_db.Test_Results[IMPEDANCE_TEST] == TEST_FAIL) 
						{
							g_do_dut_retest = 'n';
							if (g_open_gui) 
							{
								GUIPublishUserStatus("Cannot be retested as Impedance testing failed previously!");
								GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
							}
							CLIPrint(ERROR, "Cannot be retested as Impedance testing failed previously!\n");
							CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n\n");
							ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);

							break;
						}
						if (g_test_results_to_db.Test_Results[VOLTAGE_TEST] == TEST_FAIL) 
						{
							g_do_dut_retest = 'n';
							if (g_open_gui) 
							{
								GUIPublishUserStatus("Cannot be retested as Voltage testing failed previously!");
								GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
							}
							CLIPrint(ERROR, "Cannot be retested as Voltage testing failed previously!\n");
							CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n\n");
							ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);

							break;
						}
					}

					#if TO_REMOVE_FLASHING_N_OTHER
						if (g_do_dut_testing_fw_flashing == 'Y' || g_do_dut_testing_fw_flashing == 'y') 
						{
							if (g_test_results_to_db.Test_Results[FLASHING] == TEST_FAIL) {
								g_do_dut_retest = 'n';
								if (g_open_gui) {
									GUIPublishUserStatus("Cannot be retested as Flashing failed previously!");
									GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
								}
								CLIPrint(ERROR, "Cannot be retested as Flashing failed previously!\n");
								CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n\n");
								ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
								break;
							}
						}
					#endif
					
					//c 2026.11.30 if (g_do_functional_testing == 'Y' || g_do_functional_testing == 'y') 
					if (my_g_do_functional_testing == 1)
					{
						memset(&g_test_results_to_db, 0, sizeof(g_test_results_to_db));
						if (g_open_gui) 
						{
							GUIResetAll();
							GUIInitAsPerTestConfig();
							GUIPublishUserStatus(" ");
							GUIPublishUserAction(" ", FALSE);
						}
						ChangeState(HOST_STATE_INIT_TESTS);
					} 
					else 
					{
						g_do_dut_retest = 'n';
						if (g_open_gui) 
						{
							GUIPublishUserStatus("Cannot be retested as functional testing is OFF!");
							GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
						}
						CLIPrint(ERROR, "Cannot be retested as functional testing is OFF!\n");
						CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n\n");
						ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
					}
				} 
				else if (g_do_dut_retest == 'N' || g_do_dut_retest == 'n') 
				{
					memset(&g_test_results_to_db, 0, sizeof(g_test_results_to_db));
					if (g_open_gui) 
					{
						GUIResetAll();
						GUIInitAsPerTestConfig();
						GUIPublishUserStatus("Skipping Retest and Loading Main Menu");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(INFO, "Skipping Retest and Loading Main Menu\n");
					ChangeState(HOST_STATE_SHOW_MENU);
				} 
				else 
				{
					if (g_open_gui) 
					{
						GUIPublishUserStatus(" ");
						GUIPublishUserAction("Please pull plunger/lever UP!!!", TRUE);
					}
					CLIPrint(INPUT, "Please pull plunger/lever UP!!!\n\n");
					ChangeState(HOST_STATE_WAIT_FOR_LEVER_UP);
				}

				break;
			}

			case HOST_STATE_WAIT_FOR_LEVER_UP:
			{
				#if SIMULATION_ON
					g_lever_state = LEVER_STATE_UP;	//c - added to make below condition true
				#endif

				if (g_lever_state == LEVER_STATE_UP) 
				{
					if (g_open_gui) 
					{
						GUIPublishUserAction("Please remove DUT from the Testjig Setup!!!\nOR Pull Down the plunger/lever to Retest or access Main Menu", TRUE);
					}
					CLIPrint(INPUT, "Please remove DUT from the Testjig Setup!!!\n\n");
					ChangeState(HOST_STATE_WAIT_FOR_DUT_OUT);

					#if SIMULATION_ON
						sleep(2);	//c - 2026.12.01
						g_lever_state = LEVER_STATE_DOWN;	//c - added - in correspondance to simulate 
					#endif
				}
				
				break;
			}

			case HOST_STATE_WAIT_FOR_DUT_OUT:
			{
				#if SIMULATION_ON
					g_dut_state = DUT_PLACEMENT_OUT_OF_SETUP;	//c - added to make below condition true
				#endif

				if (g_dut_state == DUT_PLACEMENT_OUT_OF_SETUP) 
				{
					memset(&g_test_results_to_db, 0, sizeof(g_test_results_to_db));
					if (g_open_gui) 
					{
						GUIResetAll();
						GUIInitAsPerTestConfig();
						GUIPublishUserStatus(" ");
						GUIPublishUserAction(" ", FALSE);
					}
					ChangeState(HOST_STATE_SHOW_MENU);

					#if SIMULATION_ON
						sleep(2);	//c - 2026.12.01
						g_dut_state = DUT_PLACEMENT_IN_SETUP;	//c - added - in correspondance to simulate 
					#endif
				} 
				else if (g_lever_state == LEVER_STATE_DOWN) 
				{
					ChangeState(HOST_STATE_RETEST_DUT);
				}

				break;
			}

			case HOST_STATE_SHOW_TEST_RESULTS:
				ShowDB();
				ChangeState(HOST_STATE_SHOW_MENU);
				break;

			case HOST_STATE_COPY_TEST_RESULTS:
			{
				memset(input_buf, '0', INPUT_BUF_SIZE);

				if (g_open_gui) {
					GUIPublishTextInputPopup("Copy destination", "Enter directory path to copy to :", "Continue", "Go Back", 0);
					ReadFromGUISocket(&g_gui_resp);
					gui_test_info_msg_t *app_cmd = &(g_gui_resp.u.app);
					if (app_cmd->info_id == RESPONSE_OF_TEXT_INPUT_POPUP) {
						if (app_cmd->info_int) {
							strcpy(input_buf, app_cmd->info_msg);
						} else {
							ChangeState(HOST_STATE_SHOW_MENU);
							break;
						}
					}
				} else {
					CLIPrint(INPUT, "\nEnter directory path to copy to : ");
					if (scanf("%s", input_buf));
				}
				CopyDB(input_buf);
				ChangeState(HOST_STATE_SHOW_MENU);
				
				break;
			}

			case HOST_STATE_DELETE_TEST_RESULTS:
				DeleteDB();
				ChangeState(HOST_STATE_SHOW_MENU);
				break;

			case HOST_STATE_EXIT:
				goto End_of_App;

			default:
				break;
		}
	}

End_of_App:
	CLIPrint(INFO, "Exiting Testjig App.!\n\n");
	DeInitRS485();
	DeInitProcMsgQueue();
	DeInitMsgQueue();
	#if TO_REMOVE_FLASHING_N_OTHER
		DeInitFlashing();
	#endif
	DeInitDB();

	return TRUE;
}
