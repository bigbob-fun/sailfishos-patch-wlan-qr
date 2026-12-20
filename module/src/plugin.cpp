// SPDX-License-Identifier: BSD-3-Clause
#include <QQmlExtensionPlugin>
#include <qqml.h>
#include "qrscanner.h"
#include "qrcodeitem.h"

class BigbobFunWlanQrPlugin : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QQmlExtensionInterface")
public:
    void registerTypes(const char *uri) override
    {
        Q_ASSERT(QLatin1String(uri) == QLatin1String("bigbob.fun.wlanqr"));
        qmlRegisterType<QrScanner>(uri, 1, 0, "QrScanner");
        qmlRegisterType<QrCodeItem>(uri, 1, 0, "QrCodeItem");
    }
};

#include "plugin.moc"
