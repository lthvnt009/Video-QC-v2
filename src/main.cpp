// src/main.cpp (v6.2 - Đổi tên ứng dụng)
#include "mainwindow.h"
#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Thiết lập thông tin cho QSettings để lưu cấu hình ứng dụng
    QCoreApplication::setOrganizationName("MyCompany");
    // Đổi tên ứng dụng để lưu settings riêng
    QCoreApplication::setApplicationName("VideoQCTool"); 

    // Đặt icon cho ứng dụng
    a.setWindowIcon(QIcon(":/magnifying-glass.ico"));

    MainWindow w;
    w.show();

    return a.exec();
}
