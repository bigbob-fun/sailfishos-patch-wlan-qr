// SPDX-License-Identifier: BSD-3-Clause
#ifndef BIGBOB_FUN_QRCODEITEM_H
#define BIGBOB_FUN_QRCODEITEM_H

#include <QImage>
#include <QQuickPaintedItem>

// Paints `text` as a QR code (system zxing-cpp, error correction level H).
// styled: round dots, ring finder patterns and a Wi-Fi logo in the middle;
// otherwise classic square modules.
class QrCodeItem : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(bool styled READ styled WRITE setStyled NOTIFY styledChanged)
    Q_PROPERTY(bool valid READ valid NOTIFY validChanged)

public:
    explicit QrCodeItem(QQuickItem *parent = nullptr);

    QString text() const { return m_text; }
    void setText(const QString &text);
    bool styled() const { return m_styled; }
    void setStyled(bool styled);
    bool valid() const { return !m_matrix.isNull(); }

    void paint(QPainter *painter) override;

signals:
    void textChanged();
    void styledChanged();
    void validChanged();

private:
    void paintClassic(QPainter *painter, qreal module, const QPointF &origin);
    void paintStyled(QPainter *painter, qreal module, const QPointF &origin);
    bool dark(int x, int y) const { return qGray(m_matrix.pixel(x, y)) < 128; }

    QString m_text;
    bool m_styled = true;
    QImage m_matrix;   // one pixel per module, no quiet zone
};

#endif
