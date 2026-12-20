TEMPLATE = lib
TARGET = bigbobfunwlanqr
CONFIG += qt plugin link_pkgconfig
QT += qml quick concurrent
PKGCONFIG += zxing
QMAKE_CXXFLAGS += -std=c++17

SOURCES += src/qrscanner.cpp src/qrcodeitem.cpp src/plugin.cpp
HEADERS += src/qrscanner.h src/qrcodeitem.h

target.path = $$[QT_INSTALL_QML]/bigbob/fun/wlanqr
qmlfiles.files = src/qmldir src/WifiQrScanPage.qml src/WifiQrSharePage.qml src/WifiQr.js
qmlfiles.path = $$target.path
INSTALLS += target qmlfiles
