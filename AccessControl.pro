QT += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = AccessControl
TEMPLATE = app

CONFIG += c++11

# 源文件
SOURCES += \
    src/main.cpp \
    src/ui/mainwindow.cpp

HEADERS += \
    src/ui/mainwindow.h

RESOURCES += \
    resources/resources.qrc
