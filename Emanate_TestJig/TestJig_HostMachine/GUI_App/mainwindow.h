#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QScreen>
#include <QTcpSocket>
#include <QDataStream>
#include <QByteArray>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QInputDialog>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QGroupBox>
#include <QTextStream>
#include <QDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QProgressDialog>
#include <QMovie>
#include <QFile>

#include "var.h"
extern uint8_t myVar;

extern int8_t var_Imp_n_Volt;
extern int8_t var_Func;

#include "include/gui_interface.h"

#define APP_SOCKET_IP       "127.0.0.1"
#define APP_SOCKET_PORT     3030
#define MAX_CMD_COUNT       20
#define MAX_GUI_NAME_SZ     100

#define GUI_TEST_FIELDS_NAME_ID_INDEX		0
#define GUI_TEST_FIELDS_ROW_VALUE_INDEX		1
#define GUI_TEST_FIELDS_COLUMN_VALUE_INDEX	2
#define GUI_TEST_FIELDS_HEIGHT_INDEX		3
#define GUI_TEST_FIELDS_WIDTH_INDEX		    4
#define GUI_TEST_FIELDS_NAME_PRINTS_INDEX	5

typedef enum {
	MAIN_MENU_DEFAULT = -1,
	MAIN_MENU_START_TEST = 0,
	MAIN_MENU_TEST_CONFIG = 1,
	MAIN_MENU_SHOW_DATABASE = 2,
	MAIN_MENU_COPY_DATABASE = 3,
	MAIN_MENU_DELETE_DATABASE = 4,
	MAIN_MENU_EXIT_APP = 5,
	MAIN_MENU_MAX_BUTTONS = 6
} main_menu_items_e;

static const char *main_menu_items_str[MAIN_MENU_MAX_BUTTONS] = {
	"1.Start Testing(or scan barcode to start)",
	"2.Change Testjig configurations",
	"3.Show Test Results Database",
	"4.Copy Test Results Database",
	"5.Delete Test Results Database",
	"6.Exit"
};

typedef enum 
{
	//MAIN_CONFIG_DEFAULT = -1,
	MAIN_CONFIG_I_AND_V_TEST = 0,
    #if TO_REMOVE_FLASHING_N_OTHER
        MAIN_CONFIG_TEST_FW_FLASH = 1,
        MAIN_CONFIG_PROD_FW_FLASH = 2,
    #endif
	MAIN_CONFIG_FUNCT_TEST = 1,
	MAIN_CONFIG_MAX_ITEMS = 2,
} main_config_items_e;

static const char *main_config_items_str[MAIN_CONFIG_MAX_ITEMS] = 
{
	"Do Impedance and Voltage testing for all DUTs",
    #if TO_REMOVE_FLASHING_N_OTHER
        "Do Testing FW Flashing for all DUTs",
        "Do Production FW Flashing for all DUTs",
    #endif
    "Do Functional Testing for all DUTs",
};


static const char* g_gui_test_fields_config[SQL_DB_TEST_RESULTS_COUNT][6] = 
{
	//FIELD NAME ID			     //ROW //COLUMN //HEIGHT //WIDTH	//PRINT NAME
	"lb_impedance_test",			"6",	"0",	"2",	"1",	"Impedance Test",
	"lb_voltage_test",			    "8",	"0",	"2", 	"1",	"Voltage Test",
	//"lb_test_fw_flash",			    "7",	"0",	"1",	"1",	"Test FW Flash",
	//"lb_usb_host_test",			    "8",	"0",	"1",	"1",	"USB Host Test",
	//"lb_ddr_test",				    "9",	"0",	"1",	"1",	"DDR Test",
	//"lb_emmc_test",				    "10",	"0",	"1",	"1",	"EMMC Test",
	"lb_green_led_test",		    "6",	"1",	"1",	"1",	"Green LED",
	"lb_red_led_test",				"7",	"1",	"1",	"1",	"Red LED",
	"lb_echo_bg22_test",			"8",	"1",	"1",	"1",	"Echo Radio-Board",
	"lb_bt_start_mg26_test",		"9",	"1",	"1",	"1",	"BT Start Mother-Board",
	"lb_bt_stop_mg26_test",			"10",	"1",	"1",	"1",	"BT Stop Mother-Board",

	"lb_pir_motion_log_start_test",		"6",	"2",	"1",	"1",	"PIR Motion Log Start",
    "lb_pir_motion_log_stop_test",		"7",	"2",	"1",	"1",	"PIR Motion Log Stop",
	"lb_pir_start_test",				"8",	"2",	"1",	"1",	"PIR Start",
	"lb_pir_stop_test",			        "9",	"2",	"1",	"1",	"PIR Stop",
    "lb_vbatt_sense_hw_rev_en_test",	"10",	"2",	"1",	"1",	"VBatSns HwRev Enable",

	"lb_vbatt_sense_hw_rev_dis_test",	"6",	"3",	"1",	"1",	"VBatSns HwRev Disable",
	"lb_ethernet_test",		            "7",	"3",	"1",	"1",	"Ethernet",
	"lb_flash_test",			        "8",	"3",	"1",	"1",	"Flash",
	"lb_bt_start_bg22_test",		    "9",	"3",	"1",	"1",	"BT Start Radio-Board",
	"lb_bg22_reset_test",			    "10",	"3",	"1",	"1",	"Radio-Board Reset",

    "lb_bg22_fw_download_sigal_test",	"6",	"4",	"1",	"1",	"Radio-Board FW Download Signal",
	"lb_bg22_sleep_test",			    "7",	"4",	"1",	"1",	"Radio-Board Sleep",
	"lb_bg22_sleep_wakeup_test",	    "8",	"4",	"1",	"1",	"Radio-Board Sleep WakeUp",
	"lb_bg22_rf_en_test",		        "9",	"4",	"1",	"1",	"Radio-Board RF Enable",
    "lb_bg22_rf_dis_test",			    "10",	"4",	"1",	"1",	"Radio-Board RF Disable",

	"lb_reserved_1_test",		    "6",	"5",	"2",	"1",	"Reserved 1",
	//"lb_reserved_2_test",			"8",	"5",	"2",	"1",	"Reserved 2 Test",
	#if EXTRA_TEST_CASES
   "lb_camera_power_test",			"8",	"3",	"1",	"1",	"Camera Power Test",
	"lb_brakepad_test",			    "9",	"3",	"1",	"1",	"Brakepad Test",
	"lb_clearance_light_test",		"10",	"3",	"1",	"1",	"Clearance Light Test",
	"lb_analog_sensor_test",		"11",	"3",	"1",	"1",	"Analog Sensor Test",

	"lb_fuel_gauge_test",			"5",	"4",	"1",	"1",	"Fuel Gauge Test",
	"lb_vehicle_power_test",		"6",	"4",	"1",	"1",	"Vehicle Power Test",
	"lb_solar_power_test",			"7",	"4",	"1",	"1",	"Solar Power Test",
	"lb_battery_power_test",		"8",	"4",	"1",	"1",	"Battery Power Test",
    #endif
	//"lb_conn_module_test",			"9",	"4",	"1",	"1",	"Connectivity Module Power",
	//"lb_production_fw_flash",		"10",	"4",	"1",	"1",	"Production FW Flash"
};


static main_menu_items_e main_menu_item_selected = MAIN_MENU_DEFAULT;

typedef struct _test_id_map_t {
    char gui_name[MAX_GUI_NAME_SZ];
} test_id_map_t;

namespace Ui {
    class MainWindow;
    class MainMenuDialog;
    class MainConfigDialog;
}

class MainConfigDialog : public QDialog
{
    Q_OBJECT
public:
    MainConfigDialog(QWidget *parent = 0);

    int dialogPosX = 0;
    int dialogPosY = 0;
public slots:
    void checkMainItemSelection(QListWidgetItem* item);
    void checkFunctTestItemSelection(QListWidgetItem* item);
    void selectAllMainItems();
    void selectNoMainItems();
    void selectPodrainItems();
    void selectNotPodrainItems();
    void save();
    void closeDialog();
private:
    QListWidget* mainConfigWidget;
    QListWidget* functTestConfigWidget;
    QDialogButtonBox* buttonBoxMain;
    QDialogButtonBox* buttonBoxSelection;
    QDialogButtonBox* podrainSelection;
    QGroupBox* horizontalGroupBox;
    QGroupBox* viewBox;
    QPushButton* selectAllMainButton;
    QPushButton* selectNoneMainButton;
    QPushButton* functTestSelectButton;
    QPushButton* podrainButton;
    QPushButton* notPodrainButton;
    QPushButton* saveButton;
    QPushButton* closeButton;

    void createListWidget();
    void createOtherWidgets();
    void createLayout();
    void createConnections();
};

class MainMenuDialog : public QDialog
{
    Q_OBJECT
public:
    MainMenuDialog(QWidget *parent = 0);

    int dialogPosX = 0;
    int dialogPosY = 0;

    void closeDialog();
public slots:
    void startTestOptionClicked();
    void showTestConfigOptionClicked();
    void showDataBaseOptionClicked();
    void copyDataBaseOptionClicked();
    void deleteDataBaseOptionClicked();
    void closeApplication();
private:
    QWidget* mainMenuWidget;
    QGroupBox* viewBox;
    QPushButton* menuOptionButton[MAIN_MENU_MAX_BUTTONS];
    QPushButton* saveButton;
    QPushButton* closeButton;

    void createMainMenu();
    void createOtherWidgets();
    void createLayout();
    void createConnections();
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();
    int OpenConnection();
    int write_to_socket(gui_test_cmd_t *test_cmd);
    void init_all_widgets();
    void updateOnHostAppInit(gui_test_info_msg_t *app_cmd);
    void updateTestStatus(gui_test_cmd_t *ptest_cmd);
    void updateApplication(gui_test_cmd_t *app_cmd);
    void keyPressEvent(QKeyEvent *event);
    void init_test_id_map(void);
    void showMainMenuDialog(void);
    void closeMainMenuDialog(void);
    void showTestConfigDialog(gui_test_info_msg_t *app_cmd);
    void showIntInputPopup(gui_test_info_msg_t *app_cmd);
    void showTextInputPopup(gui_test_info_msg_t *app_cmd);
    void showMsgWithYesNoPopup(gui_test_info_msg_t *app_cmd);
    void showDUTFlashingUSBDevConnectPopup(void);
    void showProgressBar(gui_test_info_msg_t *app_cmd);
    void updateProgressBar(gui_test_info_msg_t *app_cmd);
    void endProgressBar(void);
    void killProgressBar(void);

    QPushButton *pbExit;
    QTcpSocket *tcpSocket;
    QDataStream in;
    QLabel *lb_mfi;
    QProgressDialog *progressBar;
    MainMenuDialog *mmdlg;
    MainConfigDialog *cdlg;
    gui_test_cmd_t test_cmd[MAX_CMD_COUNT];
    test_id_map_t test_id_map[SQL_DB_TEST_RESULTS_COUNT];
    bool map_init_done;
    bool is_socket_connected;

private:
    void updateUserInfo(const char *info_str, int blink);
    void updateUserStatus(const char *info_str);
    void updateHWRevision(const char *hw_rev);
    void updatePCBANumber(const char *pcba_str);
    void updateTestRemarks(const char *remarks);
    void updateExecutionTime(const char *exe_time);
    void updateFinalResult(int result);
    Ui::MainWindow *ui;
    QByteArray pendingSocketData;
    QTimer  *timer;
    int flag_status;
    int timer_count = 0;

private slots:
    void socket_connected();
    void socket_disconnected();
    void read_app_socket();
    void exit_process();
    void on_pushButton_released();
    void blink_tick();
};

static int g_testjig_id = 0;
static char g_config_items_value[512] = {0};
static MainWindow *obj = NULL;

#endif // MAINWINDOW_H
