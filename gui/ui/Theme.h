#pragma once

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QString>

// Colours, fonts and drawing helpers shared by every screen.
namespace Theme {
    // Surfaces
    inline const QColor Void   { 0x08, 0x05, 0x0F };   // the black of the pupil
    inline const QColor Skin   { 0x14, 0x0C, 0x22 };   // window background
    inline const QColor Coal   { 0x1E, 0x1A, 0x29 };   // controls and cells
    inline const QColor Violet { 0x4A, 0x2A, 0x7F };   // deep purple lines
    inline const QColor Lilac  { 0x8E, 0x78, 0xBE };   // idle outlines
    // Text
    inline const QColor Text   { 0xF3, 0xEE, 0xFF };
    inline const QColor Muted  { 0xB7, 0xAB, 0xD3 };
    // Neon. Each one has a single meaning across the app.
    inline const QColor Acid   { 0xB8, 0xFF, 0x3C };   // chosen / go
    inline const QColor Pink   { 0xFF, 0x3D, 0x9A };   // player 1
    inline const QColor Cyan   { 0x2F, 0xE6, 0xFF };   // player 2

    inline QColor side(int s) { return s == 0 ? Pink : Cyan; }
    QColor alpha(QColor color, qreal opacity);
    QColor mix(const QColor& a, const QColor& b, qreal t);

    void loadFonts();
    QFont display(int pixels);                 // pixel-style headline font
    QFont body(int pixels, bool strong = false);

    void setGlow(qreal strength);              // 0 .. 1, from the settings
    qreal glow();

    // Strokes a path as a neon tube: soft halo, colour, bright core.
    void neon(QPainter& p, const QPainterPath& path, const QColor& color,
              qreal width, qreal strength = 1.0);
    // Soft radial light.
    void halo(QPainter& p, const QPointF& center, qreal radius, const QColor& color, qreal opacity);

    // The eyelid shape: pointed ends, curved sides. Used by the eye and buttons.
    QPainterPath lens(const QRectF& rect, qreal tip);

    QString styleSheet();                      // for text fields and the slider
}
