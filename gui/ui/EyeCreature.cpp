#include "EyeCreature.h"
#include "Theme.h"
#include <QPainter>
#include <QRadialGradient>
#include <QtMath>
#include <cmath>

using namespace Theme;

namespace {
    constexpr qreal kPi = 3.14159265358979;
    constexpr qreal kTop = 0.66;      // eyelid height relative to half width
    constexpr qreal kBottom = 0.52;
    constexpr qreal kIris = 0.50;     // iris radius relative to half width
}

EyeCreature::EyeCreature() : m_random(QRandomGenerator::securelySeeded()) {}

void EyeCreature::setGeometry(const QPointF& center, qreal halfWidth) {
    m_center = center;
    if (!qFuzzyCompare(halfWidth, m_halfWidth)) m_socket = QPixmap();
    m_halfWidth = halfWidth;
}

qreal EyeCreature::restingLid() const {
    return m_mood == Mood::Sleepy ? 0.34 : (m_mood == Mood::Excited ? 1.12 : 1.0);
}
qreal EyeCreature::restingPupil() const {
    return m_mood == Mood::Sleepy ? 0.85 : (m_mood == Mood::Excited ? 1.2 : 1.0);
}

qreal EyeCreature::pupilSize() const { return m_halfWidth * kIris * 1.08 * m_pupil; }

QPointF EyeCreature::pupilCenter() const {
    return m_center + QPointF(m_gaze.x() * m_halfWidth * 0.27, m_gaze.y() * m_halfWidth * 0.13);
}

void EyeCreature::lookAt(const QPointF& point) {
    const QPointF offset = (point - m_center) / (m_halfWidth * 1.8);
    const qreal length = std::hypot(offset.x(), offset.y());
    m_gazeTarget = length > 1.0 ? offset / length : offset;
}

void EyeCreature::blink() { if (m_blinkPhase < 0) m_blinkPhase = 0; }

void EyeCreature::advance(qreal dt) {
    const qreal follow = 1.0 - std::exp(-dt * 9.0);
    m_gaze += (m_gazeTarget - m_gaze) * follow;
    m_pupil += (restingPupil() - m_pupil) * follow;

    m_untilBlink -= dt;
    if (m_untilBlink <= 0) {
        blink();
        m_untilBlink = 2.8 + m_random.generateDouble() * 4.0;
    }
    if (m_blinkPhase >= 0) {
        m_blinkPhase += dt / 0.24;
        m_lid = restingLid() * qMax(0.03, std::abs(std::cos(qMin(1.0, m_blinkPhase) * kPi)));
        if (m_blinkPhase >= 1.0) m_blinkPhase = -1;
    } else {
        m_lid += (restingLid() - m_lid) * follow;
    }
}

void EyeCreature::settle() {
    m_gaze = m_gazeTarget;
    m_pupil = restingPupil();
    m_lid = restingLid();
    m_blinkPhase = -1;
}

QPainterPath EyeCreature::lids(qreal open) const {
    const qreal w = m_halfWidth, x = m_center.x(), y = m_center.y();
    const qreal top = w * kTop * open * 1.33, bottom = w * kBottom * open * 1.33;
    QPainterPath path(QPointF(x - w, y));
    path.cubicTo(x - w * 0.52, y - top, x + w * 0.52, y - top, x + w, y);
    path.cubicTo(x + w * 0.52, y + bottom, x - w * 0.52, y + bottom, x - w, y);
    path.closeSubpath();
    return path;
}

QPointF EyeCreature::rim(qreal angle) const {
    // Walk along the resting eyelid instead of the moving one, so that the
    // nerves do not jump when the eye blinks.
    const qreal t = (1.0 + std::cos(angle)) / 2.0;       // 0 left .. 1 right
    const qreal height = std::sin(angle) < 0 ? -m_halfWidth * kTop : m_halfWidth * kBottom;
    const qreal x = m_center.x() + (t * 2 - 1) * m_halfWidth;
    return { x, m_center.y() + height * 4 * t * (1 - t) };
}

void EyeCreature::rebuildIris(qreal ratio) {
    const qreal r = m_halfWidth * kIris;
    const int size = qCeil(r * 2 + 8);
    m_iris = QPixmap(qCeil(size * ratio), qCeil(size * ratio));
    m_iris.setDevicePixelRatio(ratio);
    m_iris.fill(Qt::transparent);

    QPainter p(&m_iris);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(size / 2.0, size / 2.0);
    QRadialGradient base(QPointF(0, 0), r);
    base.setColorAt(0.0, mix(Acid, Void, 0.25));
    base.setColorAt(0.62, mix(Acid, Void, 0.55));
    base.setColorAt(0.86, mix(Cyan, Void, 0.62));
    base.setColorAt(1.0, Void);
    p.setPen(Qt::NoPen);
    p.setBrush(base);
    p.drawEllipse(QPointF(0, 0), r, r);

    // Iris fibres. A fixed seed keeps the eye the same after every resize.
    QRandomGenerator seeded(13);
    for (int i = 0; i < 190; ++i) {
        const qreal angle = i / 190.0 * 2 * kPi + seeded.generateDouble() * 0.03;
        const qreal inner = r * (0.42 + 0.14 * seeded.generateDouble());
        const qreal outer = r * (0.72 + 0.24 * seeded.generateDouble());
        const qreal bend = (seeded.generateDouble() - 0.5) * 0.14;
        const QColor color = i % 9 == 0 ? Pink : (i % 4 == 0 ? Cyan : Acid);
        QPainterPath fibre(QPointF(std::cos(angle) * inner, std::sin(angle) * inner));
        const qreal middle = (inner + outer) / 2;
        fibre.quadTo(std::cos(angle + bend) * middle, std::sin(angle + bend) * middle,
                     std::cos(angle) * outer, std::sin(angle) * outer);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(alpha(color, 0.35 + 0.5 * seeded.generateDouble()), r * 0.016, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(fibre);
    }
    p.setPen(QPen(alpha(Void, 0.9), r * 0.05));
    p.drawEllipse(QPointF(0, 0), r * 0.98, r * 0.98);
}

// Everything that stays still is drawn once and reused every frame.
void EyeCreature::rebuildLayers(qreal ratio) {
    m_layerRatio = ratio;
    m_layerGlow = glow();
    rebuildIris(ratio);
    const qreal w = m_halfWidth;
    auto layer = [ratio](qreal halfSize) {
        const int pixels = qCeil(halfSize * 2 * ratio);
        QPixmap result(pixels, pixels);
        result.setDevicePixelRatio(ratio);
        result.fill(Qt::transparent);
        return result;
    };

    m_socket = layer(w * 1.56);
    {
        QPainter p(&m_socket);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(w * 1.56, w * 1.56);
        if (m_aura) halo(p, QPointF(0, 0), w * 1.55, Acid, 0.17);
        const QPainterPath resting = lids(1.0).translated(-m_center);
        for (int i = 1; i <= 3; ++i) {      // folds of skin
            QTransform larger;
            larger.scale(1.0 + i * 0.05, 1.0 + i * 0.11);
            p.strokePath(larger.map(resting), QPen(alpha(Violet, 0.85 - i * 0.2), qMax(1.2, w * 0.012)));
        }
    }

    m_ball = layer(w);
    QPainter p(&m_ball);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(w, w);
    QRadialGradient ball(QPointF(0, 0), w);
    ball.setColorAt(0.0, QColor(0x6B, 0x45, 0xA8));
    ball.setColorAt(0.7, QColor(0x2F, 0x18, 0x55));
    ball.setColorAt(1.0, Void);
    p.fillRect(QRectF(-w, -w, 2 * w, 2 * w), ball);
    QRandomGenerator seeded(7);
    for (int i = 0; i < 14; ++i) {          // veins creep in from both corners
        const int sign = i % 2 ? 1 : -1;
        const qreal y = (seeded.generateDouble() - 0.5) * w * 0.55;
        QPainterPath vein(QPointF(sign * w, y * 0.25));
        vein.cubicTo(sign * w * 0.85, y, sign * w * 0.72, y * 0.3,
                     sign * w * (0.5 + 0.12 * seeded.generateDouble()), y * 1.1);
        p.strokePath(vein, QPen(alpha(Pink, 0.55), w * 0.009, Qt::SolidLine, Qt::RoundCap));
    }
}

void EyeCreature::paint(QPainter& p, qreal ratio) {
    if (m_socket.isNull() || !qFuzzyCompare(ratio, m_layerRatio) || !qFuzzyCompare(1 + glow(), 1 + m_layerGlow))
        rebuildLayers(ratio);
    const qreal w = m_halfWidth;
    const QPainterPath outline = lids(m_lid);

    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawPixmap(m_center - QPointF(w * 1.56, w * 1.56), m_socket);

    p.save();
    p.setClipPath(outline);
    p.drawPixmap(m_center - QPointF(w, w), m_ball);

    const QPointF pupil = pupilCenter();
    const qreal irisSize = m_iris.width() / ratio;
    p.drawPixmap(QPointF(pupil.x() - irisSize / 2, pupil.y() - irisSize / 2), m_iris);

    // A square pupil: one cell of a game board, showing the chosen game
    const qreal side = pupilSize();
    const QRectF cell(pupil.x() - side / 2, pupil.y() - side / 2, side, side);
    p.setPen(QPen(alpha(Acid, 0.9), qMax(1.5, w * 0.012)));
    p.setBrush(Void);
    p.drawRoundedRect(cell, side * 0.2, side * 0.2);
    if (!m_icon.isNull()) p.drawPixmap(cell, m_icon, QRectF(m_icon.rect()));

    // Shadow of the upper lid
    QLinearGradient shade(m_center.x(), m_center.y() - w * kTop * m_lid, m_center.x(), m_center.y() - w * kTop * m_lid * 0.45);
    shade.setColorAt(0, alpha(Void, 0.85));
    shade.setColorAt(1, alpha(Void, 0));
    p.fillRect(outline.boundingRect(), shade);
    p.restore();

    neon(p, outline, Acid, qMax(2.0, w * 0.022));
    p.restore();
}
