QT += core gui widgets sql network multimedia multimediawidgets

TARGET = AccessControl
TEMPLATE = app

CONFIG += c++11

INCLUDEPATH += src

SOURCES += src/main.cpp
SOURCES += src/data/database.cpp
SOURCES += src/data/passwordutil.cpp
SOURCES += src/data/dao/persondao.cpp
SOURCES += src/data/dao/passrecorddao.cpp
SOURCES += src/data/dao/visitordao.cpp
SOURCES += src/data/dao/alertdao.cpp
SOURCES += src/data/dao/devicedao.cpp
SOURCES += src/core/accessservice.cpp
SOURCES += src/core/recordservice.cpp
SOURCES += src/core/model/persontablemodel.cpp
SOURCES += src/core/model/visitortablemodel.cpp
SOURCES += src/core/model/passrecordtablemodel.cpp
SOURCES += src/net/protocol.cpp
SOURCES += src/net/doorsimulator.cpp
SOURCES += src/net/devicelink.cpp
SOURCES += src/ui/mainwindow.cpp
SOURCES += src/ui/dialogs/persondialog.cpp
SOURCES += src/ui/dialogs/visitordialog.cpp
SOURCES += src/ui/widgets/camerawidget.cpp
SOURCES += src/ui/pages/dashboardpage.cpp
SOURCES += src/ui/pages/personpage.cpp
SOURCES += src/ui/pages/accesspage.cpp
SOURCES += src/ui/pages/visitorpage.cpp
SOURCES += src/ui/pages/recordpage.cpp
SOURCES += src/ui/pages/monitorpage.cpp

HEADERS += src/data/database.h
HEADERS += src/data/passwordutil.h
HEADERS += src/data/dao/persondao.h
HEADERS += src/data/dao/passrecorddao.h
HEADERS += src/data/dao/visitordao.h
HEADERS += src/data/dao/alertdao.h
HEADERS += src/data/dao/devicedao.h
HEADERS += src/core/accessservice.h
HEADERS += src/core/recordservice.h
HEADERS += src/core/model/persontablemodel.h
HEADERS += src/core/model/visitortablemodel.h
HEADERS += src/core/model/passrecordtablemodel.h
HEADERS += src/net/protocol.h
HEADERS += src/net/doorsimulator.h
HEADERS += src/net/devicelink.h
HEADERS += src/ui/mainwindow.h
HEADERS += src/ui/dialogs/persondialog.h
HEADERS += src/ui/dialogs/visitordialog.h
HEADERS += src/ui/widgets/camerawidget.h
HEADERS += src/ui/pages/dashboardpage.h
HEADERS += src/ui/pages/personpage.h
HEADERS += src/ui/pages/accesspage.h
HEADERS += src/ui/pages/visitorpage.h
HEADERS += src/ui/pages/recordpage.h
HEADERS += src/ui/pages/monitorpage.h

RESOURCES += resources/resources.qrc
