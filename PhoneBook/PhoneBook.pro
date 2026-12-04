

QT += core gui widgets sql

CONFIG += c++11
CONFIG -= app_bundle console

TARGET = PhoneBook
TEMPLATE = app

INCLUDEPATH += $$PWD

SOURCES += \
    gui/contactdialog.cpp \
    gui/main_gui.cpp \
    core/validator.cpp \
    core/phonebook.cpp \
    gui/mainwindow.cpp \
    storage/filestorage.cpp \
    storage/postgresstorage.cpp

HEADERS += \
    core/contact.h \
    core/validator.h \
    core/phonebook.h \
    gui/contactdialog.h \
    gui/mainwindow.h \
    storage/istorage.h \
    storage/filestorage.h \
    storage/postgresstorage.h

