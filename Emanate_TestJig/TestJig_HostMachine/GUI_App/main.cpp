#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QCoreApplication>
#include <QApplication>
#include <csignal>

void SIGHandler(int sig_num)
{
    return;
}


int main(int argc, char *argv[])
{
    signal(SIGINT, SIGHandler);

    QApplication a(argc, argv);
    MainWindow window;
    window.OpenConnection();
    window.showFullScreen();
    return a.exec();
}
