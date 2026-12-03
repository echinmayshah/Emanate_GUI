#ifndef __GUI_INTERFACE_H__
#define __GUI_INTERFACE_H__

#include "TJ_Host_DBHandler.h"

enum
{
    GUI_CONFIG_IMPEDANCE_INDEX = 0,
    GUI_CONFIG_FUNCTIONAL_INDEX = 1,
    GUI_CONFIG_FUNCTIONAL_TESTS_OFFSET = 2
};

typedef enum 
{
    TEST_CMD_STATUS,
    TEST_CMD_APPLICATION
} gui_cmd_e;

typedef enum 
{
    RESET_GUI = 0,
    UPDATE_GUI_ON_APP_INIT = 1,
    SHOW_MAIN_MENU_DIALOG = 2,
    RESPONSE_OF_MAIN_MENU_DIALOG = 3,
    SHOW_MAIN_CONFIG_DIALOG = 4,
    RESPONSE_OF_MAIN_CONFIG_DIALOG =5,
    SHOW_MSG_WITH_YES_OR_NO_POPUP = 6,
    RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP = 7,
    SHOW_PROGRESS_BAR_POPUP = 8,
    UPDATE_PROGRESS_BAR_POPUP = 9,
    END_PROGRESS_BAR_POPUP = 10,
    KILL_PROGRESS_BAR_POPUP = 11,
    SHOW_TEXT_INPUT_POPUP = 12,
    RESPONSE_OF_TEXT_INPUT_POPUP = 13,
    SHOW_INT_INPUT_POPUP = 14,
    RESPONSE_OF_INT_INPUT_POPUP = 15,
    BARCODE_SCANNED_BY_CLI_APP = 16,
    SHOW_BOARD_ID = 17,
    SHOW_HW_REV = 18,
    SHOW_USER_INFO = 19,
    SHOW_USER_STATUS = 20,
    SHOW_REMARKS = 21,
    SHOW_EXE_TIME = 22,
    SHOW_FINAL_RESULT = 23
} gui_test_info_e;

/*********** Structures ***********/
typedef struct __attribute__((packed)) _gui_test_status_t 
{
	test_results_index_e		test_id;
	test_results_value_e		test_status;
	int				test_exec_time;
} gui_test_status_t;

typedef struct __attribute__((packed)) _gui_test_info_msg_t 
{
	gui_test_info_e 		info_id;
	int                		user_attention;
	int 				    info_int;
	char				    popup_title[128];
	char				    yes_button_text[16];
	char				    no_button_text[16];
	char               		info_msg[1024];
    char               		my_info_msg[3];
} gui_test_info_msg_t;

typedef struct __attribute__((packed)) _gui_test_cmd_t 
{
	gui_cmd_e cmd_type;
	union 
    {
        gui_test_status_t   status;
        gui_test_info_msg_t app;
	} u;
} gui_test_cmd_t;



#if 0//c
    

    #ifdef __cplusplus
    extern "C" {
    #endif

    // Replace 'int' and 'my_shared_var' with your actual type and variable name
    extern int my_shared_var; 

    #ifdef __cplusplus
    }
    #endif

#endif // GUI_INTERFACE_H


#endif // __GUI_INTERFACE_H__
