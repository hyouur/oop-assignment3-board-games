#include "GameIcon.h"
#include "Theme.h"
#include <functional>

using namespace Theme;

namespace {
    // All icons are drawn on a 100 x 100 canvas.
    void line(QPainter& p, qreal x1, qreal y1, qreal x2, qreal y2, const QColor& color, qreal width, qreal strength = 1) {
        QPainterPath path(QPointF(x1, y1));
        path.lineTo(x2, y2);
        neon(p, path, color, width, strength);
    }
    void dot(QPainter& p, qreal x, qreal y, qreal r, const QColor& color, bool lit) {
        if (lit) halo(p, { x, y }, r * 2.4, color, 0.6);
        p.setPen(Qt::NoPen);
        p.setBrush(lit ? color : mix(Coal, Lilac, 0.45));
        p.drawEllipse(QPointF(x, y), r, r);
    }
    void tile(QPainter& p, qreal x, qreal y, qreal size, const QColor& color, bool lit) {
        if (lit) halo(p, { x + size / 2, y + size / 2 }, size * 1.1, color, 0.5);
        p.setPen(Qt::NoPen);
        p.setBrush(lit ? color : mix(Coal, Lilac, 0.45));
        p.drawRoundedRect(QRectF(x, y, size, size), size * 0.2, size * 0.2);
    }
    void text(QPainter& p, const QRectF& rect, const QString& value, int pixels, const QColor& color) {
        p.setFont(display(pixels));
        p.setPen(color);
        p.drawText(rect, Qt::AlignCenter | Qt::TextDontClip, value);
    }
}

void GameIcon::paintX(QPainter& p, const QRectF& r, const QColor& color, qreal width, qreal strength) {
    QPainterPath path(r.topLeft());
    path.lineTo(r.bottomRight());
    path.moveTo(r.topRight());
    path.lineTo(r.bottomLeft());
    neon(p, path, color, width, strength);
}

void GameIcon::paintO(QPainter& p, const QRectF& r, const QColor& color, qreal width, qreal strength) {
    QPainterPath path;
    path.addEllipse(r);
    neon(p, path, color, width, strength);
}

void GameIcon::paint(QPainter& p, GameId id, const QRectF& rect) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(rect.topLeft());
    p.scale(rect.width() / 100.0, rect.height() / 100.0);
    const QColor frame = mix(Coal, Lilac, 0.75);

    switch (id) {
    case GameId::ClassicXO:
        paintX(p, { 12, 26, 34, 44 }, Pink, 9);
        paintO(p, { 54, 27, 36, 42 }, Cyan, 9);
        break;

    case GameId::Sus:
        text(p, { 0, 24, 100, 50 }, QStringLiteral("SUS"), 62, Text);
        line(p, 12, 84, 88, 84, Acid, 5);
        break;

    case GameId::FourInRow:
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                dot(p, 17 + c * 22, 17 + r * 22, 8, (c == 3 && r == 1) || (c == 1 && r == 2) ? Cyan : Pink,
                    r + c == 3 || (c == 3 && r == 1) || (c == 1 && r == 3));
        break;

    case GameId::FiveByFive:
        for (int r = 0; r < 5; ++r)
            for (int c = 0; c < 5; ++c) {
                const bool pink = r == c && r < 3, cyan = c == 4 && r > 1;
                tile(p, 8 + c * 17.5, 8 + r * 17.5, 14, pink ? Pink : Cyan, pink || cyan);
            }
        break;

    case GameId::Word: {
        const char* letters = "FUN";
        for (int i = 0; i < 3; ++i) {
            const QRectF cell(8 + i * 29, 12 + i * 25, 28, 30);
            p.setPen(QPen(i == 1 ? Cyan : Pink, 4));
            p.setBrush(Void);
            p.drawRoundedRect(cell, 6, 6);
            text(p, cell, QString(QLatin1Char(letters[i])), 30, Text);
        }
        break;
    }
    case GameId::Misere: {
        // Three in a row, crossed out.
        for (int i = 0; i < 3; ++i) paintX(p, { 12.0 + i * 29, 41, 18, 18 }, Pink, 6, 0.6);
        QPainterPath ring;
        ring.addEllipse(QRectF(5, 5, 90, 90));
        ring.moveTo(19, 81);
        ring.lineTo(81, 19);
        neon(p, ring, Cyan, 6);
        break;
    }
    case GameId::Diamond:
        for (int r = 0; r < 5; ++r)
            for (int c = 0; c < 5; ++c) {
                if (qAbs(r - 2) + qAbs(c - 2) > 2) continue;
                const bool row = r == 2 && c < 4, diagonal = r - c == 1 + 1 || (r == 3 && c == 1) || (r == 4 && c == 2);
                dot(p, 14 + c * 18, 14 + r * 18, 7.5, row ? Pink : Cyan, row || (diagonal && r != 2));
            }
        break;

    case GameId::FourByFour: {
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 2; ++c) {
                p.setPen(QPen(frame, 3.5, (r + c) % 2 ? Qt::DashLine : Qt::SolidLine));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(8 + c * 45, 8 + r * 45, 39, 39), 8, 8);
            }
        tile(p, 17, 17, 21, Pink, true);
        tile(p, 62, 62, 21, Cyan, true);
        QPainterPath arrow(QPointF(46, 27));
        arrow.lineTo(79, 27);
        arrow.moveTo(69, 18);
        arrow.lineTo(79, 27);
        arrow.lineTo(69, 36);
        neon(p, arrow, Acid, 5);
        break;
    }
    case GameId::Pyramid:
        for (int r = 0; r < 3; ++r)
            for (int c = 2 - r; c <= 2 + r; ++c)
                tile(p, 5 + c * 18.2, 20 + r * 20, 16, c + r == 2 ? Pink : Cyan, c + r == 2 || (r == 2 && c > 2));
        break;

    case GameId::Numerical:
        text(p, { 0, 22, 100, 50 }, QStringLiteral("15"), 84, Text);
        line(p, 16, 88, 48, 88, Pink, 5);
        line(p, 56, 88, 84, 88, Cyan, 5);
        break;

    case GameId::Infinity: {
        QPainterPath left(QPointF(50, 50));
        left.cubicTo(36, 28, 8, 22, 8, 50);
        left.cubicTo(8, 78, 36, 72, 50, 50);
        QPainterPath right(QPointF(50, 50));
        right.cubicTo(64, 28, 92, 22, 92, 50);
        right.cubicTo(92, 78, 64, 72, 50, 50);
        neon(p, left, Pink, 9);
        neon(p, right, Cyan, 9);
        break;
    }
    case GameId::Memory:
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) {
                const QRectF cell(8 + c * 29, 8 + r * 29, 26, 26);
                const bool known = (r == 0 && c == 0) || (r == 2 && c == 1);
                if (known) { tile(p, cell.x(), cell.y(), 26, r ? Cyan : Pink, true); continue; }
                p.setPen(Qt::NoPen);
                p.setBrush(mix(Coal, Lilac, 0.25));
                p.drawRoundedRect(cell, 5, 5);
                if ((r + c) % 2 == 1 || r == c) text(p, cell, QStringLiteral("?"), 26, Text);
            }
        break;
    }
    p.restore();
}

QPixmap GameIcon::pixmap(GameId id, int size, qreal ratio) {
    QPixmap result(qMax(1, int(size * ratio)), qMax(1, int(size * ratio)));
    result.setDevicePixelRatio(ratio);
    result.fill(Qt::transparent);
    QPainter p(&result);
    const qreal inset = size * 0.17;   // room for the glow
    paint(p, id, QRectF(inset, inset, size - 2 * inset, size - 2 * inset));
    return result;
}
