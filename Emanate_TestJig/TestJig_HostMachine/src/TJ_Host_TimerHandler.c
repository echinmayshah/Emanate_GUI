#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <sys/sysinfo.h>

#include "TJ_Host_App.h"
#include "TJ_Host_CLIHandler.h"
#include "TJ_Host_TimerHandler.h"
#include "TJ_Host_GUIHandler.h"

extern char g_dut_uart_comm_idle;
extern char g_ib_uart_comm_idle;
//c extern char g_check_dut_uart_comm;
extern char g_check_ib_uart_comm;
extern char g_end_test_uart_idle;
extern long g_dut_test_timer;
extern long g_ib_test_timer;
extern char g_open_gui;

static long GetUptime(void)
{
    struct sysinfo info;
    int error = sysinfo(&info);
    if(error != 0) {
        printf("Timer error code : %d\n", error);
    }
    return info.uptime;
}

static unsigned long ReadTimeStamp(void)
{
	return GetUptime();
}

void SetTestTimer(long *timer_id, int time_in_sec)
{
	long current_time = 0;
	current_time = ReadTimeStamp();
	*timer_id = current_time + time_in_sec;

	return;
}

void ResetTestTimer(long *timer_id, int time_in_sec)
{
	if(IsTestTimerTimeout(timer_id) != TIMER_RUNNING) {
		*timer_id +=  time_in_sec;
	}
	return;
}

int IsTestTimerTimeout(long *timer_id)
{
	long current_time = 0, diffr = 0;
	current_time = ReadTimeStamp();

	if ( current_time >= *timer_id ) 
	{
		diffr = current_time - (*timer_id);
		if (PERMISSIBLE_DIFF > diffr)
		{
			return TIMER_TIMEOUT;
		} else {
			return TIMER_ERROR;
		}
	} else {
		return TIMER_RUNNING;
	}
}

#if DUT_EN
	void *DUTCommIdleCheck(void *arg)
	{
		while(1) 
		{
			if (g_check_dut_uart_comm) 
			{
				if (IsTestTimerTimeout(&g_dut_test_timer) != TIMER_RUNNING) 
				{
					if (g_dut_uart_comm_idle) 
					{
						if (g_open_gui) 
						{
							GUIPublishUserStatus("Communication with DUT failed because of timer timeout!");
						}
						CLIPrint(ERROR, "Communication with DUT failed because of timer timeout!\n");

						g_end_test_uart_idle = TRUE;
						g_check_dut_uart_comm = FALSE;
					} 
					else 
					{
						//printf("DUT UART working correctly!\n");
						SetTestTimer(&g_dut_test_timer, DUT_IDLE_TIMEOUT);
						g_dut_uart_comm_idle = TRUE;
					}
				}
			}
			sleep(1);	
		}

		return (void *)NULL;
	}
#endif

void *IBCommIdleCheck(void *arg)
{
	while (1) 
	{
		if (g_check_ib_uart_comm) 
		{
			if (IsTestTimerTimeout(&g_ib_test_timer) != TIMER_RUNNING) 
			{
				if (g_ib_uart_comm_idle) 
				{
					if (g_open_gui) 
					{
						GUIPublishUserAction("Please close the current application and launch again", TRUE);
						//c GUIPublishUserStatus("Communication with IB failed because of timer timeout!\nIB-Nucleo USB restart detected!\nPlease close the current application and launch again!!!");
						GUIPublishUserStatus("Communication with IB failed because of timer timeout!");
					}
					CLIPrint(ERROR, "Communication with IB failed because of timer timeout!\n");
					CLIPrint(ERROR_BOLD, "IB-Nucleo USB restart detected!\nPlease close the current application and launch again!!!\n");

					g_end_test_uart_idle = TRUE;
					g_check_ib_uart_comm = FALSE;
				} 
				else 
				{
					//printf("IB UART working correctly!\n");
					SetTestTimer(&g_ib_test_timer, IB_IDLE_TIMEOUT);
					g_ib_uart_comm_idle = TRUE;
				}
			}
		}
		sleep(1);
	}

        return (void *)NULL;
}
