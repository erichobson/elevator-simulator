# @file ElevatorSystemSimulator.pro
# @author Eric Hobson

QT += core gui widgets

CONFIG += c++17
CONFIG -= app_bundle

TEMPLATE = app
TARGET = ElevatorSystemSimulator

BUILD_DIR = $$PWD/build
OBJECTS_DIR = $${BUILD_DIR}/obj
MOC_DIR = $${BUILD_DIR}/moc
UI_DIR = $${BUILD_DIR}/ui

DESTDIR = $${BUILD_DIR}
QMAKE_POST_LINK += ln -sf $${BUILD_DIR}/$${TARGET}  $$PWD/$${TARGET}

INCLUDEPATH += include \
               ui

SOURCES += \
    src/Elevator.cpp \
    src/ElevatorControlSystem.cpp \
    ui/MainWindow.cpp \
    main.cpp

HEADERS += \
    include/Elevator.h \
    include/ElevatorControlSystem.h \
    include/Enums.h \
    ui/MainWindow.h

QMAKE_CXXFLAGS += -Wall -Wextra
