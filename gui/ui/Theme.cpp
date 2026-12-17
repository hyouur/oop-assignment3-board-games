#include "Theme.h"
#include <QFontDatabase>
#include <QRadialGradient>

namespace {
    QString g_display;
    QString g_body;
    qreal g_glow = 1.0;

    QString load(const QString& file) {
        const int id = QFontDatabase::addApplicationFont(file);
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        return families.isEmpty() ? QString() : families.first();
    }
}

QColor Theme::alpha(QColor color, qreal opacity) {
    color.setAlphaF(qBound(0.0, opacity, 1.0));
    return color;
}

QColor Theme::mix(const QColor& a, const QColor& b, qreal t) {
    t = qBound(0.0, t, 1.0);
    auto channel = [t](int x, int y) { return int(x + (y - x) * t); };
    return QColor(channel(a.red(), b.red()), channel(a.green(), b.green()), channel(a.blue(), b.blue()));
}

void Theme::loadFonts() {
    g_display = load(QStringLiteral(":/fonts/BlinkDisplay.ttf"));
    g_body = load(QStringLiteral(":/fonts/IBMPlexSansArabic-Regular.ttf"));
    load(QStringLiteral(":/fonts/IBMPlexSansArabic-SemiBold.ttf"));
}

QFont Theme::display(int pixels) {
    QFont font(g_display);
    font.setPixelSize(qMax(8, pixels));
    return font;
}

QFont Theme::body(int pixels, bool strong) {
    QFont font(g_body);
    font.setPixelSize(qMax(8, pixels));
    font.setWeight(strong ? QFont::DemiBold : QFont::Normal);
    return font;
}

void Theme::setGlow(qreal strength) { g_glow = qBound(0.0, strength, 1.0); }
qreal Theme::glow() { return g_glow; }

void Theme::neon(QPainter& p, const QPainterPath& path, const QColor& color, qreal width, qreal strength) {
    p.save();
    p.setBrush(Qt::NoBrush);
    const qreal s = strength * g_glow;
    if (s > 0.01) {
        // Wide and faint first, so the light fades out without a visible edge.
        static const qreal strengths[4] = { 0.17, 0.10, 0.055, 0.028 };
        for (int i = 4; i >= 1; --i) {
            p.setPen(QPen(alpha(color, strengths[i - 1] * s), width * (1.0 + i * 0.85), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path);
        }
    }
    p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    p.setPen(QPen(alpha(QColor(Qt::white), 0.45 * strength), width * 0.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    p.restore();
}

void Theme::halo(QPainter& p, const QPointF& center, qreal radius, const QColor& color, qreal opacity) {
    opacity *= g_glow;
    if (opacity <= 0.005 || radius <= 0) return;
    QRadialGradient light(center, radius);
    light.setColorAt(0.0, alpha(color, opacity));
    light.setColorAt(0.45, alpha(color, opacity * 0.35));
    light.setColorAt(1.0, alpha(color, 0.0));
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(light);
    p.drawEllipse(center, radius, radius);
    p.restore();
}

QPainterPath Theme::lens(const QRectF& r, qreal tip) {
    QPainterPath path;
    const qreal cy = r.center().y();
    path.moveTo(r.left(), cy);
    path.cubicTo(r.left() + tip * 0.6, cy - r.height() * 0.18, r.left() + tip * 0.7, r.top(), r.left() + tip * 1.6, r.top());
    path.lineTo(r.right() - tip * 1.6, r.top());
    path.cubicTo(r.right() - tip * 0.7, r.top(), r.right() - tip * 0.6, cy - r.height() * 0.18, r.right(), cy);
    path.cubicTo(r.right() - tip * 0.6, cy + r.height() * 0.18, r.right() - tip * 0.7, r.bottom(), r.right() - tip * 1.6, r.bottom());
    path.lineTo(r.left() + tip * 1.6, r.bottom());
    path.cubicTo(r.left() + tip * 0.7, r.bottom(), r.left() + tip * 0.6, cy + r.height() * 0.18, r.left(), cy);
    path.closeSubpath();
    return path;
}

QString Theme::styleSheet() {
    return QStringLiteral(
        "QLabel { background: transparent; }"
        "QLineEdit { background: #08050F; color: #F3EEFF; border: 2px solid #4A2A7F; border-radius: 10px;"
        "  padding: 7px 12px; selection-background-color: #B8FF3C; selection-color: #08050F; }"
        "QLineEdit:hover { border-color: #8E78BE; }"
        "QLineEdit:focus { border-color: #B8FF3C; }"
        "QSlider { min-height: 26px; }"
        "QSlider::groove:horizontal { height: 6px; background: #08050F; border-radius: 3px; }"
        "QSlider::sub-page:horizontal { background: #B8FF3C; border-radius: 3px; }"
        "QSlider::handle:horizontal { width: 20px; height: 20px; margin: -7px 0; border-radius: 6px; background: #B8FF3C; }"
        "QSlider::handle:horizontal:hover, QSlider::handle:horizontal:focus { background: #F3EEFF; }"
        "QToolTip { background: #08050F; color: #F3EEFF; border: 1px solid #8E78BE; padding: 5px; }");
}
