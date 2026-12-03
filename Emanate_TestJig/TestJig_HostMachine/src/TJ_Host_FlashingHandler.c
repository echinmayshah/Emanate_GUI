#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <mqueue.h>
#include <errno.h>
#include <pthread.h>

#include "TJ_Host_App.h"
#include "TJ_Host_DBHandler.h"
#include "TJ_Host_UARTHandler.h"
#include "TJ_Host_FlashingHandler.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_GUIHandler.h"

#define REQ_BUFF_SIZE		512
#define RESP_BUFF_SIZE		1024 * 10

char g_mpu_flashing_in_prog = FALSE;

char g_request_buff[REQ_BUFF_SIZE] = {0};
char g_response_buff[RESP_BUFF_SIZE] = {0};
char g_uart_buff[MAX_UART_BUF_SIZE] = {0};
int ret = MSG_UART_FAIL;
extern pthread_t g_progress_bar_thread;	//c

extern db_buff_t g_test_results_to_db;
extern char g_dut_uart_dev_file_name[DEV_FILENAME_SIZE];
extern char g_lever_state;
extern char g_exit_progress_bar_thread;
extern char g_open_gui;
extern char g_exit_gui_progress_bar_thread;
extern pthread_t g_gui_progress_bar_thread;

#if TO_REMOVE_FLASHING_N_OTHER
int InitFlashing(void)
{
	jlink_install_e jlink_tool_installed = JLINK_INSTALL_DEFAULT;
	nrfjprog_install_e nrfjprog_tool_installed = NRFJPROG_INSTALL_DEFAULT;

	memset(&g_request_buff, '\0', sizeof(g_request_buff));
	memset(&g_response_buff, '\0', sizeof(g_response_buff));
	sprintf(g_request_buff, "%s%s", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME);
	if (access(g_request_buff, F_OK) == 0) {
		sprintf(g_request_buff, "sudo perl %s%s %s", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME, INIT_FLASH_SCRIPT_ARG);
		CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);

		do {
			if (strstr(g_response_buff, INIT_FLASH_SCRIPT_SUCC_MSG_1) && jlink_tool_installed != JLINK_INSTALL_SUCC) {
				jlink_tool_installed = JLINK_INSTALL_SUCC;
			} else if (strstr(g_response_buff, INIT_FLASH_SCRIPT_SUCC_MSG_2) && nrfjprog_tool_installed != NRFJPROG_INSTALL_SUCC) {
				nrfjprog_tool_installed = NRFJPROG_INSTALL_SUCC;
			} else if (strstr(g_response_buff, INIT_FLASH_SCRIPT_FAIL_MSG_1) && jlink_tool_installed != JLINK_INSTALL_FAIL) {
				CLIPrint(ERROR, "FLASH INIT: Failed to install jlink tool!\n");
				CLIPrint(INFO, "please Download JLink_Linux_V720a_x86_64.deb\n");
				CLIPrint(INFO, "and run sudo dpkg -i JLink_Linux_V720a_x86_64.deb\n\n");
				jlink_tool_installed = JLINK_INSTALL_FAIL;
			} else if (strstr(g_response_buff, INIT_FLASH_SCRIPT_FAIL_MSG_2) && nrfjprog_tool_installed != NRFJPROG_INSTALL_FAIL) {
				CLIPrint(ERROR, "FLASH INIT: Failed to install nRF JProg tool!\n");
				CLIPrint(INFO, "please Download nRF-Command-Line-Tools_10_12_1_Linux-amd64.deb\n");
				CLIPrint(INFO, "and run sudo dpkg -i nRF-Command-Line-Tools_10_12_1_Linux-amd64.deb\n\n");
				nrfjprog_tool_installed = NRFJPROG_INSTALL_FAIL;
			}
		} while (jlink_tool_installed == JLINK_INSTALL_DEFAULT || nrfjprog_tool_installed == NRFJPROG_INSTALL_DEFAULT);

		if (jlink_tool_installed == JLINK_INSTALL_SUCC && nrfjprog_tool_installed == NRFJPROG_INSTALL_SUCC) {
			return TRUE;
		} else {
			return FALSE;
		}
	} else {
		CLIPrint(ERROR, "FLASH INIT: Failed to install jlink and nrfjprog tools!\n");
		CLIPrint(INFO, "Check if flashing script is available!\n");
		return FALSE;
	}
}

int DeInitFlashing(void)
{
	return TRUE;
}
#endif

int FlashMPU(void)
{
	ret = MSG_UART_FAIL;
	memset(&g_uart_buff, '\0', sizeof(g_uart_buff));
	memset(&g_request_buff, '\0', sizeof(g_request_buff));
	memset(&g_response_buff, '\0', sizeof(g_response_buff));

	if (g_open_gui) {
		GUIPublishUserStatus(" ");
		GUIPublishUserAction(" ", FALSE);
	}

	sprintf(g_request_buff, "%s%s", FLASH_SCRIPTS_LOCATION, MPU_FLASH_SCRIPT_NAME);
	if (access(g_request_buff, F_OK) == 0) {
		if (g_open_gui) {
			GUIPublishUserAction("Please, Do not pull Plunger/Lever UP during MPU Flashing", TRUE);
			GUIPublishUserStatus("FLASH MPU: Flashing the MPU may takes little longer time");
		}
		CLIPrint(INFO, "FLASH MPU: Flashing the MPU may takes little longer time\n");
		CLIPrint(WARNING,"Please, Do not pull Plunger/Lever UP during MPU Flashing\n");
/*
		SendIBMsgOnUART(FLASH_MPU_STR_TO_IB, TRUE);
		while ((ret = ReceiveMsgFromQueue(g_uart_buff)) == MSG_UART_FAIL) {
			if (g_lever_state == LEVER_STATE_UP) {
				return FALSE;
			}
			sleep(1);
		}
*/
//		if (strstr(g_uart_buff, OPERATION_SUCCESSFUL) && ret == IB_FLASH_MPU) {
//			CLIPrint(INFO, "FLASH MPU: Flashing MPU, please wait ... here\n");
			sprintf(g_request_buff, "sudo sh %s%s %s", FLASH_SCRIPTS_LOCATION, MPU_FLASH_SCRIPT_NAME, g_dut_uart_dev_file_name);

			if (g_open_gui) {
				GUIInitProgressBar("Please wait, Flashing MPU Testing Firmware!", MPU_FLASHING_TIME);
				pthread_create(&g_gui_progress_bar_thread, NULL, GUIProgressBarThread, NULL);
			} else {
				SetProgressBarTotalTime(MPU_FLASHING_TIME);	// Without MPU EMMC Reset
				pthread_create(&g_progress_bar_thread, NULL, (void *)DisplayProgressBar, NULL);
			}

			CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);
			if (g_open_gui) {
				g_exit_gui_progress_bar_thread = TRUE;
			} else {
				g_exit_progress_bar_thread = TRUE;
			}
			sleep(2);

			do {
				if (strstr(g_response_buff, FLASH_SCRIPT_FAIL_MSG)) {
					char *pos = NULL;

					#if TO_REMOVE_FLASHING_N_OTHER
						if ((pos = strstr(g_response_buff, USB_HOST_TEST_STR)) != NULL) 
						{
							g_test_results_to_db.Test_Results[USB_HOST_TEST] = TEST_FAIL;
							GUIPublishTestStatus(USB_HOST_TEST, TEST_FAIL);
							strcat(g_test_results_to_db.Remarks, pos);
						}
						if ((pos = strstr(g_response_buff, DDR_TEST_STR)) != NULL) 
						{
							g_test_results_to_db.Test_Results[DDR_TEST] = TEST_FAIL;
							GUIPublishTestStatus(DDR_TEST, TEST_FAIL);
							strcat(g_test_results_to_db.Remarks, pos);
						}
						if ((pos = strstr(g_response_buff, EMMC_TEST_STR)) != NULL) 
						{
							g_test_results_to_db.Test_Results[EMMC_TEST] = TEST_FAIL;
							g_test_results_to_db.Test_Results[USB_HOST_TEST] = TEST_PASS;
							g_test_results_to_db.Test_Results[DDR_TEST] = TEST_PASS;
							GUIPublishTestStatus(EMMC_TEST, TEST_FAIL);
							GUIPublishTestStatus(USB_HOST_TEST, TEST_PASS);
							GUIPublishTestStatus(DDR_TEST, TEST_PASS);
							strcat(g_test_results_to_db.Remarks, pos);
						}
					#endif

					if ((pos = strstr(g_response_buff, VBATT_SNS_HW_REV_DIS_TEST_STR)) != NULL) 
					{
						g_test_results_to_db.Test_Results[VBATT_SNS_HW_REV_DIS_TEST] = TEST_FAIL;
						#if TO_REMOVE_FLASHING_N_OTHER
							g_test_results_to_db.Test_Results[USB_HOST_TEST] = TEST_PASS;
							g_test_results_to_db.Test_Results[DDR_TEST] = TEST_PASS;
						#endif
						GUIPublishTestStatus(VBATT_SNS_HW_REV_DIS_TEST, TEST_FAIL);
						#if TO_REMOVE_FLASHING_N_OTHER
							GUIPublishTestStatus(USB_HOST_TEST, TEST_PASS);
							GUIPublishTestStatus(DDR_TEST, TEST_PASS);
						#endif
						strcat(g_test_results_to_db.Remarks, pos);
					}

					if (g_open_gui) {
						GUIPublishUserStatus(" ");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(ERROR, "\nFLASH MPU: Failed to flash MPU!\n");
					if(system("ps -aux |grep -aie \"cat /dev/tty\" |awk '{print $2}' |xargs sudo kill -9 > /dev/null 2>&1"));
					return FALSE;
				} 
				else if (strstr(g_response_buff, FLASH_SCRIPT_SUCC_MSG)) 
				{
					if (g_open_gui) {
						GUIPublishUserStatus(" ");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(INFO, "FLASH MPU: Successfully flashed MPU!\n");
					#if TO_REMOVE_FLASHING_N_OTHER
						g_test_results_to_db.Test_Results[USB_HOST_TEST] = TEST_PASS;
						g_test_results_to_db.Test_Results[DDR_TEST] = TEST_PASS;
						g_test_results_to_db.Test_Results[EMMC_TEST] = TEST_PASS;
					#endif
					g_test_results_to_db.Test_Results[VBATT_SNS_HW_REV_DIS_TEST] = TEST_PASS;
					#if TO_REMOVE_FLASHING_N_OTHER
						GUIPublishTestStatus(USB_HOST_TEST, TEST_PASS);
						GUIPublishTestStatus(DDR_TEST, TEST_PASS);
						GUIPublishTestStatus(EMMC_TEST, TEST_PASS);
					#endif
					GUIPublishTestStatus(VBATT_SNS_HW_REV_DIS_TEST, TEST_PASS);
					if(system("ps -aux |grep -aie \"cat /dev/tty\" |awk '{print $2}' |xargs sudo kill -9 > /dev/null 2>&1"));
					return TRUE;
				}
			} while (1);
/*
		} else {
			CLIPrint(ERROR, "FLASH MPU: Failed to flash MPU!\n");
			return FALSE;
		}
*/
	} else {
		CLIPrint(ERROR, "FLASH MPU: Failed to flash MPU!\n");
		CLIPrint(INFO, "Check if MPU flashing script is available!\n");
		return FALSE;
	}
}

#if TO_REMOVE_FLASHING_N_OTHER

int FlashMCU(flash_type_e type_select)
{
	ret = MSG_UART_FAIL;
	memset(&g_uart_buff, '\0', sizeof(g_uart_buff));
	memset(&g_request_buff, '\0', sizeof(g_request_buff));
	memset(&g_response_buff, '\0', sizeof(g_response_buff));

	if (g_open_gui) {
		GUIPublishUserStatus(" ");
		GUIPublishUserAction(" ", FALSE);
	}

	sprintf(g_request_buff, "lsusb | grep \"%s\"", JLINK_IDENTIFY_STR);
	CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);
	if (!strstr(g_response_buff, JLINK_IDENTIFY_STR)) {
		if (g_open_gui) {
			GUIPublishUserStatus("FLASH MCU: Failed to flash MCU!");
			GUIPublishUserAction("FLASH MCU: Check JLink Connections!", TRUE);
		}
		CLIPrint(ERROR, "FLASH MCU: Failed to flash MCU!\n");
		CLIPrint(INFO, "FLASH MCU: Check JLink Connections!\n");

		return FALSE;
	}

	sprintf(g_request_buff, "%s%s", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME);
	if (access(g_request_buff, F_OK) == 0) {
		if (g_open_gui) {
			GUIPublishUserAction("FLASH MCU: Flashing MCU, please wait ...", TRUE);
		}
		CLIPrint(INFO, "FLASH MCU: Flashing MCU, please wait ...\n");
		SendIBMsgOnUART(FLASH_MCU_STR_TO_IB, TRUE);
		while ((ret = ReceiveMsgFromQueue(g_uart_buff)) == MSG_UART_FAIL) {	
			if (g_lever_state == LEVER_STATE_UP) {
				return FALSE;
			}
			sleep(1);
		}
		if (strstr(g_uart_buff, OPERATION_SUCCESSFUL) && ret == IB_FLASH_MCU) {
			sprintf(g_request_buff, "sudo perl %s%s %s %d", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME, MCU_FLASH_SCRIPT_ARG, type_select);
			CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);

			do {
				if (strstr(g_response_buff, FLASH_SCRIPT_FAIL_MSG)) {
					if (g_open_gui) {
						GUIPublishUserStatus("FLASH MCU: Failed to flash MCU!");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(ERROR, "FLASH MCU: Failed to flash MCU!\n");
					return FALSE;
				} else if (strstr(g_response_buff, FLASH_SCRIPT_SUCC_MSG)) {
					GUIPublishUserAction(" ", FALSE);
					CLIPrint(INFO, "FLASH MCU: Successfully flashed MCU!\n");
					return TRUE;
				}
			} while (1);
		} else {
			if (g_open_gui) {
				GUIPublishUserStatus("FLASH MCU: Failed to flash MCU!");
				GUIPublishUserAction(" ", FALSE);
			}
			CLIPrint(ERROR, "FLASH MCU: Failed to flash MCU!\n");
			return FALSE;
		}
	} else {
		if (g_open_gui) {
			GUIPublishUserStatus("FLASH MCU: Failed to flash MCU!");
			GUIPublishUserAction("Check if MCU flashing script is available!", TRUE);
		}
		CLIPrint(ERROR, "FLASH MCU: Failed to flash MCU!\n");
		CLIPrint(INFO, "Check if MCU flashing script is available!\n");

		return FALSE;
	}
}

int FlashBLE(flash_type_e type_select)
{
	ret = MSG_UART_FAIL;
	memset(&g_uart_buff, '\0', sizeof(g_uart_buff));
	memset(&g_request_buff, '\0', sizeof(g_request_buff));
	memset(&g_response_buff, '\0', sizeof(g_response_buff));

	if (g_open_gui) {
		GUIPublishUserStatus(" ");
		GUIPublishUserAction(" ", FALSE);
	}

	sprintf(g_request_buff, "lsusb | grep \"%s\"", JLINK_IDENTIFY_STR);
	CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);
	if (!strstr(g_response_buff, JLINK_IDENTIFY_STR)) {
		if (g_open_gui) {
			GUIPublishUserStatus("FLASH BLE: Failed to flash BLE!");
			GUIPublishUserAction("FLASH BLE: Check JLink Connections!", TRUE);
		}
		CLIPrint(ERROR, "FLASH BLE: Failed to flash BLE!\n");
		CLIPrint(INFO, "FLASH BLE: Check JLink Connections!\n");

		return FALSE;
	}

	sprintf(g_request_buff, "%s%s", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME);
	if (access(g_request_buff, F_OK) == 0) {
		if (g_open_gui) {
			GUIPublishUserAction("FLASH BLE: Flashing BLE, please wait ...", TRUE);
		}
		CLIPrint(INFO, "FLASH BLE: Flashing BLE, please wait ...\n");
		SendIBMsgOnUART(FLASH_BLE_STR_TO_IB, TRUE);
		while ((ret = ReceiveMsgFromQueue(g_uart_buff)) == MSG_UART_FAIL) {
			if (g_lever_state == LEVER_STATE_UP) {
				return FALSE;
			}
			sleep(1);
		}
		if (strstr(g_uart_buff, OPERATION_SUCCESSFUL) && ret == IB_FLASH_BLE) {
			sprintf(g_request_buff, "sudo perl %s%s %s %d", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME, BLE_FLASH_SCRIPT_ARG, type_select);
			CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);
			do {
				if (strstr(g_response_buff, FLASH_SCRIPT_FAIL_MSG)) {
					if (g_open_gui) {
						GUIPublishUserStatus("FLASH BLE: Failed to flash BLE!");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(ERROR, "FLASH BLE: Failed to flash BLE!!\n");
					return FALSE;
				} else if (strstr(g_response_buff, FLASH_SCRIPT_SUCC_MSG)) {
					GUIPublishUserAction(" ", FALSE);
					CLIPrint(INFO, "FLASH BLE: Successfully flashed BLE!\n");
					return TRUE;
				}
			} while (1);
		} else {
			if (g_open_gui) {
				GUIPublishUserStatus("FLASH BLE: Failed to flash BLE!");
				GUIPublishUserAction(" ", FALSE);
			}
			CLIPrint(ERROR, "FLASH BLE: Failed to flash BLE!!!\n");
			return FALSE;
		}
	} else {
		if (g_open_gui) {
			GUIPublishUserStatus("FLASH BLE: Failed to flash BLE!!!");
			GUIPublishUserAction("Check if BLE flashing script is available!", TRUE);
		}
		CLIPrint(ERROR, "FLASH BLE: Failed to flash BLE!!!\n");
		CLIPrint(INFO, "Check if BLE flashing script is available!\n");

		return FALSE;
	}
}

int FlashSub1GHz(flash_type_e type_select)
{
	ret = MSG_UART_FAIL;
	memset(&g_uart_buff, '\0', sizeof(g_uart_buff));
	memset(&g_request_buff, '\0', sizeof(g_request_buff));
	memset(&g_response_buff, '\0', sizeof(g_response_buff));

	if (g_open_gui) {
		GUIPublishUserStatus(" ");
		GUIPublishUserAction(" ", FALSE);
	}

	sprintf(g_request_buff, "lsusb | grep \"%s\"", JLINK_IDENTIFY_STR);
	CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);
	if (!strstr(g_response_buff, JLINK_IDENTIFY_STR)) {
		if (g_open_gui) {
			GUIPublishUserStatus("FLASH SUB-1 GHZ: Failed to flash!");
			GUIPublishUserAction("FLASH SUB-1 GHZ: Check JLink Connections!", TRUE);
		}
		CLIPrint(ERROR, "FLASH SUB-1 GHZ: Failed to flash!\n");
		CLIPrint(INFO, "FLASH SUB-1 GHZ: Check JLink Connections!\n");

		return FALSE;
	}

	sprintf(g_request_buff, "%s%s", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME);
	if (access(g_request_buff, F_OK) == 0) {
		if (g_open_gui) {
			GUIPublishUserAction("FLASH SUB-1 GHZ: Flashing SUB-1 GHZ, please wait ...", TRUE);
		}
		CLIPrint(INFO, "FLASH SUB-1 GHZ: Flashing SUB-1 GHZ, please wait ...\n");
		SendIBMsgOnUART(FLASH_SUB_1_GHZ_STR_TO_IB, TRUE);
		while ((ret = ReceiveMsgFromQueue(g_uart_buff)) == MSG_UART_FAIL) {
			if (g_lever_state == LEVER_STATE_UP) {
				return FALSE;
			}	
			sleep(1);
		}
		if (strstr(g_uart_buff, OPERATION_SUCCESSFUL) && ret == IB_FLASH_SUB_1_GHZ) {
			sprintf(g_request_buff, "perl %s%s %s %d", FLASH_SCRIPTS_LOCATION, MCU_BLE_SUB1GHZ_FLASH_SCRIPT_NAME, SUB1GHZ_FLASH_SCRIPT_ARG, type_select);
			sleep(3);
			CLIRequest(g_request_buff, g_response_buff, RESP_BUFF_SIZE);
			do {
				if (strstr(g_response_buff, FLASH_SCRIPT_FAIL_MSG)) {
					if (g_open_gui) {
						GUIPublishUserStatus("FLASH SUB-1 GHZ: Failed to flash SUB-1 GHZ!");
						GUIPublishUserAction(" ", FALSE);
					}
					CLIPrint(ERROR, "FLASH SUB-1 GHZ: Failed to flash SUB-1 GHZ!!\n");
					return FALSE;
				} else if (strstr(g_response_buff, FLASH_SCRIPT_SUCC_MSG)) {
					GUIPublishUserAction(" ", FALSE);
					CLIPrint(INFO, "FLASH SUB-1 GHZ: Successfully flashed SUB-1 GHZ!\n");
					return TRUE;
				}
			} while (1);
		} else {
			if (g_open_gui) {
				GUIPublishUserStatus("FLASH SUB-1 GHZ: Failed to flash SUB-1 GHZ!");
				GUIPublishUserAction(" ", FALSE);
			}
			CLIPrint(ERROR, "FLASH SUB-1 GHZ: Failed to flash SUB-1 GHZ!!!\n");
			return FALSE;
		}
	} else {
		if (g_open_gui) {
			GUIPublishUserStatus("FLASH SUB-1 GHZ: Failed to flash SUB-1 GHZ!!!");
			GUIPublishUserAction("Check if SUB-1 GHZ flashing script is available!", TRUE);
		}
		CLIPrint(ERROR, "FLASH SUB-1 GHZ: Failed to flash SUB-1 GHZ!!!\n");
		CLIPrint(INFO, "Check if SUB-1 GHZ flashing script is available!\n");

		return FALSE;
	}
}

int FlashDev(flash_dev_e dev_select, flash_type_e type_select)
{
	int ret_val = FALSE;
	int retry = FLASHING_RETRY;

	switch (dev_select) {
		case FLASH_MPU:
				g_mpu_flashing_in_prog = TRUE;
				sleep(10);
				ret_val = FlashMPU();
				g_mpu_flashing_in_prog = FALSE;
				break;

		case FLASH_MCU:
				ret_val = FlashMCU(type_select);
				if (!ret_val) {
					sleep(10);
					ret_val = FlashMCU(type_select);
				}
				break;

		case FLASH_BLE:
				ret_val = FlashBLE(type_select);
                                if (!ret_val) {
                                        sleep(10);
                                        ret_val = FlashBLE(type_select);
                                }

				break;

		case FLASH_SUB1GHZ:
				while (retry--) {
					ret_val = FlashSub1GHz(type_select);
					if (ret_val) {
						break;
					}
					sleep(3);
				}
				break;

		default:
				CLIPrint(ERROR, "Invalid device selected for flashing!\n");
				break;
	}

	return ret_val;
}

#endif