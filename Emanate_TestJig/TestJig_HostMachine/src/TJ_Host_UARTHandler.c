#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <mqueue.h>
#include <errno.h>
#include <stdint.h>

#include "TJ_Host_App.h"

#include "TJ_Host_App.h"
#include "TJ_Host_DBHandler.h"
#include "TJ_Host_UARTHandler.h"
#include "TJ_Host_FlashingHandler.h"
#include "TJ_Host_DebugLogHandler.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_GUIHandler.h"

char g_dut_uart_comm_idle = TRUE;
char g_ib_uart_comm_idle = TRUE;
int g_fd_dut_uart;
int g_fd_dut_uart_init_comp = FALSE;
int g_receive_dut_uart_msg = TRUE;
int g_fd_ib_uart;
int g_fd_ib_uart_init_comp = FALSE;
int g_receive_ib_uart_msg = TRUE;
int g_mq_created = FALSE;

#if 1
char c_str[MAX_TEST_ID][64] = 
{
	"c_IMP_VOLT_TEST",
    "c_ALL_FUNC_TEST",
    "c_GREEN_LED_TEST",					//2nd
    "c_RED_LED_TEST",
	"c_ECHO_BG22_TEST",
	"c_BT_START_MG26_TEST",	
	"c_BT_STOP_MG26_TEST_TEST",			//6th
	"c_PIR_MOTION_LOG_START_TEST",
	"c_PIR_MOTION_LOG_STOP_TEST",
	"c_PIR_START_TEST",
	"c_PIR_STOP_TEST",
	"c_VBATT_SNS_HW_REV_EN_TEST",		//11th
	"c_VBATT_SNS_HW_REV_DIS_TEST",
	"c_ETHERNET_TEST",
	"c_FLASH_TEST",
	"c_BT_START_BG22_TEST",
	"c_BG22_RESET_TEST",				//16th
	"c_BG22_FW_DOWNLOAD_SIGNAL_TEST",
	"c_BG22_SLEEP_TEST",
	"c_BG22_SLEEP_WAKEUP_TEST",
	"c_BG22_RF_EN_TEST",
	"c_BG22_RF_DIS_TEST"				//21st
};
#endif

typedef struct 
{
	char source;
	char uart_buff[MAX_UART_BUF_SIZE];
} uart_struct_t;

mqd_t g_uart_queue = (mqd_t) -1;

extern char g_test_progress;
extern char g_lever_state;
extern char g_dut_state;
extern char g_mpu_flashing_in_prog;
extern char g_power_section_test_started;
extern char g_open_gui;
extern db_buff_t g_test_results_to_db;
extern gui_test_cmd_t g_gui_resp;
extern char g_dut_uart_dev_file_name[DEV_FILENAME_SIZE];
extern char g_ib_uart_dev_file_name[DEV_FILENAME_SIZE];
extern char calc_md5sum_production_binary[INPUT_BUF_SIZE * 2];

int InitMsgQueue(void)
{
	struct mq_attr queue_attr;

	/* set the Queue Attributes */
	queue_attr.mq_flags = 0;
	queue_attr.mq_maxmsg = 10;	//UART_MSG_QUEUE_SIZE;
	queue_attr.mq_msgsize = sizeof(uart_struct_t);
	queue_attr.mq_curmsgs = 0;

	/* Cleanup the msg queue if exist */
	mq_unlink(UART_MSQ_QUEUE_NAME);

	/* create the message queue */
	g_uart_queue = mq_open(UART_MSQ_QUEUE_NAME, O_CREAT | O_RDWR | O_NONBLOCK, 0644, &queue_attr);
	if (g_uart_queue < 0) 
	{
		printf("Error in mq_open. Cannot create UART message queue\n");
		return FALSE;
	}

	g_mq_created = TRUE;

	return TRUE;
}

int DeInitMsgQueue(void)
{
	g_mq_created = FALSE;

	if (g_uart_queue >= 0) 
	{
		if (mq_close(g_uart_queue) == -1) 
		{
			return FALSE;
		}

		if (mq_unlink(UART_MSQ_QUEUE_NAME) == -1) 
		{
			return FALSE;
		}
	}
	g_uart_queue = (mqd_t) -1;

	return TRUE;
}

int InitUART(char* uart_dev, int* serial_port)
{
	struct termios tty;

	//fcntl(fd, F_SETFL, 0);
	*serial_port = open(uart_dev, O_RDWR);
	if(tcgetattr(*serial_port, &tty) != 0) 
	{
		printf("Error %i from tcgetattr: %s\n", errno, strerror(errno));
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

	tty.c_cc[VTIME] = 0;    // Wait for up to 1s (10 deciseconds), returning as soon as any data is received.
	tty.c_cc[VMIN] = 1;

	cfsetispeed(&tty, B115200);
	cfsetospeed(&tty, B115200);

	if (tcsetattr(*serial_port, TCSANOW, &tty) != 0) {
		printf("Error %d from tcsetattr: %s\n", errno, strerror(errno));
		return FALSE;
	}

	return TRUE;
}

int DeInitUART(int* serial_port)
{
	close(*serial_port);
	return TRUE;
}

int CheckFDValidity(int fd)
{
	return fcntl(fd, F_GETFL) != -1 || errno != EBADF;
}

static char *last_strstr(const char *haystack, const char *needle)
{
    if (needle == NULL) 
	{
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

static void Deparse(char *buf, int datalen, char source)
{
	if (NULL != buf && g_mq_created) 
	{
		if (datalen > 0) 
		{
			if (source ==  MSG_SOURCE_DUT) 
			{
				if (strstr(buf, "I AM ALIVE!")) 
				{
					g_dut_uart_comm_idle = FALSE;
				}
			}

			char *msg_start = last_strstr(buf, UART_MSG_START);
			if (msg_start == NULL) 
			{
				#if MY_DEBUG
					CLIPrint(0, "\t\t myDebug_Don't return pl \n");	//c
				#endif

				return;
			}

			uart_struct_t uart_obj;

Retry_MQ_Send:
			if (source ==  MSG_SOURCE_IB) 
			{
				#if MY_DEBUG
					CLIPrint(0, "\t\t myDebug_source = IB \n");	//c
				#endif

                g_ib_uart_comm_idle = FALSE;
            }
            memset(uart_obj.uart_buff, 0, MAX_UART_BUF_SIZE);
			uart_obj.source = source;
			strcpy(uart_obj.uart_buff, msg_start);
			while(!g_mq_created) sleep(1);

			#if MY_DEBUG
				CLIPrint(0, "\t\t myDebug_uart_buff_made = %s \n", uart_obj.uart_buff);	//c
			#endif

			if( mq_send(g_uart_queue, (const char *)&uart_obj, sizeof(uart_struct_t), 0) < 0) 
			{
				printf("mq_send error!\n");
				DeInitMsgQueue();
				InitMsgQueue();
				goto Retry_MQ_Send;
			}
		}
	}
}


#if DUT_EN
	//Thread to receive messages on UART
	void *ReceiveDUTMsgOnUART(void *arg)
	{
		int i = 0;
		char buf[MAX_UART_BUF_SIZE] = {0};
		int read_bytes;

		while (g_receive_dut_uart_msg) 
		{
			while(g_mpu_flashing_in_prog)
			{
				sleep(1);
			}

			if (!InitUART(g_dut_uart_dev_file_name, &g_fd_dut_uart))
			{
				#if MY_DEBUG
					CLIPrint(0, "\t\t InitUART_DUT Failed \n");	//c
				#endif
				return FALSE;
			}
			#if MY_DEBUG
				CLIPrint(0, "\t\t InitUART_DUT Success \n");	//c
			#endif

			g_fd_dut_uart_init_comp = TRUE;

			while (g_receive_dut_uart_msg && !g_mpu_flashing_in_prog)
			{
				i = 0;
				memset(buf, '\0', MAX_UART_BUF_SIZE);
				while (!g_mpu_flashing_in_prog) 
				{
					if (i == MAX_UART_BUF_SIZE) 
					{
						i = 0;
						break;
					}

					read_bytes = read(g_fd_dut_uart, &buf[i], MAX_UART_BUF_SIZE - i);
					if (read_bytes < 0) 
					{
						if (g_open_gui) 
						{
							GUIPublishUserStatus("DUT UART read error! Reinitializing...\n");
						}
						CLIPrint(ERROR_BOLD, "DUT UART read error! Reinitializing...\n");
						goto Retry_Connection_DUT;
					}

					i += read_bytes;
					if (buf[i-1] == '\n' && buf[i-2] == '\r') 
					{
						#if MY_DEBUG
							CLIPrint(0, "\t\t myDebug_UART_DUT_Rxed Success \n");	//c
						#endif
						break;
					}
					#if MY_DEBUG
						CLIPrint(0, "\t\t myDebug_UART_DUT_Ch_Rxed \n");	//c
					#endif
				}
				//printf("DUT UART : %s\n", buf);
				AppendToDebugLogFile(LOG_SOURCE_DUT, buf);
				Deparse(buf, i, MSG_SOURCE_DUT);
			}

	Retry_Connection_DUT:
			g_fd_dut_uart_init_comp = FALSE;
			#if MY_DEBUG
				CLIPrint(0, "\t\t myDebug_UART_DUT_DeInit \n");	//c
			#endif
			DeInitUART(&g_fd_dut_uart);
		}

		return (void *)NULL;
	}

	int SendDUTMsgOnUART(char* uart_msg, int add_prefix)
{
	if (uart_msg != NULL) {
		char buf[MAX_UART_BUF_SIZE] = {0};
		int num_bytes;

		if (add_prefix) {
			sprintf(buf, "%s%s:%s\r\n", UART_MSG_START, UART_DEST_DUT, uart_msg);
		} else {
			sprintf(buf, "%s\r\n", uart_msg);
		}

	//c - oc	while(!g_fd_dut_uart_init_comp);
		while(!g_fd_dut_uart_init_comp)
		{
			static uint32_t i = 0u;
			
			if(++i >= 1e5)
			{
				i = 0u;

				#if MY_DEBUG
					CLIPrint(0, "\t\t --------------myDebug_SendDUTMsgOnUART_TimeOut Hitted!!! \n\r");	//c	
				#endif

				return FALSE;
			}
		}

Retry_DUT_Send:
		if (CheckFDValidity(g_fd_dut_uart)) {
			num_bytes = write(g_fd_dut_uart, buf, strlen(buf));
			if (num_bytes < 0) {
				printf("Error writting to DUT UART: %s\n", strerror(errno));
				return FALSE;
			}
		} else {
			goto Retry_DUT_Send;
		}

		return TRUE;
	}

	return FALSE;
}
#endif




//Thread to receive messages on UART
void *ReceiveIBMsgOnUART(void *arg)
{
	int i = 0;
	char buf[MAX_UART_BUF_SIZE] = {0};
	int read_bytes;

	while (g_receive_ib_uart_msg) 
	{
		if (!InitUART(g_ib_uart_dev_file_name, &g_fd_ib_uart))
		{
			#if MY_DEBUG
				CLIPrint(0, "\t\t myDebug_InitUART_IB Failed \n");	//c
			#endif

			return FALSE;
		}

		#if MY_DEBUG
			CLIPrint(0, "\t\t myDebug_InitUART_IB Success \n");	//c
		#endif

		g_fd_ib_uart_init_comp = TRUE;

		while (g_receive_ib_uart_msg) 
		{
			i = 0;
			memset(buf, '\0', MAX_UART_BUF_SIZE);
			while (1) 
			{
				if (i == MAX_UART_BUF_SIZE) 
				{
					i = 0;
					break;
				}

				read_bytes = read(g_fd_ib_uart, &buf[i], MAX_UART_BUF_SIZE - i);
				if (read_bytes < 0) 
				{
					if (g_open_gui) 
					{
						GUIPublishUserStatus("IB UART read error! Reinitializing...\n");
					}
					CLIPrint(ERROR_BOLD, "IB UART read error! Reinitializing...\n");
					goto Retry_Connection_IB;
				}
				i += read_bytes;
				if (buf[i-1] == '\n' || buf[i-2] == '\n') 
				{
					#if MY_DEBUG
						CLIPrint(0, "\t\t myDebug_UART_IB_Rxed Success \n");	//c
					#endif

					break;
				}
				#if MY_DEBUG
					CLIPrint(0, "\t\t myDebug_UART_IB_Ch_Rxed \n");	//c
				#endif
			}
			//printf("IB UART : %s\n", buf);
			AppendToDebugLogFile(LOG_SOURCE_IB, buf);
			Deparse(buf, i, MSG_SOURCE_IB);
		}

Retry_Connection_IB:
		g_fd_ib_uart_init_comp = FALSE;
		#if MY_DEBUG
			CLIPrint(0, "\t\t myDebug_DeInitUART_IB \n");	//c
		#endif
		DeInitUART(&g_fd_ib_uart);
	}

	return (void *)NULL;
}

int SendIBMsgOnUART(char* uart_msg, int add_prefix)
{
	if (uart_msg != NULL) 
	{
		char buf[MAX_UART_BUF_SIZE] = {0};
		int num_bytes;

		if (add_prefix) 
		{
			sprintf(buf, "%s%s:%s\r\n", UART_MSG_START, UART_DEST_DUT, uart_msg);
		} 
		else 
		{
			sprintf(buf, "%s\r\n", uart_msg);
		}

		while(!g_fd_ib_uart_init_comp)
		{
			#if 1
				//static uint32_t i = 0u;
				
				//if(++i >= 1e8)
				sleep(5);
				{
					#if 1//MY_DEBUG
						CLIPrint(0, "myDebug_SendIBMsgOnUART_Failed \n\r");
					#endif

				//	i = 0u;
					return FALSE;
				}
			#endif
		}

Retry_IB_Send:
		if (CheckFDValidity(g_fd_ib_uart)) 
		{
			num_bytes = write(g_fd_ib_uart, buf, strlen(buf));
			if (num_bytes < 0) 
			{
				CLIPrint(ERROR_BOLD, "Error writting to IB UART: %s\n", strerror(errno));
				return FALSE;
			}
		} 
		else 
		{
			goto Retry_IB_Send;
		}

		return TRUE;
	}

	return FALSE;
}

#if 1 //c - modified by chinmay
int ReceiveMsgFromQueue(char *buf)
{
	//c char *pos = NULL;
	int ret = MSG_UART_Xmitting;	//MSG_UART_FAIL;
	ssize_t bytes_read;
	uart_struct_t uart_obj;
	//c char temp_buffer[50] = {0};
	
	uart_obj.source = MSG_SOURCE_DEF;
	memset(uart_obj.uart_buff, 0, MAX_UART_BUF_SIZE);
	memset(buf, 0x0, MAX_UART_BUF_SIZE);
	
	//mq_receive(g_uart_queue, (char *)&uart_obj, sizeof(uart_struct_t), 0);
	bytes_read = mq_receive(g_uart_queue, (char *)&uart_obj, sizeof(uart_struct_t), 0);
	if ( bytes_read <= 0 ) 
	{
		#if 0//MY_DEBUG
			CLIPrint(0, "\t\t myDebug_\"MSG_UART_FAIL \" \n");	//c - hitted
		#endif

		return ret;
	}	

	strcpy(buf, uart_obj.uart_buff);

	//if (strstr(buf, UART_DEST_HM)) 
	//if (strstr(buf, UART_DEST_DUT))  
	if ( strstr(buf, UART_DEST_IB) )
	{
		#if 1
			if (g_test_progress) //c inform about OPERATION_SUCCESSFUL or OPERATION_FAILED
			{
				if (strstr(buf, OPERATION_SUCCESSFUL) && (strstr(buf, "DUT") == NULL)
					&& (strstr(buf, "Lever") == NULL) && (strstr(buf, "RESET") == NULL)
					&& (strstr(buf, "Flash") == NULL) 
					&& (strstr(buf, "Production FW") == NULL)) 
				{
					char *pos = buf + 16;
					CLIPrint(INFO, pos);
				} 
				else if (strstr(buf, OPERATION_FAILED) && (strstr(buf, "DUT") == NULL)
					&& (strstr(buf, "Lever") == NULL) && (strstr(buf, "RESET") == NULL)
					&& (strstr(buf, "Flash") == NULL)
					&& (strstr(buf, "Production FW") == NULL)) 
				{
					char *pos = buf + 16;
					CLIPrint(ERROR, pos);
				}
			}

			if (strstr(buf, DUT_IN_STR)) 
			{
				g_dut_state = DUT_PLACEMENT_IN_SETUP;
			} 
			else if (strstr(buf, DUT_OUT_STR)) 
			{
				g_dut_state = DUT_PLACEMENT_OUT_OF_SETUP;
			} 
			else if (strstr(buf, LEVER_UP_STR)) 
			{
				g_lever_state = LEVER_STATE_UP;
			} 
			else if (strstr(buf, LEVER_DOWN_STR)) 
			{
				g_lever_state = LEVER_STATE_DOWN;
			}
		#endif

		if (g_test_progress) 
		{
			if (strstr(buf, r_START_FUN_TEST_STR_FROM_IB) != NULL)
			{
				ret = 9;
			} 
			else if (strstr(buf, r_IMPEDANCE_TEST_STR_FROM_IB) != NULL)		
			{
				ret = (10 + IMPEDANCE_TEST);
			} 
			else if (strstr(buf, r_VOLTAGE_TEST_STR_FROM_IB) != NULL)		
			{
				ret = (10 + VOLTAGE_TEST);
			} 
			//2nd to 10th - begin
			else if (strstr(buf, r_GREEN_LED_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + GREEN_LED_TEST);
			} 
			else if (strstr(buf, r_RED_LED_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + RED_LED_TEST);
			} 
			else if (strstr(buf, r_ECHO_BG22_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + ECHO_BG22_TEST);
			} 
			else if (strstr(buf, r_BT_START_MG26_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BT_START_MG26_TEST);
			} 
			else if (strstr(buf, r_BT_STOP_MG26_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BT_STOP_MG26_TEST);
			} 
			else if (strstr(buf, r_PIR_MOTION_LOG_START_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + PIR_MOTION_LOG_START_TEST);
			} 
			else if (strstr(buf, r_PIR_MOTION_LOG_STOP_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + PIR_MOTION_LOG_STOP_TEST);
			} 
			else if (strstr(buf, r_PIR_START_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + PIR_START_TEST);
			} 
			else if (strstr(buf, r_PIR_STOP_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + PIR_STOP_TEST);
			} 
			//2nd to 10th - end
			//11th to 15th - begin
			else if (strstr(buf, r_VBATT_SNS_HW_REV_EN_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + VBATT_SNS_HW_REV_EN_TEST);
			} 
			else if (strstr(buf, r_VBATT_SNS_HW_REV_DIS_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + VBATT_SNS_HW_REV_DIS_TEST);
			} 
			else if (strstr(buf, r_ETHERNET_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + ETHERNET_TEST);
			} 
			else if (strstr(buf, r_FLASH_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + FLASH_TEST);
			} 
			else if (strstr(buf, r_BT_START_BG22_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BT_START_BG22_TEST);
			} 
			//11th to 15th - end
			//16th to 20th - begin
			else if (strstr(buf, r_BG22_RESET_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BG22_RESET_TEST);
			} 
			else if (strstr(buf, r_BG22_FW_DOWNLOAD_SIGNAL_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BG22_FW_DOWNLOAD_SIGNAL_TEST);
			} 
			else if (strstr(buf, r_BG22_SLEEP_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BG22_SLEEP_TEST);
			} 
			else if (strstr(buf, r_BG22_SLEEP_WAKEUP_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BG22_SLEEP_WAKEUP_TEST);
			} 
			else if (strstr(buf, r_BG22_RF_EN_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BG22_RF_EN_TEST);
			} 
			//16th to 20th - end
			//21st to 25th - begin
			else if (strstr(buf, r_BG22_RF_DIS_TEST_STR_FROM_IB) != NULL)
			{
				ret = (10 + BG22_RF_DIS_TEST);
				//ret = 100;
			} 
			//...
			//21st to 25th - end
		}
	} 
	#if 0
		else if (strstr(buf, UART_DEST_IB) && uart_obj.source != MSG_SOURCE_IB) 
		{
			SendIBMsgOnUART(buf, FALSE);
		} 
		else if (strstr(buf, UART_DEST_DUT) && uart_obj.source != MSG_SOURCE_DUT) 
		{
			SendDUTMsgOnUART(buf, FALSE);
		}	
	#endif

	return ret;
}
#endif
