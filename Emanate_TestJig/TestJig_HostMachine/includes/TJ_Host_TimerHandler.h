#ifndef TJ_HOST_TIMERHANDLER_H
#define TJ_HOST_TIMERHANDLER_H

#define TIMER_TIMEOUT	0
#define TIMER_RUNNING	1
#define TIMER_ERROR	2

#if DUT_EN
    #define DUT_IDLE_TIMEOUT	60
#endif
#define IB_IDLE_TIMEOUT		    10//c 60

#define PERMISSIBLE_DIFF	(60 * 60 * 10)   // 10 hours difference is permissible.

void SetTestTimer(long * timerId, int timeInSec);
int IsTestTimerTimeout(long * timerId);
#if DUT_EN
    void *DUTCommIdleCheck(void *arg);
#endif
void *IBCommIdleCheck(void *arg);

#endif //TJ_HOST_TIMERHANDLER_H
