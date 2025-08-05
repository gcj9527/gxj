QT += core network xml
QT -= gui

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = NetworkAdapter
TEMPLATE = app

INCLUDEPATH += include

SOURCES += \
    src/main.cpp \
    src/NetworkAdapterMgr.cpp \
    src/NetworkAdapterFactory.cpp \
    src/HTTPAdapter.cpp \
    src/getFeishuToken.cpp \
    src/log_service.cpp \
    src/DatabaseManager.cpp \
    src/device_service.cpp

HEADERS += \
    include/INetworkAdapter.h \
    include/NetworkAdapterMgr.h \
    include/NetworkAdapterFactory.h \
    include/HTTPAdapter.h \
    include/getFeishuToken.h \
    include/log_service.h \
    include/robot_shm.h \
    include/DatabaseManager.h \
    include/device_service.h
