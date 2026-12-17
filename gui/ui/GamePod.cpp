#include "GamePod.h"
#include "GameIcon.h"
#include "Theme.h"
#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

using namespace Theme;

GamePod::GamePod(const GameInfo& game, QWidget* parent)
    : QAbstractButton(parent), m_game(game) {
    setText(game.name);
    setToolTip(game.summary);
    setCheckable(true);
    setAutoExclusive(true);              // only one game is chosen at a time
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    m_heatAnimation.setDuration(140);
    connect(&m_heatAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_heat = v.toReal();
        update();
    });
    connect(this, &QAbstractButton::toggled, this, [this] { update(); });
}

void GamePod::place(const QPointF& center, int diameter, int labelPixels, bool labelAbove) {
    m_diameter = diameter;
    m_labelPixels = labelPixels;
    m_labelAbove = labelAbove;

    const QFontMetrics metrics(display(labelPixels));
    const int labelWidth = metrics.horizontalAdvance(m_game.name) + labelPixels;
    const int w = qMax(int(diameter * 1.5), labelWidth);
    const int h = int(diameter * 1.3) + int(labelPixels * 1.6);
    resize(w, h);
    move((center - localCenter()).toPoint());
    m_icon = QPixmap();
    m_drawnState.clear();
    update();
}

// Centre of the round capsule inside this widget.
QPointF GamePod::localCenter() const {
    const qreal glowRoom = m_diameter * 0.15;
    const qreal labelRoom = m_labelPixels * 1.6;
    const qreal y = m_labelAbove ? labelRoom + glowRoom + m_diameter / 2.0 : glowRoom + m_diameter / 2.0;
    return { width() / 2.0, y };
}

QPointF GamePod::capsuleCenter() const { return QPointF(pos()) + localCenter(); }

QPainterPath GamePod::capsule(qreal radius) const {
    QPainterPath path;
    path.addEllipse(localCenter(), radius, radius);
    return path;
}

bool GamePod::hitButton(const QPoint& point) const {
    return capsule(m_diameter / 2.0 + 4).contains(point);
}

bool GamePod::event(QEvent* event) {
    auto heatTo = [this](qreal value) {
        m_heatAnimation.stop();
        m_heatAnimation.setStartValue(m_heat);
        m_heatAnimation.setEndValue(value);
        m_heatAnimation.start();
    };
    switch (event->type()) {
    case QEvent::HoverEnter: m_hot = true;  heatTo(1); break;
    case QEvent::HoverLeave: m_hot = false; heatTo(hasFocus() ? 0.6 : 0); break;
    case QEvent::FocusIn:    heatTo(qMax<qreal>(m_heat, 0.6)); break;
    case QEvent::FocusOut:   heatTo(m_hot ? 1 : 0); break;
    case QEvent::Hide:       m_heatAnimation.stop(); m_heat = 0; m_hot = false; break;
    default: break;
    }
    return QAbstractButton::event(event);
}

void GamePod::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: emit launchRequested(); return;
    case Qt::Key_Left:
    case Qt::Key_Up:    emit stepRequested(-1); return;
    case Qt::Key_Right:
    case Qt::Key_Down:  emit stepRequested(1); return;
    default: QAbstractButton::keyPressEvent(event);
    }
}

void GamePod::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && hitButton(event->pos())) emit launchRequested();
    else QAbstractButton::mouseDoubleClickEvent(event);
}

void GamePod::paintEvent(QPaintEvent*) {
    const qreal ratio = devicePixelRatioF();
    // Redraw only when something that changes the picture has changed.
    const QString state = QStringLiteral("%1|%2|%3|%4|%5|%6|%7")
        .arg(isChecked()).arg(qRound(m_heat * 24)).arg(hasFocus()).arg(isDown())
        .arg(width()).arg(height()).arg(ratio) + QString::number(glow());
    if (m_drawing.isNull() || state != m_drawnState) {
        m_drawing = QPixmap(size() * ratio);
        m_drawing.setDevicePixelRatio(ratio);
        m_drawing.fill(Qt::transparent);
        QPainter canvas(&m_drawing);
        canvas.setRenderHint(QPainter::Antialiasing);
        draw(canvas);
        m_drawnState = state;
    }
    QPainter p(this);
    p.drawPixmap(0, 0, m_drawing);
}

void GamePod::draw(QPainter& p) const {
    const QPointF c = localCenter();
    const qreal r = m_diameter / 2.0 - (isDown() ? 2 : 0);
    const bool chosen = isChecked();
    const QColor ring = chosen ? Acid : mix(Lilac, Cyan, m_heat);

    // Light around the capsule when it is chosen or hovered.
    if (chosen || m_heat > 0.01)
        halo(p, c, r * 1.55, ring, (chosen ? 0.45 : 0.30 * m_heat) * glow());

    // The capsule itself.
    p.setPen(Qt::NoPen);
    p.setBrush(chosen ? mix(Coal, Acid, 0.10) : mix(Coal, Violet, m_heat * 0.55));
    p.drawPath(capsule(r));
    if (chosen) neon(p, capsule(r), Acid, 2.6, 0.9);
    else p.strokePath(capsule(r), QPen(alpha(ring, 0.65 + 0.35 * m_heat), 1.8));

    // Icon in the middle.
    if (m_icon.isNull())
        const_cast<GamePod*>(this)->m_icon = GameIcon::pixmap(m_game.id, int(m_diameter * 0.92), devicePixelRatioF());
    const QSizeF iconSize = QSizeF(m_icon.size()) / m_icon.devicePixelRatio();
    p.drawPixmap(QPointF(c.x() - iconSize.width() / 2, c.y() - iconSize.height() / 2), m_icon);

    // Keyboard focus ring.
    if (hasFocus()) p.strokePath(capsule(r + 5), QPen(alpha(Text, 0.7), 1.4, Qt::DotLine));

    // Name of the game, above or below the capsule.
    const qreal labelHeight = m_labelPixels * 1.5;
    const qreal top = m_labelAbove ? c.y() - r - m_diameter * 0.12 - labelHeight : c.y() + r + m_diameter * 0.12;
    p.setFont(display(m_labelPixels));
    p.setPen(chosen ? Acid : mix(Muted, Text, m_heat));
    p.drawText(QRectF(0, top, width(), labelHeight), Qt::AlignCenter | Qt::TextDontClip, m_game.name);
}
