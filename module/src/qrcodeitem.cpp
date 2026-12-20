// SPDX-License-Identifier: BSD-3-Clause
#include "qrcodeitem.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include <ZXing/CreateBarcode.h>
#include <ZXing/WriteBarcode.h>

namespace {
const int QuietZone = 2;                       // modules of white around the code
const QColor DotColor(0, 0, 0);
const QColor FinderColor(0x55, 0x55, 0x55);
const QColor LogoColor(0x5b, 0x8f, 0xf9);
}

QrCodeItem::QrCodeItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void QrCodeItem::setStyled(bool styled)
{
    if (m_styled == styled)
        return;
    m_styled = styled;
    emit styledChanged();
    update();
}

void QrCodeItem::setText(const QString &text)
{
    if (m_text == text)
        return;
    const bool wasValid = valid();
    m_text = text;
    m_matrix = QImage();
    if (!text.isEmpty()) {
        try {
            // Level H (30 %) so that the logo in the middle does not prevent reading.
            ZXing::CreatorOptions creator(ZXing::BarcodeFormat::QRCode, "ecLevel=30%");
            const QByteArray utf8 = text.toUtf8();
            const ZXing::Barcode barcode = ZXing::CreateBarcodeFromText(
                        std::string_view(utf8.constData(), size_t(utf8.size())), creator);
            ZXing::WriterOptions writer;
            writer.scale(1).addQuietZones(false);
            const ZXing::Image image = ZXing::WriteBarcodeToImage(barcode, writer);
            QImage view(image.data(), image.width(), image.height(), image.rowStride(),
                        QImage::Format_Grayscale8);
            m_matrix = view.copy();
        } catch (...) {
            m_matrix = QImage();
        }
    }
    emit textChanged();
    if (wasValid != valid())
        emit validChanged();
    update();
}

void QrCodeItem::paint(QPainter *painter)
{
    painter->fillRect(boundingRect(), Qt::white);
    if (m_matrix.isNull())
        return;
    const int n = m_matrix.width();
    const qreal side = qMin(width(), height());
    const qreal module = side / (n + 2 * QuietZone);
    const QPointF origin((width() - n * module) / 2, (height() - n * module) / 2);
    if (m_styled)
        paintStyled(painter, module, origin);
    else
        paintClassic(painter, module, origin);
}

void QrCodeItem::paintClassic(QPainter *painter, qreal module, const QPointF &origin)
{
    painter->setRenderHint(QPainter::Antialiasing, false);
    const int n = m_matrix.width();
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x)
            if (dark(x, y))
                painter->fillRect(QRectF(origin.x() + x * module, origin.y() + y * module,
                                         module + 0.5, module + 0.5), DotColor);
}

void QrCodeItem::paintStyled(QPainter *painter, qreal module, const QPointF &origin)
{
    painter->setRenderHint(QPainter::Antialiasing, true);
    const int n = m_matrix.width();
    const qreal codeSide = n * module;
    const QPointF center(origin.x() + codeSide / 2, origin.y() + codeSide / 2);
    const qreal logoRadius = codeSide * 0.25 / 2;   // logo disc = 25 % of the code width

    auto inFinder = [n](int x, int y) {
        return (x < 7 && y < 7) || (x >= n - 7 && y < 7) || (x < 7 && y >= n - 7);
    };

    // Data modules: round dots, none under the logo.
    painter->setPen(Qt::NoPen);
    painter->setBrush(DotColor);
    const qreal dot = module * 0.36;
    const qreal clear = logoRadius + module;
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            if (!dark(x, y) || inFinder(x, y))
                continue;
            const QPointF c(origin.x() + (x + 0.5) * module, origin.y() + (y + 0.5) * module);
            const QPointF d = c - center;
            if (d.x() * d.x() + d.y() * d.y() < clear * clear)
                continue;
            painter->drawEllipse(c, dot, dot);
        }
    }

    // Finder patterns: a ring (2.5 to 3.5 modules) and a disc.
    const QPoint corners[3] = { QPoint(0, 0), QPoint(n - 7, 0), QPoint(0, n - 7) };
    for (const QPoint &corner : corners) {
        const QPointF c(origin.x() + (corner.x() + 3.5) * module, origin.y() + (corner.y() + 3.5) * module);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(FinderColor, module));
        painter->drawEllipse(c, 3 * module, 3 * module);
        painter->setPen(Qt::NoPen);
        painter->setBrush(FinderColor);
        painter->drawEllipse(c, 1.3 * module, 1.3 * module);
    }

    // Logo: white ring, blue disc, Wi-Fi symbol (2 arcs and a dot).
    painter->setBrush(Qt::white);
    painter->drawEllipse(center, logoRadius + module * 2 / 3, logoRadius + module * 2 / 3);
    painter->setBrush(LogoColor);
    painter->drawEllipse(center, logoRadius, logoRadius);
    const qreal lw = logoRadius * 0.17;
    const QPointF base(center.x(), center.y() + logoRadius * 0.24);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(Qt::white, lw, Qt::SolidLine, Qt::RoundCap));
    for (qreal r : { logoRadius * 0.66, logoRadius * 0.38 })
        painter->drawArc(QRectF(base.x() - r, base.y() - r, 2 * r, 2 * r), 42 * 16, 96 * 16);
    painter->setPen(Qt::NoPen);
    painter->setBrush(Qt::white);
    painter->drawEllipse(base, lw * 0.8, lw * 0.8);
}
