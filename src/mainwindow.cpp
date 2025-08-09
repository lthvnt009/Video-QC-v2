// src/mainwindow.cpp (v6.3 - Đổi tên cửa sổ)
#include "mainwindow.h"
#include "videowidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_videoWidget = new VideoWidget(this);
    setCentralWidget(m_videoWidget);
    
    // Đổi tiêu đề cửa sổ thành "Video QC Tool v2.0"
    setWindowTitle("Video QC Tool v2.0");
    resize(1280, 720);
}

MainWindow::~MainWindow() {}
