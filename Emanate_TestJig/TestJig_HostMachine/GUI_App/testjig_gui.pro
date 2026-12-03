#-------------------------------------------------
#
# Project created by QtCreator 2017-09-26T20:37:25
#
#-------------------------------------------------

QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = testjig_gui
TEMPLATE = app

CONFIG += c++11

SOURCES += main.cpp\
        mainwindow.cpp

INCLUDEPATH += \
    ./include \
    ../includes

HEADERS  += \
    ui_mainwindow.h \
    include/gui_interface.h \
    mainwindow.h

#FORMS    += mainwindow.ui
