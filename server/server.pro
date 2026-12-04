QT += core gui widgets network

CONFIG += c++17
TEMPLATE = app
TARGET = server
DESTDIR = $$PWD/../bin

SOURCES += \
    main.cpp \
    chatserver.cpp \
    serverwindow.cpp

HEADERS += \
    chatserver.h \
    serverwindow.h
