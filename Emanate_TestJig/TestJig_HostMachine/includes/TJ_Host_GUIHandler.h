#ifndef GUIHANDLER_H
#define GUIHANDLER_H

#include "gui_interface.h"

#define DEFAULT_GUI_PATH		"./testjig_gui"
#define POPUP_MSG_SIZE			1024

int CreateGUIProcess(void);
int ReadFromGUISocket(gui_test_cmd_t *info_cmd);
int GUIResetAll(void);
int GUIInitAsPerTestConfig(void);
int GUIPublishTestStatus(int test_id, int test_status);
int GUIPublishUserAction(const char *action_string, int user_attn);
int GUIPublishUserStatus(const char *action_string);
int GUIPublishMainMenuDialog(void);
int GUIPublishMainConfigDialog(int take_testjig_id);
int GUIPublishMsgWithYesNoPopup(char *popup_title, char *user_msg, char *yes_button_text, char *no_button_text, int auto_timout_time);
int GUIPublishProgressBarPopup(char *usr_msg, int time_period);
int GUIUpdateProgressBarPopup(int increament_value);
int GUIEndProgressBarPopup(void);
int GUIKillProgressBarPopup(void);
int GUIPublishIntInputPopup(char *popup_title, char *user_msg);
int GUIPublishTextInputPopup(char *popup_title, char *user_msg, char *yes_button_text, char *no_button_text, int auto_timout_time);
int GUIClosePCBAInputPopup(void);
void GUIInitProgressBar(char *progress_bar_msg, long progress_max_time);
void *GUIProgressBarThread(void *arg);
int GUIPublishPCBANumber(void);
int GUIPublishHWRevision(void);
int GUIPublishTestTime(void);
int GUIPublishFinalTestResult(char result);
int GUIPublishTestRemarks(void);

#endif //GUIHANDLER_H
