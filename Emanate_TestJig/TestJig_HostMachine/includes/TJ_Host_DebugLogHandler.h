#ifndef DEBUGLOGHANDLER_H
#define DEBUGLOGHANDLER_H

//c #define DEBUG_LOG_FILES_LOCATION	"/usr/local/etc/Drov_ABO_TestJig/Debug_Logs"
#define DEBUG_LOG_FILES_LOCATION	"/usr/local/etc/Emanate_TestJig/Debug_Logs"
#define GET_FAILURE_LOGS_FROM_DUT	"cat /media/userdata/syslogs/messages"
#define DEVELOPER_LOG_ENABLE_FILE_PATH  "/opt/Volansys/DrovTestJig/devlog.txt"

#define LOG_BUF_SIZE		2048

typedef enum {
	LOG_SOURCE_HOST_CLI,
	LOG_SOURCE_DUT,
	LOG_SOURCE_IB,
        LOG_SOURCE_SUMMARY
} log_source_e;

static char *failure_logs_search_patterns[MAX_TEST_ID] = {
        "cat /media/userdata/syslogs/messages |grep -aie \"GPS:\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -10",
        "ifconfig ppp0 && ping google.com -c 3 -W 2",
        "ifconfig mlan0",
        "cat /media/userdata/syslogs/messages |grep -aie \"BLE:\" |grep -av GPS | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -40",
        "cat /media/userdata/syslogs/messages |grep -aie \"Zigbee\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -20",
        "cat /media/userdata/syslogs/messages |grep -aie \"TPMS\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -20",
        "cat /media/userdata/syslogs/messages |grep -aie \"LORA\" |grep -av GPS | awk '{$4=$5=$6=$7=$8=\"\"; print $0}'",
        "cat /media/userdata/syslogs/messages |grep -aie \"RTC data\\|rtc_test_triggered\\|ResultForRtcTestUpdated\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}'",
        "cat /media/userdata/syslogs/messages |grep -aie \"Temp Data\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |head -5",
        "cat /media/userdata/syslogs/messages |grep -aie \"Temp Data\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -5",
	"lsblk | grep -i '/run/media/mmcblk2'",
        "cat /media/userdata/syslogs/messages |grep -aie \"acc_r\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -10",
        "cat /media/userdata/syslogs/messages |grep -aie \"ResultForPlcAbsUpdated\\|TRAILER ABS\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}' |tail -20",
        "date",
        "ifconfig eth0",
        "lsblk",
        "ifconfig can0; ifconfig can1",
        "date",
        "cat /media/userdata/syslogs/messages |grep -aie \"BrakePad_Worn_Out\\|CLEARANCE_LIGHT\\|input_abs_detect\\|input_twenty_four\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}'",
        "cat /media/userdata/syslogs/messages |grep -aie \":SENSOR \" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}'",
        "cat /media/userdata/syslogs/messages |grep -aie \"power state c\\|SOC:\" | awk '{$4=$5=$6=$7=$8=\"\"; print $0}'"
};

int OpenDebugLogFile(char *PCBA_Num);
int AppendToDebugLogFile(int log_source, char *log_buf);
int GetTestFailureLogsFromDUT(void);
int CloseDebugLogFile();

int is_mounted(char* ip);
int ftp_connect(char* ip);
int ftp_push_pcba_logs(char* testjig_ID, char* Pcb_ID, char *file_name, char* SRC_PATH);
int ftp_push_testjig_report(char* testjig_ID, char *filename, char* SRC_PATH);

#endif //DEBUGLOGHANDLER_H

