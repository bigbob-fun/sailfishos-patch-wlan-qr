// SPDX-License-Identifier: BSD-3-Clause
#ifndef BIGBOB_FUN_QRSCANNER_H
#define BIGBOB_FUN_QRSCANNER_H

#include <QObject>
#include <QPointer>
#include <QQuickItem>
#include <QVariantMap>

// Decodes QR codes from a QML item (camera viewfinder, grabbed from its window)
// or from an image file, with the system zxing-cpp, in a worker thread.
class QrScanner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit QrScanner(QObject *parent = nullptr);

    QQuickItem *target() const { return m_target; }
    void setTarget(QQuickItem *target);
    bool busy() const { return m_busy; }

    Q_INVOKABLE bool scanTarget();
    Q_INVOKABLE bool scanFile(const QString &path);
    // Parses a "WIFI:T:WPA;S:ssid;P:pass;H:true;;" payload (ZXing / Android / iOS format).
    Q_INVOKABLE QVariantMap parseWifi(const QString &text) const;

signals:
    void targetChanged();
    void busyChanged();
    void found(const QString &text);
    void notFound();
    void fileError(const QString &path);

private:
    void decodeAsync(const QImage &image);
    void setBusy(bool busy);

    QPointer<QQuickItem> m_target;
    bool m_busy = false;
};

#endif
