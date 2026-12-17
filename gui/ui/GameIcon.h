#pragma once

#include "../core/GameInfo.h"
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QRectF>

// The small neon picture of each game, drawn with code (no image files).
namespace GameIcon {
    // Draws the icon of a game inside rect.
    void paint(QPainter& p, GameId id, const QRectF& rect);
    // Same icon as a ready pixmap of size x size (logical pixels).
    QPixmap pixmap(GameId id, int size, qreal ratio);

    // Neon X and O, also used by the board.
    void paintX(QPainter& p, const QRectF& r, const QColor& color, qreal width, qreal strength = 1.0);
    void paintO(QPainter& p, const QRectF& r, const QColor& color, qreal width, qreal strength = 1.0);
}
