// src/mainwindow.h (v6.1) - Đơn giản hóa, logic được chuyển sang VideoWidget
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class VideoWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    // Toàn bộ giao diện và logic được xử lý trong VideoWidget
    VideoWidget *m_videoWidget;
};
#endif // MAINWINDOW_H
