/**
 * @file main.cpp
 * @brief 溅射仪真空度监测系统 - 程序入口
 * @author Your Name
 * @date 2025-12-31
 */

#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <QFile>
#include <QDebug>
#include <QScreen>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    // Keep font metrics consistent between VNC and the 1024x600 LCD.
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);

    QApplication app(argc, argv);
    
    // 设置应用程序信息
    app.setApplicationName("SputterMeter");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("YourCompany");
    
    // 设置默认字体
    QFont font;
    font.setFamilies({"Noto Sans CJK SC", "WenQuanYi Micro Hei", "Microsoft YaHei",
                      "SimHei", "DejaVu Sans", "Sans Serif"});
    font.setPointSize(10);
    font.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
    app.setFont(font);
    
    // 加载样式表
    QFile styleFile(":/styles/style.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(styleFile.readAll());
        app.setStyleSheet(styleSheet);
        styleFile.close();
    }
    
    // 创建并显示主窗口
    MainWindow mainWindow;
    QScreen *screen = app.primaryScreen();
    if (screen && (screen->availableGeometry().width() <= 1024 ||
                   screen->availableGeometry().height() <= 600)) {
        mainWindow.showFullScreen();
    } else {
        mainWindow.show();
    }
    
    qDebug() << "SputterMeter started successfully!";
    
    return app.exec();
}
