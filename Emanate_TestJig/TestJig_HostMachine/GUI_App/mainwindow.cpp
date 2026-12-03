#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTimer>
#include <QMessageBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QListWidget>
#include <QListWidgetItem>
#include <string>
#include <unistd.h>
#include <sys/stat.h>
#include "include/gui_interface.h"
#include "TJ_Host_CLIHandler.h"




bool pcba_popup_published = false;
bool funct_testing_dialog_open = false;
gui_test_cmd_t gui_resp;
bool is_ubuntu_16_04 = false;
//bool is_all_functional_tests_checked = false;

int item_value = 0;
QLabel *pLabel;
QFont fontSet;
QFont fontCancel;

int8_t var_Imp_n_Volt = 0;
int8_t var_Func = 0;	

//int my_shared_var; 

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    //qDebug() << "Launching GUI Mainwindow";
    ui->setupUi(this);
    map_init_done = false;
    init_all_widgets();
    tcpSocket = new QTcpSocket(this);
    pbExit = findChild<QPushButton *>("btn_exit");
    //qDebug() << "Connecting GUI Mainwindow";
    connect(pbExit, SIGNAL (released()), this, SLOT(exit_process()));
    qDebug() << "Launched GUI Mainwindow";
    obj = this;
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_pushButton_released()
{
    exit_process();
}

void MainWindow::exit_process()
{
    //qDebug() << "Exited";
    QCoreApplication::quit();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    //qDebug() << "In Key press event";
#if 0
    if(event->key() != Qt::Key_Alt)
    {
        if(event->modifiers() & Qt::AltModifier)
        {
            qDebug() << QString("Alt+%1").arg(event->text());
        }
    }
#endif
}

void MainWindow::init_test_id_map(void)
{
    strcpy(test_id_map[IMPEDANCE_TEST].gui_name, g_gui_test_fields_config[IMPEDANCE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[VOLTAGE_TEST].gui_name, g_gui_test_fields_config[VOLTAGE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    #if TO_REMOVE_FLASHING_N_OTHER
		strcpy(test_id_map[FLASHING].gui_name, g_gui_test_fields_config[FLASHING][GUI_TEST_FIELDS_NAME_ID_INDEX]);
		strcpy(test_id_map[USB_HOST_TEST].gui_name, g_gui_test_fields_config[USB_HOST_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
		strcpy(test_id_map[DDR_TEST].gui_name, g_gui_test_fields_config[DDR_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
		strcpy(test_id_map[EMMC_TEST].gui_name, g_gui_test_fields_config[EMMC_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    #endif
	strcpy(test_id_map[GREEN_LED_TEST].gui_name, g_gui_test_fields_config[GREEN_LED_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[RED_LED_TEST].gui_name, g_gui_test_fields_config[RED_LED_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[ECHO_BG22_TEST].gui_name, g_gui_test_fields_config[ECHO_BG22_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BT_START_MG26_TEST].gui_name, g_gui_test_fields_config[BT_START_MG26_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BT_STOP_MG26_TEST].gui_name, g_gui_test_fields_config[BT_STOP_MG26_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[PIR_MOTION_LOG_START_TEST].gui_name, g_gui_test_fields_config[PIR_MOTION_LOG_START_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[PIR_MOTION_LOG_STOP_TEST].gui_name, g_gui_test_fields_config[PIR_MOTION_LOG_STOP_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[PIR_START_TEST].gui_name, g_gui_test_fields_config[PIR_START_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[PIR_STOP_TEST].gui_name, g_gui_test_fields_config[PIR_STOP_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[VBATT_SNS_HW_REV_EN_TEST].gui_name, g_gui_test_fields_config[VBATT_SNS_HW_REV_EN_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[VBATT_SNS_HW_REV_DIS_TEST].gui_name, g_gui_test_fields_config[VBATT_SNS_HW_REV_DIS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[ETHERNET_TEST].gui_name, g_gui_test_fields_config[ETHERNET_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[FLASH_TEST].gui_name, g_gui_test_fields_config[FLASH_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BT_START_BG22_TEST].gui_name, g_gui_test_fields_config[BT_START_BG22_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BG22_RESET_TEST].gui_name, g_gui_test_fields_config[BG22_RESET_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BG22_FW_DOWNLOAD_SIGNAL_TEST].gui_name, g_gui_test_fields_config[BG22_FW_DOWNLOAD_SIGNAL_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BG22_SLEEP_TEST].gui_name, g_gui_test_fields_config[BG22_SLEEP_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BG22_SLEEP_WAKEUP_TEST].gui_name, g_gui_test_fields_config[BG22_SLEEP_WAKEUP_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BG22_RF_EN_TEST].gui_name, g_gui_test_fields_config[BG22_RF_EN_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BG22_RF_DIS_TEST].gui_name, g_gui_test_fields_config[BG22_RF_DIS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[RESERVED_1_TEST].gui_name, g_gui_test_fields_config[RESERVED_1_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    //strcpy(test_id_map[RESERVED_2_TEST].gui_name, g_gui_test_fields_config[RESERVED_2_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    #if EXTRA_TEST_CASES
	strcpy(test_id_map[CAMERA_POWER_TEST].gui_name, g_gui_test_fields_config[CAMERA_POWER_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BRAKEPAD_TEST].gui_name, g_gui_test_fields_config[BRAKEPAD_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[CLEARANCE_LIGHT_TEST].gui_name, g_gui_test_fields_config[CLEARANCE_LIGHT_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[ANALOG_SENSORS_TEST].gui_name, g_gui_test_fields_config[ANALOG_SENSORS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[FUEL_GAUGE_TEST].gui_name, g_gui_test_fields_config[FUEL_GAUGE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[VEHICLE_POWER_TEST].gui_name, g_gui_test_fields_config[VEHICLE_POWER_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[SOLAR_POWER_TEST].gui_name, g_gui_test_fields_config[SOLAR_POWER_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
    strcpy(test_id_map[BATTERY_POWER_TEST].gui_name, g_gui_test_fields_config[BATTERY_POWER_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
	#endif
    #if TO_REMOVE_FLASHING_N_OTHER
		strcpy(test_id_map[CONN_MODULE_POWER].gui_name, g_gui_test_fields_config[CONN_MODULE_POWER][GUI_TEST_FIELDS_NAME_ID_INDEX]);
		strcpy(test_id_map[PRODUCTION_FLASHING].gui_name, g_gui_test_fields_config[PRODUCTION_FLASHING][GUI_TEST_FIELDS_NAME_ID_INDEX]);
	#endif
}

void MainWindow::init_all_widgets()
{
    QLabel *pLabel;

    if (!map_init_done)
    {
        init_test_id_map(); // First Init the map.
        map_init_done = true;
    }

    for (int i = 0; i < SQL_DB_TEST_RESULTS_COUNT; i++)
    {
        pLabel = findChild<QLabel *>(test_id_map[i].gui_name);
        if (pLabel == NULL)
        {
            continue;
        }
        pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
        if(strcmp(test_id_map[i].gui_name,"lb_final_res") == 0)
        {
            pLabel->setText("");
        }
    }

    pLabel = findChild<QLabel *>("lb_user_info");
    pLabel->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR));
    pLabel->setText(" ");

    pLabel = findChild<QLabel *>("lb_user_status");
    pLabel->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR));
    pLabel->setText(" ");

    pLabel = findChild<QLabel *>("lb_hw_rev");
    pLabel->setText(" ");

    pLabel = findChild<QLabel *>("lb_pcba_number");
    pLabel->setText(" ");

    pLabel = findChild<QLabel *>("lb_remark");
    pLabel->setText(" ");

    pLabel = findChild<QLabel *>("lb_exe_time");
    pLabel->setText(" ");

    pLabel = findChild<QLabel *>("lb_final_res");
    pLabel->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_ENABLED_COLOR));
    pLabel->setText(" ");

    return;
}

void MainWindow::updateTestStatus(gui_test_cmd_t *test_cmd)
{
    QLabel *pLabel, *pLabel1;

    gui_test_status_t *test_status = &(test_cmd->u.status);
    //qDebug() << "Test ID = " << test_status->test_id;
    //qDebug() << "Test stat = " << test_status->test_status;

    if ((test_status->test_id) < SQL_DB_TEST_RESULTS_COUNT)
    {
        //qDebug() << "gui: " << test_id_map[test_status->test_id].gui_name;
        pLabel = findChild<QLabel *>(test_id_map[test_status->test_id].gui_name);
        pLabel1 = findChild<QLabel *>("lb_user_info");
    }
    else
    {
        //qDebug() << "ERROR: Invalid test_id = " << test_status->test_id;
        pLabel = NULL;
    }

    if (pLabel != NULL)
    {
        if (test_status->test_status == TEST_START)
        {
            pLabel->setStyleSheet("QLabel { "TEST_STARTED_COLOR"}");
        }
        else if (test_status->test_status == TEST_PASS)
        {
            pLabel->setStyleSheet("QLabel { "TEST_PASSED_COLOR"}");
        }
        else if (test_status->test_status == TEST_FAIL)
        {
            pLabel->setStyleSheet("QLabel { "TEST_FAILED_COLOR"}");
        }
    }
}

void MainWindow::updateUserInfo(const char *info_str, int blink)
{
    QLabel *pLabel = findChild<QLabel *>("lb_user_info");
    pLabel->setText(info_str);
    int prev_blink;

    if(timer_count == 0) {
        timer = new QTimer();
        flag_status = false;
        connect(timer, SIGNAL(timeout()), this, SLOT(blink_tick()));
        timer_count++;
    }

    int curr_blink = blink;
    if ( (blink == true) && (curr_blink != prev_blink) ) {
        timer->start(700);
        prev_blink = curr_blink;
    } else if(blink == false) {
        flag_status = 3;
        timer->stop();
	pLabel->setStyleSheet("QLabel {"FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR"}");
        prev_blink = curr_blink;
    }
}

void MainWindow::updateUserStatus(const char *info_str)
{
    QLabel *pLabel = findChild<QLabel *>("lb_user_status");
    pLabel->setText(info_str);
}

void MainWindow::blink_tick()
{
    QLabel *pLabel = findChild<QLabel *>("lb_user_info");

    if (flag_status) {
        pLabel->setStyleSheet("QLabel {"FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR"}");
        flag_status = false;
    } else {
        pLabel->setStyleSheet("QLabel {"FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_BLINK_COLOR"}");
        flag_status = true;
    }
}

#if 0 //c - oc
void MainWindow::updateOnHostAppInit(gui_test_info_msg_t *app_cmd)
{
	fontSet.setFamily(QString::fromUtf8("FreeSans"));
	fontSet.setPointSize(16);
	fontSet.setBold(false);
	fontSet.setWeight(50);
	fontCancel.setStrikeOut(false);

	fontCancel.setFamily(QString::fromUtf8("FreeSans"));
	fontCancel.setPointSize(16);
	fontCancel.setBold(false);
	fontCancel.setWeight(50);
	fontCancel.setStrikeOut(true);

	memset(g_config_items_value, '0', sizeof(g_config_items_value));
	strcpy(g_config_items_value, app_cmd->info_msg);

	qDebug("--------------->data: %s", g_config_items_value);
	//qDebug("--------------->data: %s", g_config_items_value.c_str());
	//qDebug("--------------->data: %s", g_config_items_value.toLocal8Bit().constData());

	{
		char my_array[64];// = "Hello World";
		strcpy(my_array, app_cmd->info_msg);
		qDebug("Data: %s", my_array);

		qDebug("Data: %d %d %d %d %d", g_config_items_value[0], g_config_items_value[1], g_config_items_value[2], g_config_items_value[3], g_config_items_value[4]);
		
		#if 0	//c
		std::string my_std_string[64];// = "Hello C++";
		strcpy(my_std_string, app_cmd->info_msg);
		qDebug("Data: %s", my_std_string.c_str());

		QString my_qstring[64];// = "Hello Qt";
		strcpy(my_qstring, app_cmd->info_msg);
		qDebug("Data: %s", my_qstring.toLocal8Bit().constData());
		#endif
	}

	//c - oc for(int i = 0; i < MAIN_CONFIG_MAX_ITEMS + MAX_TEST_ID; i++) 
	for(int i = 0; i < MAIN_CONFIG_MAX_ITEMS + MAX_TEST_ID; i++) 
	{
		if (i == MAIN_CONFIG_I_AND_V_TEST) 
		{
			if (g_config_items_value[MAIN_CONFIG_I_AND_V_TEST] == 'n' || g_config_items_value[MAIN_CONFIG_I_AND_V_TEST] == 'N') 
			{
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[IMPEDANCE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
				pLabel->setFont(fontCancel);
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[VOLTAGE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
				pLabel->setFont(fontCancel);
				#if TO_REMOVE_FLASHING_N_OTHER
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[CONN_MODULE_POWER][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				#endif
			} 
			else 
			{
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[IMPEDANCE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
				pLabel->setFont(fontSet);
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[VOLTAGE_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
				pLabel->setFont(fontSet);
				#if TO_REMOVE_FLASHING_N_OTHER
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[CONN_MODULE_POWER][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
				#endif
			}
		} 
		#if TO_REMOVE_FLASHING_N_OTHER
			else if (i == MAIN_CONFIG_TEST_FW_FLASH) 
			{
				if (g_config_items_value[MAIN_CONFIG_TEST_FW_FLASH] == 'n' || g_config_items_value[MAIN_CONFIG_TEST_FW_FLASH] == 'N') 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[FLASHING][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[USB_HOST_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[DDR_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[EMMC_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				} 
				else 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[FLASHING][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[USB_HOST_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[DDR_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[EMMC_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
				}
			} 
			else if (i == MAIN_CONFIG_PROD_FW_FLASH) 
			{
				if (g_config_items_value[MAIN_CONFIG_PROD_FW_FLASH] == 'n' || g_config_items_value[MAIN_CONFIG_PROD_FW_FLASH] == 'N') {
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[PRODUCTION_FLASHING][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				} else {
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[PRODUCTION_FLASHING][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
				}
			} 
		#endif
		else if (i >= MAIN_CONFIG_FUNCT_TEST) 
		{
			#if 1	//c - oc
			if (g_config_items_value[MAIN_CONFIG_FUNCT_TEST] == 'n' || g_config_items_value[MAIN_CONFIG_FUNCT_TEST] == 'N') 
			{
				for(int funct_test = GPS_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				}

				break;
			}

			#if 0	//c - temp
			if (i == MAIN_CONFIG_FUNCT_TEST + 1) 
			{
				for(int funct_test = GPS_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				}

				break;
			}
			#endif
			
			if (i == MAIN_CONFIG_FUNCT_TEST + 1) 
			{
				if (g_config_items_value[i] == 1) 
				{
					for(int funct_test = GPS_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
						pLabel->setFont(fontSet);
					}

					break;
				}
			} 
			else if (i >= (TEST_ID_GPS_TEST + MAIN_CONFIG_FUNCT_TEST + 1) && i <= (TEST_ID_LED_DAUGHTER_BOARD_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
			{
				if (g_config_items_value[i] == -1) 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[i + 1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				} 
				else 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[i + 1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
				}
			} 
			else if (i == (TEST_ID_GPIO_MODULES_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
			{
				if (g_config_items_value[i] == -1) 
				{
					for(int funct_test = SOLENOID_VALVE_TEST; funct_test <= CLEARANCE_LIGHT_TEST; funct_test++) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
						pLabel->setFont(fontCancel);
					}
				} 
				else 
				{
					for(int funct_test = SOLENOID_VALVE_TEST; funct_test <= CLEARANCE_LIGHT_TEST; funct_test++) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
						pLabel->setFont(fontSet);
					}
				}
			} 
			else if (i == (TEST_ID_BG22_RF_DIS_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
			{
				if (g_config_items_value[i] == -1) 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[ANALOG_SENSORS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
					pLabel->setFont(fontCancel);
				} 
				else 
				{
					pLabel = findChild<QLabel *>(g_gui_test_fields_config[ANALOG_SENSORS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
					pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
					pLabel->setFont(fontSet);
				}
			} 
			else if (i == (TEST_ID_POWER_SECTION_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
			{
				if (g_config_items_value[i] == -1) 
				{
					for(int funct_test = FUEL_GAUGE_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
						pLabel->setFont(fontCancel);
					}
				} 
				else 
				{
					for(int funct_test = FUEL_GAUGE_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
						pLabel->setFont(fontSet);
					}
				}
			}
			#endif

			#if 0	//c - myc
				#if 0	//c - temp
					if (g_config_items_value[MAIN_CONFIG_FUNCT_TEST] == 'n' || g_config_items_value[MAIN_CONFIG_FUNCT_TEST] == 'N') 
					{
						for(int funct_test = GPS_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
							pLabel->setFont(fontCancel);
						}

						break;
					}
				#endif

				#if 1	//c - temp
					#if 0
					if (i == MAIN_CONFIG_FUNCT_TEST + 1) 
					{
						for(int funct_test = GPS_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
							pLabel->setFont(fontCancel);
						}

						break;
					}
					#endif

					if (g_config_items_value[i] == 1) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[i][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
						pLabel->setFont(fontSet);
					
						//break;
					}
					else //if (g_config_items_value[i] == -1) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[i][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
						pLabel->setFont(fontCancel);

						//break;
					}
				#endif
				
				#if 0
				if (i == MAIN_CONFIG_FUNCT_TEST + 1) 
				{
					if (g_config_items_value[i] == 1) 
					{
						for(int funct_test = GPS_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
							pLabel->setFont(fontSet);
						}

						break;
					}
				} 
				else if (i >= (TEST_ID_GPS_TEST + MAIN_CONFIG_FUNCT_TEST + 1) && i <= (TEST_ID_LED_DAUGHTER_BOARD_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
				{
					if (g_config_items_value[i] == -1) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[i + 1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
						pLabel->setFont(fontCancel);
					} 
					else 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[i + 1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
						pLabel->setFont(fontSet);
					}
				} 
				else if (i == (TEST_ID_GPIO_MODULES_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
				{
					if (g_config_items_value[i] == -1) 
					{
						for(int funct_test = SOLENOID_VALVE_TEST; funct_test <= CLEARANCE_LIGHT_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
							pLabel->setFont(fontCancel);
						}
					} 
					else 
					{
						for(int funct_test = SOLENOID_VALVE_TEST; funct_test <= CLEARANCE_LIGHT_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
							pLabel->setFont(fontSet);
						}
					}
				} 
				else if (i == (TEST_ID_ANALOG_SENSOR_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
				{
					if (g_config_items_value[i] == -1) 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[ANALOG_SENSORS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
						pLabel->setFont(fontCancel);
					} 
					else 
					{
						pLabel = findChild<QLabel *>(g_gui_test_fields_config[ANALOG_SENSORS_TEST][GUI_TEST_FIELDS_NAME_ID_INDEX]);
						pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
						pLabel->setFont(fontSet);
					}
				} 
				else if (i == (TEST_ID_POWER_SECTION_TEST + MAIN_CONFIG_FUNCT_TEST + 1)) 
				{
					if (g_config_items_value[i] == -1) 
					{
						for(int funct_test = FUEL_GAUGE_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
							pLabel->setFont(fontCancel);
						}
					} 
					else 
					{
						for(int funct_test = FUEL_GAUGE_TEST; funct_test <= BATTERY_POWER_TEST; funct_test++) 
						{
							pLabel = findChild<QLabel *>(g_gui_test_fields_config[funct_test][GUI_TEST_FIELDS_NAME_ID_INDEX]);
							pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
							pLabel->setFont(fontSet);
						}
					}
				}
				#endif
			#endif
		}
	}
}
#endif

#if 1 //c - myc - proven_1_safe
void MainWindow::updateOnHostAppInit(gui_test_info_msg_t *app_cmd)
{
	fontSet.setFamily(QString::fromUtf8("FreeSans"));
	fontSet.setPointSize(16);
	fontSet.setBold(false);
	fontSet.setWeight(50);
	fontCancel.setStrikeOut(false);

	fontCancel.setFamily(QString::fromUtf8("FreeSans"));
	fontCancel.setPointSize(16);
	fontCancel.setBold(false);
	fontCancel.setWeight(50);
	fontCancel.setStrikeOut(true);

	{	//c - to disable all the test at power-on
		static uint8_t init = 0;
		if(init == 0)
		{
			//app_cmd->info_msg
			//memset(app_cmd->info_msg, '0', 1023);
			strcpy(app_cmd->info_msg, "");
			init = 1;
		}
	}

	memset(g_config_items_value, '0', sizeof(g_config_items_value));
	strcpy(g_config_items_value, app_cmd->info_msg);
	
	#if 0	//c - added
	{
		qDebug("\n\r 3rd_start");
		qDebug("g_config_items_value[0]/Imp_n_Volt_Test				= %d \r\n", g_config_items_value[0]);
		qDebug("g_config_items_value[1]/Func_Test 					= %d \r\n", g_config_items_value[1]);
		qDebug("g_config_items_value[2]/All_Test					= %d \r\n", g_config_items_value[2]);
		qDebug("g_config_items_value[3]/GREEN_LED_TEST				= %d \r\n", g_config_items_value[3]);
		qDebug("g_config_items_value[4]/RED_LED_TEST				= %d \r\n", g_config_items_value[4]);
		qDebug("g_config_items_value[5]/ECHO_BG22_TEST				= %d \r\n", g_config_items_value[5]);
		qDebug("g_config_items_value[6]/BT_START_MG26_TEST    		= %d \r\n", g_config_items_value[6]);
		qDebug("g_config_items_value[7]/BT_STOP_MG26_TEST			= %d \r\n", g_config_items_value[7]);
		qDebug("g_config_items_value[8]/PIR_MOTION_LOG_START_TEST	= %d \r\n", g_config_items_value[8]);
		qDebug("g_config_items_value[9]/PIR_MOTION_LOG_STOP_TEST	= %d \r\n", g_config_items_value[9]);
		qDebug("g_config_items_value[10]/PIR_START_TEST 			= %d \r\n", g_config_items_value[10]);
		qDebug("3rd_end \n\r");
	}
	#endif

	for(volatile int i = 0; i < MAIN_CONFIG_MAX_ITEMS + MAX_TEST_ID; i++) 
	{
		if(i == 0)	//impTest, voltTest
		{
			if(var_Imp_n_Volt == 1)
			{
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[i][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
				pLabel->setFont(fontSet);

				pLabel = findChild<QLabel *>(g_gui_test_fields_config[i+1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
				pLabel->setFont(fontSet);

				qDebug("g_config_items_value[%d] == 1 run \r\n", i);
			}
			else 
			{
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[i][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
				pLabel->setFont(fontCancel);

				pLabel = findChild<QLabel *>(g_gui_test_fields_config[i+1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
				pLabel->setFont(fontCancel);

				qDebug("g_config_items_value[%d] != 1 run \r\n", i);
			}
		}
		else if(i == 2)
		{
			qDebug("g_config_items_value[%d] entry \r\n", i);
		}
		else if(i > 2)
		{
			if (g_config_items_value[i] != 1) 
			{
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[i-1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_DISABLED_COLOR"}");
				pLabel->setFont(fontCancel);
			}
			else 
			{
				pLabel = findChild<QLabel *>(g_gui_test_fields_config[i-1][GUI_TEST_FIELDS_NAME_ID_INDEX]);
				pLabel->setStyleSheet("QLabel { "TEST_ENABLED_COLOR"}");
				pLabel->setFont(fontSet);
			}
		}
	}
}
#endif

void MainWindow::showMainMenuDialog(void)
{
	mmdlg = new MainMenuDialog(this);
	mmdlg -> exec();
}

void MainWindow::closeMainMenuDialog(void)
{
	main_menu_item_selected = MAIN_MENU_MAX_BUTTONS;
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_MENU_DIALOG;
	gui_resp.u.app.info_int = main_menu_item_selected + 1;
	obj->write_to_socket(&gui_resp);
}

void MainWindow::showTestConfigDialog(gui_test_info_msg_t *app_cmd) {
	memset(g_config_items_value, '0', sizeof(g_config_items_value));
	strcpy(g_config_items_value, app_cmd->info_msg);
	cdlg = new MainConfigDialog(this);	
	cdlg -> exec();
}

void MainWindow::showMsgWithYesNoPopup(gui_test_info_msg_t *app_cmd)
{
	QString popupMsg;
	QMessageBox msgBox;
	QAbstractButton *newYesButton;
	QAbstractButton *newNoButton;

	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MSG_WITH_YES_OR_NO_POPUP;

	popupMsg.append(app_cmd->info_msg);

	msgBox.setWindowTitle(app_cmd->popup_title);
	msgBox.setWindowFlags(Qt::CustomizeWindowHint | Qt::WindowTitleHint);
	msgBox.setText(popupMsg);

	if (strlen(app_cmd->yes_button_text)) {
		newYesButton = msgBox.addButton(trUtf8(app_cmd->yes_button_text), QMessageBox::YesRole);
		if (app_cmd->info_int) {
			newYesButton->animateClick((app_cmd->info_int)*1000);
		}
		if (strlen(app_cmd->no_button_text)) {
			newNoButton = msgBox.addButton(trUtf8(app_cmd->no_button_text), QMessageBox::NoRole);
		}
	} else {
		msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::Cancel);
		msgBox.setDefaultButton(QMessageBox::Cancel);
	}

	msgBox.exec();
	if (app_cmd->info_int) {
		return;
	} else {
		if (msgBox.clickedButton() == newYesButton) {
			gui_resp.u.app.info_int = 1;
		} else if (msgBox.clickedButton() == newNoButton) {
			gui_resp.u.app.info_int = 0;
		}
	}

	obj->write_to_socket(&gui_resp);
}

void MainWindow::showTextInputPopup(gui_test_info_msg_t *app_cmd)
{
	bool ok;
        int result = QDialog::Accepted;
	QString popupMsg;
        QString text;
	QInputDialog TextInputPopup;

	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_TEXT_INPUT_POPUP;

	popupMsg.append(app_cmd->info_msg);

	TextInputPopup.setWindowTitle(tr(app_cmd->popup_title));
	TextInputPopup.setLabelText(popupMsg);
	TextInputPopup.setOkButtonText(tr(app_cmd->yes_button_text));
	TextInputPopup.setCancelButtonText(tr(app_cmd->no_button_text));

        while (result == QDialog::Accepted && text.isEmpty()) {
            result = TextInputPopup.exec();
            text = TextInputPopup.textValue();
        }

	if (result && !text.isEmpty())
	{
		QByteArray ba = text.toLocal8Bit();
		const char *c_str2 = ba.data();
		strcpy(gui_resp.u.app.info_msg, c_str2);
		gui_resp.u.app.info_int = 1;
	} else if (!result) {
		gui_resp.u.app.info_int = 0;
	}

	obj->write_to_socket(&gui_resp);
}

void MainWindow::showIntInputPopup(gui_test_info_msg_t *app_cmd)
{
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_INT_INPUT_POPUP;

	int testjig_id = 0;
	QString popupMsg;
	int result = QDialog::Accepted;
	QInputDialog TestJigIDPopup;

	popupMsg.append(app_cmd->info_msg);

	TestJigIDPopup.setWindowTitle(tr(app_cmd->popup_title));
	TestJigIDPopup.setLabelText(popupMsg);
	TestJigIDPopup.setOkButtonText(tr("Continue"));
	TestJigIDPopup.setInputMode(QInputDialog::IntInput);
	TestJigIDPopup.setIntMaximum(9999);
	TestJigIDPopup.setIntMinimum(999);

	do {
		result = TestJigIDPopup.exec();
		testjig_id = TestJigIDPopup.intValue();
		TestJigIDPopup.setLabelText(tr("Invalid TestJig ID!\n\nEnter a unique TestJig ID for the current setup [4 digits]:"));
	} while (result == QDialog::Accepted && testjig_id < 999 && testjig_id > 9999);

	if (testjig_id > 999 && testjig_id < 9999)
	{
		g_testjig_id = testjig_id;
		gui_resp.u.app.info_int = g_testjig_id;
	}

	obj->write_to_socket(&gui_resp);
}

void MainWindow::showProgressBar(gui_test_info_msg_t *app_cmd) {
	progressBar = new QProgressDialog(this);
	progressBar->setWindowTitle(app_cmd->info_msg);
	progressBar->setRange(0, 100);
	progressBar->setCancelButton(nullptr);
	progressBar->setWindowModality(Qt::WindowModal);
	progressBar->setMinimumWidth(strlen(app_cmd->info_msg)*10);
}

void MainWindow::updateProgressBar(gui_test_info_msg_t *app_cmd) {
	progressBar->setValue(app_cmd->info_int);
}

void MainWindow::endProgressBar(void) {
	progressBar->setValue(100);
}

void MainWindow::killProgressBar(void) {
	delete progressBar;
}

void MainWindow::updateHWRevision(const char *hw_rev)
{
    QLabel *pLabel = findChild<QLabel *>("lb_hw_rev");
    pLabel->setText(hw_rev);
}

void MainWindow::updatePCBANumber(const char *pcba_str)
{
    QLabel *pLabel = findChild<QLabel *>("lb_pcba_number");
    pLabel->setText(pcba_str);
}

void MainWindow::updateTestRemarks(const char *remarks)
{
    QLabel *pLabel = findChild<QLabel *>("lb_remark");
    pLabel->setText(remarks);
}

void MainWindow::updateExecutionTime(const char *exe_time)
{
    QLabel *pLabel = findChild<QLabel *>("lb_exe_time");
    pLabel->setText(exe_time);
}

void MainWindow::updateFinalResult(int result)
{
	QLabel *pLabel = findChild<QLabel *>("lb_final_res");

	if (result) {
		pLabel->setStyleSheet("QLabel {"FIELD_BORDER_RADIUS" "TEST_PASSED_COLOR"}");
		pLabel->setText("PASS");
	} else {
		pLabel->setStyleSheet("QLabel {"FIELD_BORDER_RADIUS" "TEST_FAILED_COLOR"}");
		pLabel->setText("FAIL");
	}
}

void MainWindow::updateApplication(gui_test_cmd_t *pcmd)
{
    QLabel *pLabel;
    gui_test_info_msg_t *app_cmd = &(pcmd->u.app);

    //qDebug() << "App ID = " << app_cmd->info_id;  //ANKZ

    switch (app_cmd->info_id)
    {
    case RESET_GUI:
        init_all_widgets();
        break;

    case UPDATE_GUI_ON_APP_INIT:
        updateOnHostAppInit(app_cmd);
        break;

    case SHOW_MAIN_MENU_DIALOG:
        showMainMenuDialog();
        break;

    case SHOW_MAIN_CONFIG_DIALOG:
        showTestConfigDialog(app_cmd);
        break;

    case SHOW_MSG_WITH_YES_OR_NO_POPUP:
        showMsgWithYesNoPopup(app_cmd);
        break;

    case SHOW_PROGRESS_BAR_POPUP:
        showProgressBar(app_cmd);
        break;

    case UPDATE_PROGRESS_BAR_POPUP:
        updateProgressBar(app_cmd);
        break;

    case END_PROGRESS_BAR_POPUP:
        endProgressBar();
        break;

    case KILL_PROGRESS_BAR_POPUP:
        killProgressBar();
        break;

    case SHOW_TEXT_INPUT_POPUP:
		showTextInputPopup(app_cmd);
        break;

	case SHOW_INT_INPUT_POPUP:
		showIntInputPopup(app_cmd);
        break;

    case BARCODE_SCANNED_BY_CLI_APP:
	closeMainMenuDialog();
	break;

    case SHOW_BOARD_ID:
        updatePCBANumber(app_cmd->info_msg);
        break;

    case SHOW_HW_REV:
        updateHWRevision(app_cmd->info_msg);
        break;

    case SHOW_USER_INFO:
        updateUserInfo(app_cmd->info_msg, app_cmd->user_attention);
        break;

    case SHOW_USER_STATUS:
        updateUserStatus(app_cmd->info_msg);
        break;

    case SHOW_REMARKS:
        updateTestRemarks(app_cmd->info_msg);
        break;

    case SHOW_EXE_TIME:
        updateExecutionTime(app_cmd->info_msg);
        break;

    case SHOW_FINAL_RESULT:
        updateFinalResult(app_cmd->info_int);
        break;

    default:
        //qDebug("WARNING: Unknown ID %d\n", app_cmd->info_id);
        break;
    }
}

void MainWindow::socket_connected()
{
    is_socket_connected = true;
}

void MainWindow::socket_disconnected()
{
    is_socket_connected = false;
    qDebug() << "GUI Socket Disconnected!\n";
}

void MainWindow::read_app_socket()
{
    char *buff = (char *)test_cmd;
    int count, rcvd_count;

	if(is_ubuntu_16_04 == TRUE)
	{
    	rcvd_count = in.readRawData(buff, sizeof(gui_test_cmd_t) * MAX_CMD_COUNT);
	} 
	else 
	{
		rcvd_count = tcpSocket->read(buff, sizeof(gui_test_cmd_t) * MAX_CMD_COUNT);
	}
    rcvd_count /= sizeof(gui_test_cmd_t);
    //qDebug() << "count = " << rcvd_count;

    for (count = 0; count < rcvd_count; count++)
    {
        //qDebug() << "Test CMD Type = " << test_cmd[count].cmd_type;
        if (test_cmd[count].cmd_type == TEST_CMD_STATUS)
        {
            updateTestStatus(&test_cmd[count]);
        }
        else if (test_cmd[count].cmd_type == TEST_CMD_APPLICATION)
        {
            updateApplication(&test_cmd[count]);
        }
        memset(&test_cmd[count], 0, sizeof(gui_test_cmd_t));
    }

	#if 0	//c - added
		qDebug("rcvd_count = %d \r\n", rcvd_count);

		qDebug("test_cmd[0] = %c \r\n", test_cmd[0]);
		qDebug("test_cmd[1] = %c \r\n", test_cmd[1]);
		qDebug("test_cmd[2] = %c \r\n", test_cmd[2]);
		qDebug("test_cmd[3] = %c \r\n", test_cmd[3]);
		qDebug("test_cmd[4] = %c \r\n", test_cmd[4]);
	#endif
}

int MainWindow::write_to_socket(gui_test_cmd_t *test_cmd)
{
	//if (is_socket_connected){
		//ret_val = tcpSocket->write((const char *)test_cmd, (int)sizeof(gui_test_cmd_t));
		//ret_val = in.writeRawData((const char *)test_cmd, (int)sizeof(gui_test_cmd_t));

    if (is_socket_connected)
	{
		if(is_ubuntu_16_04 == TRUE){
			return in.writeRawData((const char *)test_cmd, (int)sizeof(gui_test_cmd_t));
		} else {
			return tcpSocket->write((const char *)test_cmd, (int)sizeof(gui_test_cmd_t));
		}
	}
    else
        return -1;
}

int MainWindow::OpenConnection()
{
    is_socket_connected = false;
    //tcpSocket->connectToHost(APP_SOCKET_IP, 10000, QIODevice::ReadWrite); // ANKZ
	tcpSocket->connectToHost(APP_SOCKET_IP, APP_SOCKET_PORT, QIODevice::ReadWrite);
    in.setDevice(tcpSocket);
    connect(this->tcpSocket, SIGNAL(connected()), this, SLOT(socket_connected()));
    connect(this->tcpSocket, SIGNAL(disconnected()), this, SLOT(socket_disconnected()));
    connect(this->tcpSocket, &QIODevice::readyRead, this, &MainWindow::read_app_socket);

	if(system("lsb_release -d |grep -aie \"16.04\"") == 0){
		is_ubuntu_16_04 = TRUE;
	}else{
		is_ubuntu_16_04 = FALSE;
	}

    return 0;
}

MainMenuDialog::MainMenuDialog(QWidget *parent): QDialog(parent) {
	setWindowTitle("TestJig Main Menu");
	setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::CustomizeWindowHint);

	createMainMenu();
	createOtherWidgets();
	createLayout();
	createConnections();
}

void MainMenuDialog::createMainMenu() {
	QFont menu_button_font;
	menu_button_font.setFamily(QString::fromUtf8("Times"));
	menu_button_font.setPointSize(18);
	menu_button_font.setBold(true);
	menu_button_font.setWeight(50);

	for (int menu_button = MAIN_MENU_START_TEST; menu_button < MAIN_MENU_MAX_BUTTONS; menu_button++) {
		menuOptionButton[menu_button] = new QPushButton(tr(main_menu_items_str[menu_button]));
		menuOptionButton[menu_button]->setFont(menu_button_font);
		menuOptionButton[menu_button]->setFocusPolicy(Qt::TabFocus);
		menuOptionButton[menu_button]->setFlat(false);
	}
}

void MainMenuDialog::createOtherWidgets() {
}

void MainMenuDialog::createLayout() {
	QVBoxLayout *mainMenuButtonsLayout = new QVBoxLayout;
	for (int menu_button = MAIN_MENU_START_TEST; menu_button < MAIN_MENU_MAX_BUTTONS; menu_button++) {
		mainMenuButtonsLayout->addWidget(menuOptionButton[menu_button]);
	}

	viewBox = new QGroupBox(tr("Main Menu"));
	viewBox->setLayout(mainMenuButtonsLayout);

	QVBoxLayout* mainLayout = new QVBoxLayout;
	mainLayout->addWidget(viewBox);

	setLayout(mainLayout);

        QRect screenGeometry = QApplication::screens()[0]->geometry();
        dialogPosX = (screenGeometry.width() - viewBox->width()) / 2;
        dialogPosY = (screenGeometry.height() - viewBox->height()) / 2;
        this->move(dialogPosX, dialogPosY);
}

void MainMenuDialog::createConnections(){
	QObject::connect(menuOptionButton[MAIN_MENU_START_TEST], SIGNAL(clicked()), this, SLOT(startTestOptionClicked()));
	QObject::connect(menuOptionButton[MAIN_MENU_TEST_CONFIG], SIGNAL(clicked()), this, SLOT(showTestConfigOptionClicked()));
	QObject::connect(menuOptionButton[MAIN_MENU_SHOW_DATABASE], SIGNAL(clicked()), this, SLOT(showDataBaseOptionClicked()));
	QObject::connect(menuOptionButton[MAIN_MENU_COPY_DATABASE], SIGNAL(clicked()), this, SLOT(copyDataBaseOptionClicked()));
	QObject::connect(menuOptionButton[MAIN_MENU_DELETE_DATABASE], SIGNAL(clicked()), this, SLOT(deleteDataBaseOptionClicked()));
	QObject::connect(menuOptionButton[MAIN_MENU_EXIT_APP], SIGNAL(clicked()), this, SLOT(closeApplication()));
}

void MainMenuDialog::startTestOptionClicked() {
	main_menu_item_selected = MAIN_MENU_START_TEST;
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_MENU_DIALOG;
	gui_resp.u.app.info_int = main_menu_item_selected + 1;
	obj->write_to_socket(&gui_resp);
	delete this;
}

void MainMenuDialog::showTestConfigOptionClicked() {
	main_menu_item_selected = MAIN_MENU_TEST_CONFIG;
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_MENU_DIALOG;
	gui_resp.u.app.info_int = main_menu_item_selected + 1;
	obj->write_to_socket(&gui_resp);
	delete this;
}

void MainMenuDialog::showDataBaseOptionClicked() {
	main_menu_item_selected = MAIN_MENU_SHOW_DATABASE;
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_MENU_DIALOG;
	gui_resp.u.app.info_int = main_menu_item_selected + 1;
	obj->write_to_socket(&gui_resp);
	delete this;
}

void MainMenuDialog::copyDataBaseOptionClicked() {
	main_menu_item_selected = MAIN_MENU_COPY_DATABASE;
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_MENU_DIALOG;
	gui_resp.u.app.info_int = main_menu_item_selected + 1;
	obj->write_to_socket(&gui_resp);
	delete this;
}

void MainMenuDialog::deleteDataBaseOptionClicked() {
	main_menu_item_selected = MAIN_MENU_DELETE_DATABASE;
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_MENU_DIALOG;
	gui_resp.u.app.info_int = main_menu_item_selected + 1;
	obj->write_to_socket(&gui_resp);
	delete this;
}

void MainMenuDialog::closeApplication() {
	QApplication::quit();
}

MainConfigDialog::MainConfigDialog(QWidget *parent): QDialog(parent)	
{
	setWindowTitle("TestJig Configurations");

	createListWidget();
	createOtherWidgets();
	createLayout();
	createConnections();
}

#if 1	//c- proven_1_safe
void MainConfigDialog::createListWidget()
{
	mainConfigWidget = new QListWidget;
	functTestConfigWidget = new QListWidget;
	QStringList strList1;
	QStringList strList2;

	for (int config_item = MAIN_CONFIG_I_AND_V_TEST; config_item < MAIN_CONFIG_MAX_ITEMS; config_item++) 
	{
		strList1 << main_config_items_str[config_item];
	}

	mainConfigWidget->addItems(strList1);

	for (int items = 0; items < MAX_TEST_ID; items++) 
	{
		strList2 << test_menu[items];
	}

	functTestConfigWidget->addItems(strList2);

	QListWidgetItem* item = 0;
	int item_value = 0;
	for(int i = 0; i < mainConfigWidget->count(); i++)
	{
		if (i == MAIN_CONFIG_I_AND_V_TEST) 
		{
			item_value = g_config_items_value[MAIN_CONFIG_I_AND_V_TEST];
		}
		#if TO_REMOVE_FLASHING_N_OTHER
			else if (i == MAIN_CONFIG_TEST_FW_FLASH)
			{
				item_value = g_config_items_value[MAIN_CONFIG_TEST_FW_FLASH];
			} 
			else if (i == MAIN_CONFIG_PROD_FW_FLASH)
			{
				item_value = g_config_items_value[MAIN_CONFIG_PROD_FW_FLASH];
			} 
		#endif
		else if (i == MAIN_CONFIG_FUNCT_TEST) 
		{
			item_value = g_config_items_value[MAIN_CONFIG_FUNCT_TEST];
		}

		item = mainConfigWidget->item(i);
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);

		if (item_value == 'y' || item_value == 'Y') 
		{
			item->setCheckState(Qt::Checked);
		} 
		else 
		{
			item->setCheckState(Qt::Unchecked);
		}
	}

	bool check_all = false;
	for(int i = 0; i < functTestConfigWidget->count(); i++)
	{
		item = functTestConfigWidget->item(i);
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(Qt::Unchecked);

		if (g_config_items_value[MAIN_CONFIG_MAX_ITEMS + i] == 1) 
		{
			item->setCheckState(Qt::Checked);
			if (i == 0) 
			{
				check_all = true;
			}
		} 
		else if (g_config_items_value[MAIN_CONFIG_MAX_ITEMS + i] == -1) 
		{
			if (check_all) 
			{
				item->setCheckState(Qt::Checked);
			} 
			else 
			{
				item->setCheckState(Qt::Unchecked);
			}
		}

		if (g_config_items_value[MAIN_CONFIG_FUNCT_TEST] != 'y' && g_config_items_value[MAIN_CONFIG_FUNCT_TEST] != 'Y') 
		{
			item->setHidden(true);
		}
	}

	#if 0//1	//c - added
	{
		qDebug("\n\r 2nd_start");
		qDebug("g_config_items_value[0]/Imp_n_Volt_Test				= %d \r\n", g_config_items_value[0]);
		qDebug("g_config_items_value[1]/Func_Test 					= %d \r\n", g_config_items_value[1]);
		qDebug("g_config_items_value[2]/All_Test					= %d \r\n", g_config_items_value[2]);
		qDebug("g_config_items_value[3]/GREEN_LED_TEST				= %d \r\n", g_config_items_value[3]);
		qDebug("g_config_items_value[4]/RED_LED_TEST				= %d \r\n", g_config_items_value[4]);
		qDebug("g_config_items_value[5]/ECHO_BG22_TEST				= %d \r\n", g_config_items_value[5]);
		qDebug("g_config_items_value[6]/BT_START_MG26_TEST    		= %d \r\n", g_config_items_value[6]);
		qDebug("g_config_items_value[7]/BT_STOP_MG26_TEST			= %d \r\n", g_config_items_value[7]);
		qDebug("g_config_items_value[8]/PIR_MOTION_LOG_START_TEST	= %d \r\n", g_config_items_value[8]);
		qDebug("g_config_items_value[9]/PIR_MOTION_LOG_STOP_TEST	= %d \r\n", g_config_items_value[9]);
		qDebug("g_config_items_value[10]/PIR_START_TEST 			= %d \r\n", g_config_items_value[10]);
		qDebug("2nd_end \n\r");
	}
	#endif
}
#endif

void MainConfigDialog::createOtherWidgets(){
	viewBox = new QGroupBox(tr("Main Configurations"));
	buttonBoxMain = new QDialogButtonBox;
	saveButton = buttonBoxMain->addButton(QDialogButtonBox::Save);
	closeButton = buttonBoxMain->addButton(QDialogButtonBox::Close);

	buttonBoxSelection = new QDialogButtonBox;
	selectAllMainButton = buttonBoxSelection->addButton(tr("Select All"), QDialogButtonBox::ActionRole);
	selectNoneMainButton = buttonBoxSelection->addButton(tr("Select None"), QDialogButtonBox::ActionRole);

	podrainButton = new QPushButton(tr("ASSEMBLY"));
	notPodrainButton = new QPushButton(tr("OUTOF-ASSEMBLY"));
}

void MainConfigDialog::createLayout(){
	horizontalGroupBox = new QGroupBox(tr("Functional Test Config"));
	QHBoxLayout *functTestButtonsLayout = new QHBoxLayout;
	functTestButtonsLayout->addWidget(podrainButton);
	functTestButtonsLayout->addWidget(notPodrainButton);
	horizontalGroupBox->setLayout(functTestButtonsLayout);

	QVBoxLayout* outerLayout = new QVBoxLayout;
	mainConfigWidget->setFixedSize(400, 100);
	outerLayout->addWidget(mainConfigWidget);
	QVBoxLayout* innerLayout = new QVBoxLayout;
	innerLayout->addWidget(horizontalGroupBox);
	innerLayout->addWidget(functTestConfigWidget);
	outerLayout->addLayout(innerLayout);
	viewBox->setLayout(outerLayout);

	QHBoxLayout* horizontalLayout1 = new QHBoxLayout;
	horizontalLayout1->addWidget(buttonBoxMain);
	QHBoxLayout* horizontalLayout2 = new QHBoxLayout;
	horizontalLayout2->addWidget(buttonBoxSelection);

	QVBoxLayout* mainLayout = new QVBoxLayout;
	mainLayout->addLayout(horizontalLayout2);
	mainLayout->addWidget(viewBox);
	mainLayout->addLayout(horizontalLayout1);

	setLayout(mainLayout);

        QRect screenGeometry = QApplication::screens()[0]->geometry();
        dialogPosX = (screenGeometry.width() - viewBox->width()) / 2;
        dialogPosY = (screenGeometry.height() - viewBox->height()) / 2;

	QListWidgetItem* item = functTestConfigWidget->item(0);
	if (item -> isHidden()) {
		horizontalGroupBox->setVisible(false);
		functTestConfigWidget->setVisible(false);
		this->resize(400, 100);
	        this->move(dialogPosX, dialogPosY);
	} else {
		this->resize(400, 800);
	        this->move(dialogPosX, 0);
	}
}

void MainConfigDialog::createConnections(){
	QObject::connect(mainConfigWidget, SIGNAL(itemChanged(QListWidgetItem*)),
		     this, SLOT(checkMainItemSelection(QListWidgetItem*)));
	QObject::connect(functTestConfigWidget, SIGNAL(itemChanged(QListWidgetItem*)),
		     this, SLOT(checkFunctTestItemSelection(QListWidgetItem*)));
	QObject::connect(selectAllMainButton, SIGNAL(clicked()), this, SLOT(selectAllMainItems()));
	QObject::connect(selectNoneMainButton, SIGNAL(clicked()), this, SLOT(selectNoMainItems()));
	QObject::connect(podrainButton, SIGNAL(clicked()), this, SLOT(selectPodrainItems()));
	QObject::connect(notPodrainButton, SIGNAL(clicked()), this, SLOT(selectNotPodrainItems()));
	QObject::connect(saveButton, SIGNAL(clicked()), this, SLOT(save()));
	QObject::connect(closeButton, SIGNAL(clicked()), this, SLOT(closeDialog()));
}

void MainConfigDialog::selectAllMainItems()
{
	QListWidgetItem* item = 0;
	for(int i = 0; i < mainConfigWidget->count(); i++)
	{
		item = mainConfigWidget->item(i);
		item->setCheckState(Qt::Checked);
	}
}

void MainConfigDialog::selectNoMainItems()
{
	QListWidgetItem* item = 0;
	for(int i = 0; i < mainConfigWidget->count(); i++)
	{
		item = mainConfigWidget->item(i);
		item->setCheckState(Qt::Unchecked);
	}
}

void MainConfigDialog::selectPodrainItems(){
	QListWidgetItem* item = 0;
	for(int i = 0; i < functTestConfigWidget->count(); i++)
	{
		item = functTestConfigWidget->item(i);
		if (item -> isHidden())
			break;

		if (i == TEST_ID_RED_LED_TEST
			|| i == TEST_ID_ECHO_BG22_TEST
			|| i == TEST_ID_BT_START_MG26_TEST
			|| i == TEST_ID_PIR_MOTION_LOG_STOP_TEST
			|| i == TEST_ID_VBATT_SNS_HW_REV_DIS_TEST) {
			item->setCheckState(Qt::Checked);
		} else {
			item->setCheckState(Qt::Unchecked);
		}
	}
}

void MainConfigDialog::selectNotPodrainItems(){
	QListWidgetItem* item = 0;
	for(int i = 0; i < functTestConfigWidget->count(); i++){
		item = functTestConfigWidget->item(i);
		if (item -> isHidden())
			break;

		if (i == TEST_ID_GREEN_LED_TEST
			|| i == TEST_ID_BT_STOP_MG26_TEST
			|| i == TEST_ID_PIR_MOTION_LOG_START_TEST
			|| i == TEST_ID_PIR_START_TEST
			|| i == TEST_ID_PIR_STOP_TEST
			|| i == TEST_ID_VBATT_SNS_HW_REV_EN_TEST
			|| i == TEST_ID_ETHERNET_TEST
			|| i == TEST_ID_FLASH_TEST
			|| i == TEST_ID_BT_START_BG22_TEST
			|| i == TEST_ID_BG22_RESET_TEST
			|| i == TEST_ID_BG22_FW_DOWNLOAD_SIGNAL_TEST
			|| i == TEST_ID_BG22_SLEEP_TEST
			|| i == TEST_ID_BG22_SLEEP_WAKEUP_TEST
			//c || i == TEST_ID_GPIO_MODULES_TEST
			|| i == TEST_ID_BG22_RF_DIS_TEST
			|| i == TEST_ID_RESERVED_1_TEST) {
			item->setCheckState(Qt::Checked);
		} else {
			item->setCheckState(Qt::Unchecked);
		}
	}
}

void MainConfigDialog::checkMainItemSelection(QListWidgetItem *item){
	if(item->checkState() == Qt::Checked)
		item->setBackgroundColor(QColor("#ffffb2"));
	else
		item->setBackgroundColor(QColor("#ffffff"));

	QString itemName = item->text();
	const char *itemNameStr = itemName.toLocal8Bit().constData();
	if (!strcmp(itemNameStr, "Do Functional Testing for all DUTs")) {
		if(item->checkState() == Qt::Checked) {
			for(int i = 0; i < functTestConfigWidget->count(); i++){
				item = functTestConfigWidget->item(i);
				item->setHidden(false);
			}
			horizontalGroupBox->setVisible(true);
			functTestConfigWidget->setVisible(true);
			this -> resize(400, 800);
		        this->move(dialogPosX, 0);
		} else if(item->checkState() == Qt::Unchecked) {
			funct_testing_dialog_open = false;
			for(int i = 0; i < functTestConfigWidget->count(); i++){
				item = functTestConfigWidget->item(i);
				item->setHidden(true);
			}
			horizontalGroupBox->setVisible(false);
			functTestConfigWidget->setVisible(false);
			mainConfigWidget->setFixedSize(400, 100);
			this -> resize(400, 100);
		        this->move(dialogPosX, dialogPosY);
		}
	}
}

void MainConfigDialog::checkFunctTestItemSelection(QListWidgetItem *item){
	if(item->checkState() == Qt::Checked)
		item->setBackgroundColor(QColor("#ffffb2"));
	else
		item->setBackgroundColor(QColor("#ffffff"));

	QString itemName = item->text();
	const char *itemNameStr = itemName.toLocal8Bit().constData();
	if (!strcmp(itemNameStr, test_menu[0])) {
		if(item->checkState() == Qt::Checked) {
			//is_all_functional_tests_checked = TRUE;
			QListWidgetItem* items = 0;
			for(int i = 0; i < functTestConfigWidget->count(); i++){
				items = functTestConfigWidget->item(i);
				items->setCheckState(Qt::Checked);
			}
		} else if(item->checkState() == Qt::Unchecked) {
			//is_all_functional_tests_checked = FALSE;
			QListWidgetItem* items = 0;
			for(int i = 0; i < functTestConfigWidget->count(); i++){
				items = functTestConfigWidget->item(i);
				items->setCheckState(Qt::Unchecked);
			}
		}
	}else{
		QListWidgetItem* items = 0;
		items = functTestConfigWidget->item(0);
		if(items->checkState() == Qt::Checked){
			if(item->checkState() == Qt::Unchecked) {
				item->setCheckState(Qt::Checked);
			}	
		}
		/*
		if(is_all_functional_tests_checked == TRUE){
			if(item->checkState() == Qt::Unchecked) {
				item->setCheckState(Qt::Checked);
			}
		}*/
	}
}

#if 1	//c - proven_1
void MainConfigDialog::save()
{
	QListWidgetItem* item = 0;

	// 2026.11.30 var_Imp_n_Volt 	= -1;
	//var_Func	 	= -1;
	//var_AllTest 	= -1;


	memset(g_config_items_value, '0', sizeof(g_config_items_value));
	for(int i = 0; i < mainConfigWidget->count(); i++)
	{
		item = mainConfigWidget->item(i);
		if(item->checkState() == Qt::Checked) 
		{
			if (i == MAIN_CONFIG_I_AND_V_TEST) 
			{
				g_config_items_value[MAIN_CONFIG_I_AND_V_TEST] = 'y';	//1;	//c 26.11 'y';
				var_Imp_n_Volt = 1;
				//my_shared_var = 1;
			} 
			else if (i == MAIN_CONFIG_FUNCT_TEST) 
			{
				g_config_items_value[MAIN_CONFIG_FUNCT_TEST] = 'y';	//1;	//c 26.11 'y';
				var_Func = 1;
			} 
		} 
		else if (item->checkState() == Qt::Unchecked) 
		{
			if (i == MAIN_CONFIG_I_AND_V_TEST) 
			{
				g_config_items_value[MAIN_CONFIG_I_AND_V_TEST] = 'n';	//-1;	//c 26.11 'n';
				var_Imp_n_Volt = 0;
			} 
			else if (i == MAIN_CONFIG_FUNCT_TEST) 
			{
				g_config_items_value[MAIN_CONFIG_FUNCT_TEST] = 'n';	//-1;	//c 26.11 'n';
				var_Func = 0;
			}
		}
	}

	for(int i = 0; i < functTestConfigWidget->count(); i++)
	{
		item = functTestConfigWidget->item(i);
		if(item->checkState() == Qt::Checked) 
		{
			g_config_items_value[MAIN_CONFIG_MAX_ITEMS + i] = 1;
		} 
		else if (item->checkState() == Qt::Unchecked) 
		{
			g_config_items_value[MAIN_CONFIG_MAX_ITEMS + i] = -1;
		}
	}

	#if 0	//c - added
	{
		qDebug("\n\r 1st_start");
		qDebug("g_config_items_value[0]/Imp_n_Volt_Test				= %d \r\n", g_config_items_value[0]);
		qDebug("g_config_items_value[1]/Func_Test 					= %d \r\n", g_config_items_value[1]);
		qDebug("g_config_items_value[2]/All_Test					= %d \r\n", g_config_items_value[2]);
		qDebug("g_config_items_value[3]/GREEN_LED_TEST				= %d \r\n", g_config_items_value[3]);
		qDebug("g_config_items_value[4]/RED_LED_TEST				= %d \r\n", g_config_items_value[4]);
		qDebug("g_config_items_value[5]/ECHO_BG22_TEST				= %d \r\n", g_config_items_value[5]);
		qDebug("g_config_items_value[6]/BT_START_MG26_TEST    		= %d \r\n", g_config_items_value[6]);
		qDebug("g_config_items_value[7]/BT_STOP_MG26_TEST			= %d \r\n", g_config_items_value[7]);
		qDebug("g_config_items_value[8]/PIR_MOTION_LOG_START_TEST	= %d \r\n", g_config_items_value[8]);
		qDebug("g_config_items_value[9]/PIR_MOTION_LOG_STOP_TEST	= %d \r\n", g_config_items_value[9]);
		qDebug("g_config_items_value[10]/PIR_START_TEST 			= %d \r\n", g_config_items_value[10]);
		qDebug("1st_end \n\r");
	}
	#endif

	

	memset((void *)&gui_resp, '\0', sizeof(gui_resp));

	//my_info_msg
	gui_resp.u.app.my_info_msg[0] = 0x30;
	gui_resp.u.app.my_info_msg[1] = var_Imp_n_Volt;
	gui_resp.u.app.my_info_msg[2] = var_Func;

	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_CONFIG_DIALOG;
	gui_resp.u.app.info_int = 1;
	strncpy(gui_resp.u.app.info_msg, g_config_items_value, MAIN_CONFIG_MAX_ITEMS + MAX_TEST_ID);
	obj->write_to_socket(&gui_resp);

	delete this;
}
#endif

void MainConfigDialog::closeDialog(){
	memset((void *)&gui_resp, '\0', sizeof(gui_resp));
	gui_resp.u.app.info_id = RESPONSE_OF_MAIN_CONFIG_DIALOG;
	gui_resp.u.app.info_int = 0;
	obj->write_to_socket(&gui_resp);

	delete this;
}
