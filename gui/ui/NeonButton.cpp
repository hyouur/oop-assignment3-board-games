#include "NeonButton.h"
#include "Theme.h"
#include <QEvent>
#include <QPainter>

using namespace Theme;

NeonButton::NeonButton(const QString& text, Style style, QWidget* parent)
    : QAbstractButton(parent), m_style(style) {
    setText(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setCheckable(style == Chip);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_heatAnimation.setDuration(130);
    connect(&m_heatAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_heat = v.toReal();
        update();
    });
}

void NeonButton::setTextSize(int pixels) {
    m_pixels = pixels;
    updateGeometry();
    update();
}

QSize NeonButton::sizeHint() const {
    const QFontMetrics metrics(m_style == Chip ? body(m_pixels, true) : display(m_pixels));
    const qreal tall = m_style == Primary ? 2.35 : 2.3;
    return { metrics.horizontalAdvance(text()) + int(m_pixels * (m_style == Chip ? 1.5 : 2.6)), int(m_pixels * tall) };
}

void NeonButton::animateTo(qreal value) {
    m_heatAnimation.stop();
    m_heatAnimation.setStartValue(m_heat);
    m_heatAnimation.setEndValue(value);
    m_heatAnimation.start();
}

bool NeonButton::event(QEvent* event) {
    if (event->type() == QEvent::HoverEnter && isEnabled()) { animateTo(1); emit hoverChanged(true); }
    if (event->type() == QEvent::HoverLeave) { animateTo(0); emit hoverChanged(false); }
    if (event->type() == QEvent::Hide) { m_heatAnimation.stop(); m_heat = 0; }
    return QAbstractButton::event(event);
}

void NeonButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal margin = m_style == Primary ? 7 : 4;
    QRectF area = QRectF(rect()).adjusted(margin, margin, -margin, -margin);
    if (isDown()) area.adjust(2, 2, -2, -1);
    const qreal tip = m_style == Chip ? area.height() * 0.22 : area.height() * 0.42;
    const QPainterPath shape = lens(area, tip);
    const bool chosen = m_style == Chip && isChecked();
    const qreal heat = isEnabled() ? m_heat : 0;
    QColor ink = Text;

    if (m_style == Primary) {
        p.setPen(Qt::NoPen);
        for (int i = 3; i >= 1; --i) {
            const QPen aura(alpha(Acid, (0.06 + 0.10 * heat) * glow()), i * 4.2);
            p.strokePath(shape, aura);
        }
        p.fillPath(shape, isDown() ? mix(Acid, Void, 0.22) : mix(Acid, QColor(Qt::white), heat * 0.35));
        ink = Void;
    } else if (chosen) {
        p.fillPath(shape, mix(Coal, Acid, 0.16));
        neon(p, shape, Acid, 2, 0.8);
        ink = Acid;
    } else {
        p.fillPath(shape, alpha(mix(Coal, Violet, heat * 0.7), isEnabled() ? 0.95 : 0.4));
        p.strokePath(shape, QPen(isEnabled() ? mix(Lilac, Cyan, heat) : alpha(Lilac, 0.35), 1.6));
        ink = isEnabled() ? mix(Text, Cyan, heat * 0.5) : alpha(Muted, 0.55);
    }

    if (hasFocus()) {
        const QRectF ring = area.adjusted(4, 4, -4, -4);
        p.strokePath(lens(ring, tip * 0.9), QPen(m_style == Primary ? Void : Text, 1.6, Qt::DotLine));
    }

    p.setFont(m_style == Chip ? body(m_pixels, true) : display(m_pixels));
    p.setPen(ink);
    p.drawText(area, Qt::AlignCenter | Qt::TextDontClip, text());
}
