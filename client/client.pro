QT += core gui widgets network

CONFIG += c++17
TEMPLATE = app
TARGET = client
DESTDIR = $$PWD/../bin

SOURCES += \
    main.cpp \
    clientwindow.cpp

HEADERS += \
    clientwindow.h
