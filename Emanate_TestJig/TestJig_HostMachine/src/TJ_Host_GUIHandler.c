#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <pthread.h>

#include "TJ_Host_App.h"
#include "TJ_Host_GUIHandler.h"
#include "TJ_Host_DBHandler.h"
#include "TJ_Host_CLIHandler.h"

int g_gui_nw_socket = -1;
int g_gui_socket_fd = -1;
int g_gui_pid = -1;
long g_gui_progress_bar_time = 0;
char g_exit_gui_progress_bar_thread = FALSE;
char g_pause_gui_progress_bar_thread = FALSE;
char *g_gui_nw_addrs = "127.0.0.1";
//char *g_gui_nw_port = "10000";	//ANKZ
char *g_gui_nw_port = "3030";
char *g_gui_appname;
char g_gui_msg_popup_info[POPUP_MSG_SIZE] = {0};
char g_gui_progress_bar_msg[POPUP_MSG_SIZE] = {0};
pthread_t g_gui_progress_bar_thread;

extern int g_testjig_id;
extern char g_do_imp_and_volt_testing;
//c extern char g_do_dut_testing_fw_flashing;
extern char g_do_functional_testing;
extern char g_do_functional_testing_items_selection;
extern char g_do_dut_retest;
//c extern char g_do_dut_production_fw_flashing;
extern char g_funct_test_menu_selected_items[MAX_TEST_ID];
extern db_buff_t g_test_results_to_db;

int InitGUISocket(char *addrs, char *port) 
{
	int socket_fd, cli_len = 0;
	struct sockaddr_in serv_addr = {0};
	struct sockaddr_in cli_addr = {0};
	int enable = 1;

//	sleep(2);

	if ((g_gui_socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        	perror("can't open stream socket\n");
        	return -1;
	}

	if (setsockopt(g_gui_socket_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0) {
        	perror("setsockopt(SO_REUSEADDR) failed\n");
        	return -1;
    	}

	/* bind the local address, so that the cliend can send to server */
	bzero((char *) &serv_addr, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	if (addrs == NULL) {
        	serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    	} else {
        	serv_addr.sin_addr.s_addr = inet_addr(addrs);
	}

    	if (port == NULL) {
        	serv_addr.sin_port = htons(3030);
    	} else {
        	serv_addr.sin_port = htons(atoi(port));
	}

    	if (bind(g_gui_socket_fd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
        	perror("can't bind local address\n");
        	return -1;
    	}

    	/* listen to the socket */
    	listen(g_gui_socket_fd, 5); 

    	/* wait for a connection from a client; this is an iterative server */
    	cli_len = sizeof(cli_addr);
    	printf("\nWaiting for client to connect...\n");
    	socket_fd = accept(g_gui_socket_fd, (struct sockaddr *) &cli_addr, (unsigned int *)&cli_len);

    	if (socket_fd < 0) {
        	perror("can't connect using local address\n");
        	return -1;
    	}
   	printf("Connection established.\n");

 	return socket_fd;
}

void GUIProcSigHandler(int sig) {
	pid_t pid;
	pid = waitpid(-1, NULL, WNOHANG);

	if (pid == g_gui_pid) {
		printf("GUI Exited. Terminating the host application.\n");
//		if(system("clear"));
		exit(0);
	}
}

int CreateGUIProcess(void) {
	//char proc_args[128] = {0};

	printf("Current Priority = %d\n", getpriority(PRIO_PROCESS, 0));
	setpriority(PRIO_PROCESS, 0, -20);

	g_gui_pid = fork();
	if (g_gui_pid == 0)
	{
		prctl(PR_SET_PDEATHSIG, SIGKILL);
		if (g_gui_appname == NULL)
		{
			execv(DEFAULT_GUI_PATH, (char *[]){0});
			printf("ERROR: Please check %s\n", DEFAULT_GUI_PATH);
		}
		else
		{
			execv(g_gui_appname, (char *[]){0});
			printf("ERROR: Please check %s\n", g_gui_appname);
		}
		exit(1);
	}
	else
	{
		printf("GUI Application PID = %d\n", g_gui_pid);
		signal(SIGCHLD, GUIProcSigHandler);
	}

	printf("g_gui_nw_addrs: %s, g_gui_nw_port: %s", g_gui_nw_addrs, g_gui_nw_port);
	g_gui_nw_socket = InitGUISocket(g_gui_nw_addrs, g_gui_nw_port);
	if (g_gui_nw_socket < 0)
	{
		if (g_gui_pid != 0)
		{
		    kill(g_gui_pid, SIGKILL);
		}
		printf("ERROR: Network failed to establish.\n");
		printf("Test-JIG exited.\n");
		return FALSE;
	}

	return TRUE;
}

int ReadFromGUISocket(gui_test_cmd_t *info_cmd)
{
	#if 1 //MY_DEBUG
		CLIPrint(0, "\t\t myDebug_ReadFromGUISocket_Entry \n\r");	//c - added
	#endif

	memset(info_cmd, 0, sizeof(gui_test_cmd_t));
	size_t received = 0;
	while (received < sizeof(gui_test_cmd_t))
	{
		ssize_t count = read(g_gui_nw_socket,
			(char *)info_cmd + received, sizeof(gui_test_cmd_t) - received);
		if (count < 0 && errno == EINTR)
		{
			continue;
		}
		if (count <= 0)
		{
			if (count == 0)
			{
				fprintf(stderr, "GUI socket closed while receiving a command.\n");
			}
			else
			{
				perror("Failed to read GUI command");
			}
			return -1;
		}
		received += (size_t)count;
	}

	#if 1 //MY_DEBUG
		CLIPrint(0, "\t\t myDebug_ReadFromGUISocket_Exit \n\r");	//c - added
	#endif

	return (int)received;
}

int GUIResetAll(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = RESET_GUI;
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIInitAsPerTestConfig(void) 
{
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = UPDATE_GUI_ON_APP_INIT;

	#if 0	//c this is responsible to erase/check-out the other initial test - so commentout on temp-basis
	info_cmd.u.app.info_msg[0] = g_do_imp_and_volt_testing;
	info_cmd.u.app.info_msg[1] = g_do_dut_testing_fw_flashing;
	info_cmd.u.app.info_msg[2] = g_do_dut_production_fw_flashing;
	info_cmd.u.app.info_msg[3] = g_do_functional_testing;
	#endif

	info_cmd.u.app.info_msg[GUI_CONFIG_IMPEDANCE_INDEX] =
		(g_do_imp_and_volt_testing == 'y' || g_do_imp_and_volt_testing == 'Y') ? 1 : 0;
	//info_cmd.u.app.info_msg[1] = 1;//g_do_dut_testing_fw_flashing;
	//info_cmd.u.app.info_msg[2] = 1;//g_do_dut_production_fw_flashing;
	info_cmd.u.app.info_msg[GUI_CONFIG_FUNCTIONAL_INDEX] =
		(g_do_functional_testing == 'y' || g_do_functional_testing == 'Y') ? 1 : 0;

	for (int funct_test_items = 0; funct_test_items < MAX_TEST_ID; funct_test_items++) 
	{
		if (g_funct_test_menu_selected_items[funct_test_items]) 
		{
			info_cmd.u.app.info_msg[GUI_CONFIG_FUNCTIONAL_TESTS_OFFSET + funct_test_items] = 1;
		} 
		else
		{ 
			info_cmd.u.app.info_msg[GUI_CONFIG_FUNCTIONAL_TESTS_OFFSET + funct_test_items] = -1;
		}
	}

	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishTestStatus(int test_id, int test_status) 
{
	gui_test_cmd_t status;
	test_results_index_e gui_test_id = test_id;	// Convert Internal test_id to GUI ID.

	if (g_gui_nw_socket < 0) 
	{
		return -1;
	}

	//printf("H gui_test_id = %d\r\n", gui_test_id);
	if (gui_test_id >= SQL_DB_TEST_RESULTS_COUNT) 
	{	// Error in test_id GUI mapping
		return -1;
	}

	memset(&status, 0, sizeof(gui_test_cmd_t));
	status.cmd_type = TEST_CMD_STATUS;
	status.u.status.test_id = gui_test_id;
	status.u.status.test_status = test_status;
	return write(g_gui_nw_socket, &status, sizeof(gui_test_cmd_t));
}

int GUIPublishUserAction(const char *action_string, int user_attn) {
	gui_test_cmd_t action_cmd;
	if (g_gui_nw_socket < 0) {
		return -1;
	}

	memset(&action_cmd, 0, sizeof(gui_test_cmd_t));
	action_cmd.cmd_type = TEST_CMD_APPLICATION;
	action_cmd.u.app.info_id = SHOW_USER_INFO;
	action_cmd.u.app.user_attention = user_attn;
	strcpy(action_cmd.u.app.info_msg, action_string);
	return write(g_gui_nw_socket, &action_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishUserStatus(const char *action_string) {
	gui_test_cmd_t action_cmd;
	if(g_gui_nw_socket < 0) {
		return -1;
	}

	memset(&action_cmd, 0, sizeof(gui_test_cmd_t));
	action_cmd.cmd_type = TEST_CMD_APPLICATION;
	action_cmd.u.app.info_id = SHOW_USER_STATUS;
	strcpy(action_cmd.u.app.info_msg, action_string);
	return write(g_gui_nw_socket, &action_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishMainMenuDialog(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_MAIN_MENU_DIALOG;
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}


int GUIPublishMainConfigDialog(int take_testjig_id) 
{
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_MAIN_CONFIG_DIALOG;
	info_cmd.u.app.info_int = take_testjig_id;

	info_cmd.u.app.info_msg[GUI_CONFIG_IMPEDANCE_INDEX] = g_do_imp_and_volt_testing;
	#if TO_REMOVE_FLASHING_N_OTHER
		info_cmd.u.app.info_msg[1] = g_do_dut_testing_fw_flashing;
		info_cmd.u.app.info_msg[2] = g_do_dut_production_fw_flashing;
	#endif
	info_cmd.u.app.info_msg[GUI_CONFIG_FUNCTIONAL_INDEX] = g_do_functional_testing;

	for (int funct_test_items = 0; funct_test_items < MAX_TEST_ID; funct_test_items++) 
	{
		if (g_funct_test_menu_selected_items[funct_test_items]) 
		{
			#if TO_REMOVE_FLASHING_N_OTHER
				info_cmd.u.app.info_msg[4 + funct_test_items] = 1;
			#else 
				info_cmd.u.app.info_msg[GUI_CONFIG_FUNCTIONAL_TESTS_OFFSET + funct_test_items] = 1;
			#endif
		} 
		else
		{ 
			#if TO_REMOVE_FLASHING_N_OTHER
				info_cmd.u.app.info_msg[4 + funct_test_items] = -1;
			#else
				info_cmd.u.app.info_msg[GUI_CONFIG_FUNCTIONAL_TESTS_OFFSET + funct_test_items] = -1;
			#endif
		}
	}

	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishMsgWithYesNoPopup(char *popup_title, char *user_msg, char *yes_button_text, char *no_button_text, int auto_timout_time) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_MSG_WITH_YES_OR_NO_POPUP;
	info_cmd.u.app.info_int = auto_timout_time;
	strncpy(info_cmd.u.app.info_msg, user_msg, POPUP_MSG_SIZE);
	info_cmd.u.app.info_msg[sizeof(info_cmd.u.app.info_msg) - 1] = '\0'; // Guarantees null-termination //c - added
	if (yes_button_text != NULL) {
		strcpy(info_cmd.u.app.yes_button_text, yes_button_text);
	}

	if (no_button_text != NULL) {
		strcpy(info_cmd.u.app.no_button_text, no_button_text);
	}

	strcpy(info_cmd.u.app.popup_title, popup_title);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishProgressBarPopup(char *usr_msg, int time_period) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_PROGRESS_BAR_POPUP;
	info_cmd.u.app.info_int = time_period;
	strcpy(info_cmd.u.app.info_msg, usr_msg);
	//gui_test_info_msg_t *app_cmd = &(info_cmd.u.app);	//ANKZ
	//printf("Host App Socket Writing: %d\n", app_cmd->info_id);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIUpdateProgressBarPopup(int increament_value) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = UPDATE_PROGRESS_BAR_POPUP;
	info_cmd.u.app.info_int = increament_value;
	//gui_test_info_msg_t *app_cmd = &(info_cmd.u.app);	//ANKZ
	//printf("Host App Socket Writing: %d: %d\n", app_cmd->info_id, increament_value);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIEndProgressBarPopup(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = END_PROGRESS_BAR_POPUP;
	//gui_test_info_msg_t *app_cmd = &(info_cmd.u.app);	//ANKZ
	//printf("Host App Socket Writing: %d\n", app_cmd->info_id);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIKillProgressBarPopup(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = KILL_PROGRESS_BAR_POPUP;
	//gui_test_info_msg_t *app_cmd = &(info_cmd.u.app);	//ANKZ
	//printf("Host App Socket Writing: %d\n", app_cmd->info_id);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishIntInputPopup(char *popup_title, char *user_msg) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_INT_INPUT_POPUP;
	strncpy(info_cmd.u.app.info_msg, user_msg, POPUP_MSG_SIZE);
	info_cmd.u.app.info_msg[sizeof(info_cmd.u.app.info_msg) - 1] = '\0'; // Guarantees null-termination //c - added
	strcpy(info_cmd.u.app.popup_title, popup_title);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishTextInputPopup(char *popup_title, char *user_msg, char *yes_button_text, char *no_button_text, int auto_timout_time) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_TEXT_INPUT_POPUP;
	info_cmd.u.app.info_int = auto_timout_time;
	strncpy(info_cmd.u.app.info_msg, user_msg, POPUP_MSG_SIZE);
	info_cmd.u.app.info_msg[sizeof(info_cmd.u.app.info_msg) - 1] = '\0'; // Guarantees null-termination //c - added

	if (yes_button_text != NULL) {
		strcpy(info_cmd.u.app.yes_button_text, yes_button_text);
	}

	if (no_button_text != NULL) {
		strcpy(info_cmd.u.app.no_button_text, no_button_text);
	}

	strcpy(info_cmd.u.app.popup_title, popup_title);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIClosePCBAInputPopup(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = BARCODE_SCANNED_BY_CLI_APP;
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

void GUIInitProgressBar(char *progress_bar_msg, long progress_max_time) {
	g_gui_progress_bar_time = progress_max_time;
	strncpy(g_gui_progress_bar_msg, progress_bar_msg, POPUP_MSG_SIZE);
	g_gui_progress_bar_msg[sizeof(g_gui_progress_bar_msg) - 1] = '\0'; // Guarantees null-termination //c - added
	g_exit_gui_progress_bar_thread = FALSE;
	g_pause_gui_progress_bar_thread = FALSE;
}

void *GUIProgressBarThread(void *arg) {
	int progress_value = 0;
	int progress_increament = 0;
	GUIPublishProgressBarPopup(g_gui_progress_bar_msg, g_gui_progress_bar_time);

	progress_increament = (((float)(g_gui_progress_bar_time) / 100) * 1000000);
	for (progress_value = 0; progress_value < 100; progress_value++) {
		if (g_exit_gui_progress_bar_thread) {
			break;
		}

		if (g_pause_gui_progress_bar_thread) {
			progress_value--;
		}

		GUIUpdateProgressBarPopup(progress_value);
		usleep(progress_increament);
	}

	if (progress_value == 100) {
		GUIEndProgressBarPopup();
	} else {
		GUIKillProgressBarPopup();
	}

	pthread_exit(NULL);
}

int GUIPublishPCBANumber(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_BOARD_ID;
	strcpy(info_cmd.u.app.info_msg, g_test_results_to_db.PCBA_Number);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishHWRevision(void) 
{
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_HW_REV;
	strcpy(info_cmd.u.app.info_msg, g_test_results_to_db.Hardware_Revision);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishTestTime(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_EXE_TIME;
	strcpy(info_cmd.u.app.info_msg, g_test_results_to_db.Total_Test_Time);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishFinalTestResult(char result) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_FINAL_RESULT;
	info_cmd.u.app.info_int = result;
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}

int GUIPublishTestRemarks(void) {
	gui_test_cmd_t info_cmd;

	memset(&info_cmd, 0, sizeof(gui_test_cmd_t));
	info_cmd.cmd_type = TEST_CMD_APPLICATION;
	info_cmd.u.app.info_id = SHOW_REMARKS;
	strcpy(info_cmd.u.app.info_msg, g_test_results_to_db.Remarks);
	return write(g_gui_nw_socket, &info_cmd, sizeof(gui_test_cmd_t));
}
