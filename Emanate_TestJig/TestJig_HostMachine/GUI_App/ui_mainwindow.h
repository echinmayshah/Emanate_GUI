/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 5.12.6
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QWidget>
#include <QtWidgets/QScrollArea>

#include <stdlib.h>

#include "gui_interface.h"
#include "mainwindow.h"

#define TEST_INFO_FIELD_COLOR			"background-color : rgb(170, 174, 255);"
#define TEST_INFO_FIELD_BLINK_COLOR		"background-color : rgb(255, 169, 0);"
#define TEST_ENABLED_COLOR			"background-color : rgb(181, 181, 181);"
#define TEST_DISABLED_COLOR			"background-color : rgb(58, 58, 58);"
#define TEST_STARTED_COLOR			"background-color : yellow;"
#define TEST_PASSED_COLOR			"background-color : green;"
#define TEST_FAILED_COLOR			"background-color : red;"
#define FIELD_BORDER_RADIUS			"border-radius: 10px;"

QT_BEGIN_NAMESPACE

class Ui_MainWindow {
public:
	QWidget *centralWidget;
	QWidget *testConfigWidget;
	QGridLayout *gridLayout;
	QToolBar *mainToolBar;
	QLabel *label_1;
	QLabel *label_2;

	QFrame *line_1;
	QFrame *line_2;
	QFrame *line_3;
	QFrame *line_4;
	QFrame *line_5;
	QLabel *lb_ro_brd_info;
	QLabel *lb_ro_usr_action;
	QLabel *lb_user_info;
	QLabel *lb_ro_pcba_info;
	QLabel *lb_pcba_number;
	QLabel *lb_hw_rev_str;
	QLabel *lb_hw_rev;
	QLabel *lb_usr_status;
	QLabel *lb_user_status;
	QLabel *lb_exe_time;
	QLabel *lb_exe_time_str;
	QLabel *g_lb_test_results[SQL_DB_TEST_RESULTS_COUNT];

	QLabel *lb_final_res;
	QLabel *la_final_res;
	QLabel *lb_remark_str;
	QLabel *lb_remark;
	QPushButton *pushButton;

	void setupUi(QMainWindow *MainWindow)
	{
		QFont heading1;
		heading1.setFamily(QString::fromUtf8("FreeSans"));
		heading1.setPointSize(30);
		heading1.setBold(true);
		heading1.setItalic(false);
		heading1.setWeight(75);

		QFont heading2;
		heading2.setFamily(QString::fromUtf8("Times"));
		heading2.setPointSize(18);
		heading2.setBold(true);
		heading2.setItalic(false);
		heading2.setWeight(75);

		QFont test_results_field_font;
		test_results_field_font.setFamily(QString::fromUtf8("FreeSans"));
		test_results_field_font.setPointSize(16);
		test_results_field_font.setBold(false);
		test_results_field_font.setWeight(50);

		QFont button_font;
		button_font.setFamily(QString::fromUtf8("FreeSans"));
		button_font.setPointSize(16);
		button_font.setBold(true);
		button_font.setWeight(75);

		if (MainWindow->objectName().isEmpty())
			MainWindow->setObjectName(QString::fromUtf8("MainWindow"));

		MainWindow->setWindowModality(Qt::ApplicationModal);
		MainWindow->resize(967, 591);
		MainWindow->setMouseTracking(false);
		MainWindow->setFocusPolicy(Qt::NoFocus);
		MainWindow->setWindowOpacity(1.000000000000000);
		MainWindow->setAutoFillBackground(false);
		MainWindow->setDocumentMode(false);
		MainWindow->setTabShape(QTabWidget::Rounded);

		QIcon icon;
		icon.addFile(QString::fromUtf8("./Logo.png"), QSize(), QIcon::Normal, QIcon::Off);
		MainWindow->setWindowIcon(icon);

		centralWidget = new QWidget(MainWindow);
		centralWidget->setObjectName(QString::fromUtf8("centralWidget"));

		gridLayout = new QGridLayout(centralWidget);
		gridLayout->setSpacing(6);
		gridLayout->setContentsMargins(11, 11, 11, 11);
		gridLayout->setObjectName(QString::fromUtf8("gridLayout"));

		label_1 = new QLabel(centralWidget);
		label_1->setObjectName(QString::fromUtf8("label_1"));
		label_1->setFont(heading1);
		label_1->setFrameShape(QFrame::NoFrame);
		label_1->setFrameShadow(QFrame::Sunken);

		gridLayout->addWidget(label_1, 0, 0, 1, 1);

		label_2 = new QLabel(centralWidget);
		label_2->setObjectName(QString::fromUtf8("label_2"));
		label_2->setFont(heading1);
		label_2->setFrameShape(QFrame::NoFrame);
		label_2->setFrameShadow(QFrame::Sunken);
		label_2->setAlignment(Qt::AlignHCenter|Qt::AlignTop);

		gridLayout->addWidget(label_2, 0, 0, 1, 7);

//		START OF INTERNAL FRAME
		line_1 = new QFrame(centralWidget);
		line_1->setObjectName(QString::fromUtf8("line_1"));
		line_1->setFrameShape(QFrame::HLine);
		line_1->setFrameShadow(QFrame::Sunken);

		gridLayout->addWidget(line_1, 1, 0, 1, 8);
		line_2 = new QFrame(centralWidget);
		line_2->setObjectName(QString::fromUtf8("line_2"));
		line_2->setFrameShape(QFrame::VLine);
		line_2->setFrameShadow(QFrame::Sunken);

		gridLayout->addWidget(line_2, 2, 0, 12, 1);

		line_3 = new QFrame(centralWidget);
		line_3->setObjectName(QString::fromUtf8("line_3"));
		line_3->setFrameShape(QFrame::HLine);
		line_3->setFrameShadow(QFrame::Sunken);

		gridLayout->addWidget(line_3, 14, 0, 1, 8);

		line_4 = new QFrame(centralWidget);
		line_4->setObjectName(QString::fromUtf8("line_4"));
		line_4->setFrameShape(QFrame::VLine);
		line_4->setFrameShadow(QFrame::Sunken);

		gridLayout->addWidget(line_4, 2, 7, 12, 1);

		line_5 = new QFrame(centralWidget);
		line_5->setObjectName(QString::fromUtf8("line_5"));
		line_5->setFrameShape(QFrame::VLine);
		line_5->setFrameShadow(QFrame::Sunken);

		gridLayout->addWidget(line_5, 5, 6, 6, 1);

//		END OF INTERNAL FRAME

		lb_ro_brd_info = new QLabel(centralWidget);
		lb_ro_brd_info->setObjectName(QString::fromUtf8("lb_ro_brd_info"));
		lb_ro_brd_info->setFont(heading2);
		lb_ro_brd_info->setFrameShape(QFrame::NoFrame);
		lb_ro_brd_info->setFrameShadow(QFrame::Sunken);
		lb_ro_brd_info->setAlignment(Qt::AlignCenter);

		gridLayout->addWidget(lb_ro_brd_info, 2, 2, 1, 2);

		lb_ro_usr_action = new QLabel(centralWidget);
		lb_ro_usr_action->setObjectName(QString::fromUtf8("lb_ro_usr_action"));
		lb_ro_usr_action->setFont(heading2);
		lb_ro_usr_action->setFrameShape(QFrame::NoFrame);
		lb_ro_usr_action->setFrameShadow(QFrame::Sunken);
		lb_ro_usr_action->setAlignment(Qt::AlignCenter);
		lb_ro_usr_action->setWordWrap(true);
		lb_ro_usr_action->setFixedWidth(200);

		gridLayout->addWidget(lb_ro_usr_action, 3, 3, 1, 1);

		lb_user_info = new QLabel(centralWidget);
		lb_user_info->setObjectName(QString::fromUtf8("lb_user_info"));
		lb_user_info->setFont(heading2);
		lb_user_info->setFocusPolicy(Qt::TabFocus);
		lb_user_info->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR""));
		lb_user_info->setFrameShape(QFrame::Panel);
		lb_user_info->setFrameShadow(QFrame::Sunken);
		lb_user_info->setTextFormat(Qt::AutoText);
		lb_user_info->setAlignment(Qt::AlignCenter);
		lb_user_info->setWordWrap(true);

		gridLayout->addWidget(lb_user_info, 3, 4, 1, 3);

		lb_ro_pcba_info = new QLabel(centralWidget);
		lb_ro_pcba_info->setObjectName(QString::fromUtf8("lb_ro_pcba_info"));
		lb_ro_pcba_info->setFont(heading2);
		lb_ro_pcba_info->setFrameShape(QFrame::NoFrame);
		lb_ro_pcba_info->setFrameShadow(QFrame::Sunken);
		lb_ro_pcba_info->setScaledContents(false);
		lb_ro_pcba_info->setAlignment(Qt::AlignCenter);
		lb_ro_pcba_info->setIndent(0);
		lb_ro_pcba_info->setWordWrap(true);
		lb_ro_pcba_info->setFixedWidth(200);

		gridLayout->addWidget(lb_ro_pcba_info, 3, 0, 1, 1);

		lb_pcba_number = new QLabel(centralWidget);
		lb_pcba_number->setObjectName(QString::fromUtf8("lb_pcba_number"));
		QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
		sizePolicy.setHorizontalStretch(0);
		sizePolicy.setVerticalStretch(0);
		sizePolicy.setHeightForWidth(lb_pcba_number->sizePolicy().hasHeightForWidth());
		lb_pcba_number->setSizePolicy(sizePolicy);
		lb_pcba_number->setFont(heading2);
		lb_pcba_number->setFocusPolicy(Qt::TabFocus);
		lb_pcba_number->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR""));
		lb_pcba_number->setFrameShape(QFrame::Panel);
		lb_pcba_number->setFrameShadow(QFrame::Sunken);
		lb_pcba_number->setTextFormat(Qt::AutoText);
		lb_pcba_number->setAlignment(Qt::AlignCenter);

		gridLayout->addWidget(lb_pcba_number, 3, 1, 1, 2);
		
		lb_hw_rev_str = new QLabel(centralWidget);
		lb_hw_rev_str->setObjectName(QString::fromUtf8("lb_hw_rev_str"));
		lb_hw_rev_str->setFont(heading2);
		lb_hw_rev_str->setFrameShape(QFrame::NoFrame);
		lb_hw_rev_str->setFrameShadow(QFrame::Sunken);
		lb_hw_rev_str->setAlignment(Qt::AlignCenter);
		lb_hw_rev_str->setWordWrap(true);
		lb_hw_rev_str->setFixedWidth(200);

		gridLayout->addWidget(lb_hw_rev_str, 4, 0, 1, 1);

		lb_hw_rev = new QLabel(centralWidget);
		lb_hw_rev->setObjectName(QString::fromUtf8("lb_hw_rev"));
		lb_hw_rev->setFont(heading2);
		lb_hw_rev->setFocusPolicy(Qt::TabFocus);
		lb_hw_rev->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR""));
		lb_hw_rev->setFrameShape(QFrame::Panel);
		lb_hw_rev->setFrameShadow(QFrame::Sunken);
		lb_hw_rev->setTextFormat(Qt::AutoText);
		lb_hw_rev->setAlignment(Qt::AlignCenter);
		lb_hw_rev->setWordWrap(true);

		gridLayout->addWidget(lb_hw_rev, 4, 1, 1, 2);

		lb_usr_status = new QLabel(centralWidget);
		lb_usr_status->setObjectName(QString::fromUtf8("lb_usr_status"));
		lb_usr_status->setFont(heading2);
		lb_usr_status->setFrameShape(QFrame::NoFrame);
		lb_usr_status->setFrameShadow(QFrame::Sunken);
		lb_usr_status->setAlignment(Qt::AlignCenter);
		lb_usr_status->setWordWrap(true);
		lb_usr_status->setFixedWidth(200);

		gridLayout->addWidget(lb_usr_status, 4, 3, 1, 1);

		lb_user_status = new QLabel(centralWidget);
		lb_user_status->setObjectName(QString::fromUtf8("lb_user_status"));
		lb_user_status->setFont(heading2);
		lb_user_status->setFocusPolicy(Qt::TabFocus);
		lb_user_status->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_INFO_FIELD_COLOR""));
		lb_user_status->setFrameShape(QFrame::Panel);
		lb_user_status->setFrameShadow(QFrame::Sunken);
		lb_user_status->setTextFormat(Qt::AutoText);
		lb_user_status->setAlignment(Qt::AlignCenter);
		lb_user_status->setWordWrap(true);

		gridLayout->addWidget(lb_user_status, 4, 4, 1, 3);

		lb_exe_time_str = new QLabel(centralWidget);
		lb_exe_time_str->setObjectName(QString::fromUtf8("lb_exe_time_str"));
		lb_exe_time_str->setFont(heading2);
		lb_exe_time_str->setFrameShape(QFrame::NoFrame);
		lb_exe_time_str->setFrameShadow(QFrame::Sunken);
		lb_exe_time_str->setAlignment(Qt::AlignCenter);
		lb_exe_time_str->setWordWrap(true);
		lb_exe_time_str->setFixedWidth(200);

		gridLayout->addWidget(lb_exe_time_str, 5, 6, 1, 1);

		lb_exe_time = new QLabel(centralWidget);
		lb_exe_time->setObjectName(QString::fromUtf8("lb_exe_time"));
		lb_exe_time->setFont(heading2);
		lb_exe_time->setFocusPolicy(Qt::TabFocus);
		lb_exe_time->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_ENABLED_COLOR""));
		lb_exe_time->setFrameShape(QFrame::Panel);
		lb_exe_time->setFrameShadow(QFrame::Sunken);
		lb_exe_time->setTextFormat(Qt::AutoText);
		lb_exe_time->setAlignment(Qt::AlignCenter);
		lb_exe_time->setWordWrap(true);

		gridLayout->addWidget(lb_exe_time, 6, 6, 1, 1);

		for (int test_output_field = IMPEDANCE_TEST; test_output_field < SQL_DB_TEST_RESULTS_COUNT; test_output_field++) 
		{
			g_lb_test_results[test_output_field] = new QLabel(centralWidget);
			g_lb_test_results[test_output_field] -> setObjectName(QString::fromUtf8(g_gui_test_fields_config[test_output_field][GUI_TEST_FIELDS_NAME_ID_INDEX]));
			g_lb_test_results[test_output_field] -> setFont(test_results_field_font);
			g_lb_test_results[test_output_field] -> setFocusPolicy(Qt::TabFocus);
			g_lb_test_results[test_output_field] -> setStyleSheet(QString::fromUtf8(TEST_ENABLED_COLOR));
			g_lb_test_results[test_output_field] -> setFrameShape(QFrame::WinPanel);
			g_lb_test_results[test_output_field] -> setFrameShadow(QFrame::Raised);
			g_lb_test_results[test_output_field] -> setTextFormat(Qt::AutoText);
			g_lb_test_results[test_output_field] -> setAlignment(Qt::AlignCenter);
			g_lb_test_results[test_output_field] -> setWordWrap(true);
			g_lb_test_results[test_output_field] -> setFixedWidth(200);

			gridLayout->addWidget(g_lb_test_results[test_output_field], 
				atoi(g_gui_test_fields_config[test_output_field][GUI_TEST_FIELDS_ROW_VALUE_INDEX]),
				atoi(g_gui_test_fields_config[test_output_field][GUI_TEST_FIELDS_COLUMN_VALUE_INDEX]),
				atoi(g_gui_test_fields_config[test_output_field][GUI_TEST_FIELDS_HEIGHT_INDEX]),
				atoi(g_gui_test_fields_config[test_output_field][GUI_TEST_FIELDS_WIDTH_INDEX]));

		}

		la_final_res = new QLabel(centralWidget);
		la_final_res->setObjectName(QString::fromUtf8("la_final_res"));
		la_final_res->setFont(heading2);
		la_final_res->setFrameShape(QFrame::NoFrame);
		la_final_res->setFrameShadow(QFrame::Sunken);
		la_final_res->setAlignment(Qt::AlignCenter);

		gridLayout->addWidget(la_final_res, 10, 6, 1, 1);
		lb_final_res = new QLabel(centralWidget);
		lb_final_res->setObjectName(QString::fromUtf8("lb_final_res"));
		lb_final_res->setFont(heading1);
		lb_final_res->setFocusPolicy(Qt::TabFocus);
		lb_final_res->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_ENABLED_COLOR""));
		lb_final_res->setFrameShape(QFrame::Panel);
		lb_final_res->setFrameShadow(QFrame::Sunken);
		lb_final_res->setTextFormat(Qt::AutoText);
		lb_final_res->setAlignment(Qt::AlignCenter);
		lb_final_res->setWordWrap(true);

		gridLayout->addWidget(lb_final_res, 11, 6, 3, 1);

		lb_remark_str = new QLabel(centralWidget);
		lb_remark_str->setObjectName(QString::fromUtf8("lb_remark_str"));
		lb_remark_str->setFont(heading2);
		lb_remark_str->setFrameShape(QFrame::NoFrame);
		lb_remark_str->setFrameShadow(QFrame::Sunken);
		lb_remark_str->setAlignment(Qt::AlignCenter);
		lb_remark_str->setWordWrap(true);
		lb_remark_str->setFixedWidth(200);

		gridLayout->addWidget(lb_remark_str, 12, 0, 1, 1);

		lb_remark = new QLabel(centralWidget);
		lb_remark->setObjectName(QString::fromUtf8("lb_remark"));
		lb_remark->setFont(test_results_field_font);
		lb_remark->setFocusPolicy(Qt::TabFocus);
		lb_remark->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_ENABLED_COLOR""));
		lb_remark->setFrameShape(QFrame::Panel);
		lb_remark->setFrameShadow(QFrame::Sunken);
		lb_remark->setTextFormat(Qt::AutoText);
		lb_remark->setAlignment(Qt::AlignLeft);
		lb_remark->setWordWrap(true);

		QScrollArea *scrollArea = new QScrollArea();
		scrollArea->setStyleSheet(QString::fromUtf8(FIELD_BORDER_RADIUS" "TEST_ENABLED_COLOR""));
		scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
		scrollArea->setWidgetResizable(true);
		scrollArea->setWidget(lb_remark);
		scrollArea->setFixedHeight(95);
		scrollArea->setFixedWidth(1050);

		gridLayout->addWidget(scrollArea, 12, 1, 2, 5);

		pushButton = new QPushButton(centralWidget);
		pushButton->setObjectName(QString::fromUtf8("pushButton"));
		pushButton->setFont(button_font);
		pushButton->setFocusPolicy(Qt::TabFocus);
		pushButton->setFlat(false);

		gridLayout->addWidget(pushButton, 13, 6, 1, 1);

		MainWindow->setCentralWidget(centralWidget);
		mainToolBar = new QToolBar(MainWindow);
		mainToolBar->setObjectName(QString::fromUtf8("mainToolBar"));
		MainWindow->addToolBar(Qt::TopToolBarArea, mainToolBar);
		retranslateUi(MainWindow);

		QMetaObject::connectSlotsByName(MainWindow);
	} // setupUi

	void retranslateUi(QMainWindow *MainWindow) 
	{
		MainWindow->setWindowTitle(QApplication::translate("MainWindow", "MainWindow", nullptr));
		label_2->setText(QApplication::translate("MainWindow", 
			"<html><head/><body><p><span style=\" color:#0000cd; font-size: 32px;\">ACL DIGITAL</span></p><p><span style=\" color:#0000cd; font-size: 9px; font-weight: normal; color:black;\">\302\251 COPYRIGHT 2022 ACL DIGITAL </span></p></body></html>", 
			nullptr));
		label_1->setText(QApplication::translate("MainWindow", "<html><head/><body><p><img src=\"Logo.png\" style=\"width:128px; height:158px; top:200%; left:80%\"></p></body></html>", nullptr));
		lb_ro_brd_info->setText(QApplication::translate("MainWindow", "                       PCBA INFORMATION", nullptr));
		lb_ro_usr_action->setText(QApplication::translate("MainWindow", "USER ACTION", nullptr));
		lb_user_info->setText(QString());
		lb_ro_pcba_info->setText(QApplication::translate("MainWindow", "PCBA SR. NO.", nullptr));
		lb_pcba_number->setText(QString());
		lb_usr_status->setText(QApplication::translate("MainWindow", "STATUS", nullptr));
		lb_user_status->setText(QString());
		lb_exe_time_str->setText(QApplication::translate("MainWindow", "TOTAL TIME", nullptr));
		lb_exe_time->setText(QString());
		lb_hw_rev_str->setText(QApplication::translate("MainWindow", "HW REVISION", nullptr));
		lb_hw_rev->setText(QString());
		for (int test_output_field = IMPEDANCE_TEST; test_output_field < SQL_DB_TEST_RESULTS_COUNT; test_output_field++) 
		{
			char temp_name[128] = {0};
			sprintf(temp_name, "%d.%s", test_output_field + 1, (char *)g_gui_test_fields_config[test_output_field][GUI_TEST_FIELDS_NAME_PRINTS_INDEX]);
			g_lb_test_results[test_output_field] -> setText(QApplication::translate("MainWindow", temp_name, nullptr));
		}
		la_final_res->setText(QApplication::translate("MainWindow", "FINAL RESULT", nullptr));
		lb_final_res->setText(QString());
		lb_remark_str->setText(QApplication::translate("MainWindow", "REMARKS", nullptr));
		lb_remark->setText(QString());
		pushButton->setText(QApplication::translate("MainWindow", "EXIT", nullptr));
	} // retranslateUi

};

namespace Ui {
	class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
