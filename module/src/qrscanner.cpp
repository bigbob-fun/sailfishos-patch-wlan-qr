// SPDX-License-Identifier: BSD-3-Clause
#include "qrscanner.h"

#include <QImage>
#include <QQuickWindow>
#include <QtConcurrent/QtConcurrent>

#include <ZXing/ReadBarcode.h>

namespace {

QString decodeImage(const QImage &source)
{
    const QImage gray = source.convertToFormat(QImage::Format_Grayscale8);
    if (gray.isNull())
        return QString();
    ZXing::ImageView view(gray.constBits(), gray.width(), gray.height(),
                          ZXing::ImageFormat::Lum, gray.bytesPerLine());
    ZXing::ReaderOptions options;
    options.setFormats(ZXing::BarcodeFormat::QRCode);
    options.setTryHarder(true);
    options.setTryRotate(true);
    options.setTryInvert(true);
    const ZXing::Barcode barcode = ZXing::ReadBarcode(view, options);
    if (!barcode.isValid())
        return QString();
    return QString::fromStdString(barcode.text());
}

// Splits on unescaped separators and removes the backslash escapes (\; \, \: \\ \").
QString unescape(const QString &value)
{
    QString out;
    out.reserve(value.size());
    for (int i = 0; i < value.size(); ++i) {
        if (value.at(i) == QLatin1Char('\\') && i + 1 < value.size())
            ++i;
        out.append(value.at(i));
    }
    return out;
}

} // namespace

QrScanner::QrScanner(QObject *parent)
    : QObject(parent)
{
}

void QrScanner::setTarget(QQuickItem *target)
{
    if (m_target == target)
        return;
    m_target = target;
    emit targetChanged();
}

void QrScanner::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

bool QrScanner::scanTarget()
{
    if (m_busy || !m_target || !m_target->window())
        return false;
    QQuickWindow *window = m_target->window();
    const QImage frame = window->grabWindow();
    if (frame.isNull())
        return false;
    const qreal scale = window->width() > 0 ? qreal(frame.width()) / window->width() : 1.0;
    const QRectF area = m_target->mapRectToScene(
                QRectF(0, 0, m_target->width(), m_target->height()));
    const QRect crop = QRect(qRound(area.x() * scale), qRound(area.y() * scale),
                             qRound(area.width() * scale), qRound(area.height() * scale))
            .intersected(frame.rect());
    if (crop.isEmpty())
        return false;
    decodeAsync(frame.copy(crop));
    return true;
}

bool QrScanner::scanFile(const QString &path)
{
    if (m_busy)
        return false;
    QString file = path;
    if (file.startsWith(QLatin1String("file://")))
        file = QUrl(file).toLocalFile();
    QImage image(file);
    if (image.isNull()) {
        emit fileError(path);
        return false;
    }
    // Large photos: keep enough resolution for small codes without wasting time.
    if (qMax(image.width(), image.height()) > 2400)
        image = image.scaled(2400, 2400, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    decodeAsync(image);
    return true;
}

void QrScanner::decodeAsync(const QImage &image)
{
    setBusy(true);
    QFutureWatcher<QString> *watcher = new QFutureWatcher<QString>(this);
    connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher]() {
        const QString text = watcher->result();
        watcher->deleteLater();
        setBusy(false);
        if (text.isEmpty())
            emit notFound();
        else
            emit found(text);
    });
    watcher->setFuture(QtConcurrent::run(decodeImage, image));
}

QVariantMap QrScanner::parseWifi(const QString &text) const
{
    QVariantMap result;
    result.insert(QStringLiteral("valid"), false);
    const QString trimmed = text.trimmed();
    if (!trimmed.startsWith(QLatin1String("WIFI:"), Qt::CaseInsensitive))
        return result;

    // Fields are "KEY:value;" with backslash escapes inside values.
    QVariantMap fields;
    const QString body = trimmed.mid(5);
    QString current;
    for (int i = 0; i < body.size(); ++i) {
        const QChar c = body.at(i);
        if (c == QLatin1Char('\\') && i + 1 < body.size()) {
            current.append(c);
            current.append(body.at(++i));
        } else if (c == QLatin1Char(';')) {
            const int colon = current.indexOf(QLatin1Char(':'));
            if (colon > 0) {
                const QString key = current.left(colon).trimmed().toUpper();
                if (!fields.contains(key))
                    fields.insert(key, unescape(current.mid(colon + 1)));
            }
            current.clear();
        } else {
            current.append(c);
        }
    }
    if (!current.isEmpty()) {
        const int colon = current.indexOf(QLatin1Char(':'));
        if (colon > 0) {
            const QString key = current.left(colon).trimmed().toUpper();
            if (!fields.contains(key))
                fields.insert(key, unescape(current.mid(colon + 1)));
        }
    }

    const QString ssid = fields.value(QStringLiteral("S")).toString();
    if (ssid.isEmpty())
        return result;

    const QString password = fields.value(QStringLiteral("P")).toString();
    QString type = fields.value(QStringLiteral("T")).toString().trimmed().toUpper();
    const QString eap = fields.value(QStringLiteral("E")).toString().trimmed().toUpper();

    // Normalised security: none, psk, sae, psksae, wep, eap.
    QString security;
    if (!eap.isEmpty() || type.endsWith(QLatin1String("-EAP")) || type == QLatin1String("EAP"))
        security = QStringLiteral("eap");
    else if (type == QLatin1String("NOPASS") || (type.isEmpty() && password.isEmpty()))
        security = QStringLiteral("none");
    else if (type == QLatin1String("WEP"))
        security = QStringLiteral("wep");
    else if (type == QLatin1String("SAE") || type == QLatin1String("WPA3"))
        security = QStringLiteral("sae");
    else if (type.contains(QLatin1String("WPA3")))   // "WPA2/WPA3", "WPA2-WPA3"
        security = QStringLiteral("psksae");
    else
        security = QStringLiteral("psk");             // WPA, WPA2, missing T with a password

    const QString hidden = fields.value(QStringLiteral("H")).toString().trimmed().toLower();

    result.insert(QStringLiteral("valid"), true);
    result.insert(QStringLiteral("ssid"), ssid);
    result.insert(QStringLiteral("password"), password);
    result.insert(QStringLiteral("type"), type);
    result.insert(QStringLiteral("security"), security);
    result.insert(QStringLiteral("hidden"), hidden == QLatin1String("true") || hidden == QLatin1String("1"));
    result.insert(QStringLiteral("eap"), eap);
    result.insert(QStringLiteral("phase2"),
                  fields.value(QStringLiteral("PH2")).toString().trimmed().toUpper());
    result.insert(QStringLiteral("identity"), fields.value(QStringLiteral("I")).toString());
    result.insert(QStringLiteral("anonymousIdentity"), fields.value(QStringLiteral("A")).toString());
    return result;
}
