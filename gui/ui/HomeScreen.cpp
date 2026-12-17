#include "HomeScreen.h"
#include "GameIcon.h"
#include "GamePanel.h"
#include "GamePod.h"
#include "NeonButton.h"
#include "Theme.h"
#include "../core/AppSettings.h"
#include "../core/GameCatalog.h"
#include "../core/GameSelection.h"
#include <QCursor>
#include <QPainter>
#include <cmath>

using namespace Theme;

namespace { constexpr qreal kTau = 6.28318530718; }

HomeScreen::HomeScreen(GameSelection* selection, AppSettings* settings, QWidget* parent)
    : QWidget(parent), m_selection(selection), m_settings(settings) {
    const auto& games = GameCatalog::games();
    for (int i = 0; i < games.size(); ++i) {
        auto* pod = new GamePod(games[i], this);
        connect(pod, &GamePod::clicked, this, [this, i] { m_selection->select(i); });
        connect(pod, &GamePod::launchRequested, m_selection, &GameSelection::launch);
        connect(pod, &GamePod::stepRequested, this, [this](int direction) {
            direction > 0 ? m_selection->selectNext() : m_selection->selectPrevious();
            focusSelection();
        });
        m_pods << pod;
    }
    m_panel = new GamePanel(selection, this);
    connect(m_panel, &GamePanel::settingsRequested, this, &HomeScreen::settingsRequested);
    connect(m_panel, &GamePanel::exitRequested, this, &HomeScreen::exitRequested);

    // The eye has opinions about the buttons.
    auto mood = [this](EyeCreature::Mood onHover) {
        return [this, onHover](bool hovered) {
            m_eye.setMood(hovered ? onHover : EyeCreature::Mood::Calm);
            if (!m_timer.isActive()) pose();
        };
    };
    connect(m_panel->startButton(), &NeonButton::hoverChanged, this, mood(EyeCreature::Mood::Excited));
    connect(m_panel->exitButton(), &NeonButton::hoverChanged, this, mood(EyeCreature::Mood::Sleepy));

    connect(m_selection, &GameSelection::selectionChanged, this, &HomeScreen::syncSelection);
    connect(m_settings, &AppSettings::changed, this, &HomeScreen::applySettings);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(28);
    connect(&m_timer, &QTimer::timeout, this, &HomeScreen::tick);
    syncSelection();
}

void HomeScreen::focusSelection() { m_pods[m_selection->index()]->setFocus(Qt::OtherFocusReason); }

void HomeScreen::applySettings() {
    for (GamePod* pod : m_pods) pod->refreshIcon();
    const bool run = isVisible() && m_settings->motionEnabled();
    if (run && !m_timer.isActive()) { m_clock.start(); m_timer.start(); }
    if (!run) m_timer.stop();
    syncSelection();
}

void HomeScreen::syncSelection() {
    m_pods[m_selection->index()]->setChecked(true);
    const int size = qMax(16, int(m_eye.halfWidth() * 0.6));
    m_eye.setPupilIcon(GameIcon::pixmap(m_selection->game().id, size, devicePixelRatioF() * 1.2));
    m_eye.blink();
    m_mouseRest = 10;               // look at the new game at once
    if (!m_timer.isActive()) pose();
    update();
}

void HomeScreen::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    m_eye.setMood(EyeCreature::Mood::Calm);
    applySettings();
    focusSelection();
}

void HomeScreen::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    m_timer.stop();
}

void HomeScreen::pose() {
    m_eye.lookAt(m_pods[m_selection->index()]->capsuleCenter());
    m_eye.settle();
    update();
}

void HomeScreen::tick() {
    const qreal dt = qMin(0.1, m_clock.restart() / 1000.0);
    m_time += dt;

    const QPoint mouse = QCursor::pos();
    m_mouseRest = mouse == m_lastMouse ? m_mouseRest + dt : 0;
    m_lastMouse = mouse;

    QPointF target = m_pods[m_selection->index()]->capsuleCenter();
    bool hovering = false;
    for (GamePod* pod : m_pods)
        if (pod->isHot()) { target = pod->capsuleCenter(); hovering = true; }
    if (!hovering && m_mouseRest < 2.5) target = mapFromGlobal(mouse);
    m_eye.lookAt(target);
    m_eye.advance(dt);
    update(m_stage);                // the text panel does not need repainting
}

void HomeScreen::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    const qreal w = width(), h = height();
    const bool tall = w < h * 1.02;
    QRectF stage;

    if (tall) {
        const qreal panelHeight = qBound(250.0, h * 0.34, 400.0);
        const qreal side = qBound(20.0, w * 0.045, 60.0);
        m_panel->arrange(qBound(0.62, qMin(w / 980, panelHeight / 350), 1.1), true);
        m_panel->setGeometry(int(side), int(h - panelHeight - 14), int(w - 2 * side), int(panelHeight));
        stage = QRectF(0, 0, w, h - panelHeight - 14);
    } else {
        const qreal margin = qBound(18.0, w * 0.034, 64.0);
        const qreal panelWidth = qBound(270.0, w * 0.30, 470.0);
        m_panel->arrange(qBound(0.60, qMin(h / 800, panelWidth / 370), 1.35), false);
        m_panel->setGeometry(int(w - panelWidth - margin), int(h * 0.045), int(panelWidth), int(h * 0.91));
        stage = QRectF(0, 0, w - panelWidth - margin, h);
    }

    m_stage = stage.toAlignedRect();

    // Games sit on an ellipse around the eye.
    const qreal diameter = qBound(50.0, qMin(stage.width() / 7.6, stage.height() / 8.0), 128.0);
    const int labelPixels = qBound(13, int(diameter * 0.23), 26);
    const qreal radiusX = stage.width() / 2 - diameter * 0.67 - 12;
    const qreal radiusY = stage.height() / 2 - diameter * 0.67 - labelPixels * 1.3 - 6;
    const QPointF center = stage.center();
    m_eye.setGeometry(center, qMax(60.0, qMin(qMin(radiusX - diameter * 0.95, radiusX * 0.66), (radiusY - diameter * 0.85) / 0.70)));

    const int count = m_pods.size();
    for (int i = 0; i < count; ++i) {
        const qreal angle = -kTau / 4 + i * kTau / count;
        m_pods[i]->place(center + QPointF(std::cos(angle) * radiusX, std::sin(angle) * radiusY),
                         int(diameter), labelPixels, std::sin(angle) < -0.3);
    }
    m_backdrop = QPixmap();
    syncSelection();
}

// The creature's skin: wrinkles spreading out from the eye. Drawn once.
void HomeScreen::rebuildBackdrop() {
    const qreal ratio = devicePixelRatioF();
    m_backdrop = QPixmap(size() * ratio);
    m_backdrop.setDevicePixelRatio(ratio);
    m_backdrop.fill(Void);
    QPainter p(&m_backdrop);
    p.setRenderHint(QPainter::Antialiasing);
    const QPointF center = m_eye.center();
    const qreal reach = std::hypot(width(), height());

    QRadialGradient light(center, reach * 0.72);
    light.setColorAt(0.0, QColor(0x3A, 0x1E, 0x66));
    light.setColorAt(0.35, QColor(0x22, 0x12, 0x3E));
    light.setColorAt(0.75, Skin);
    light.setColorAt(1.0, Void);
    p.fillRect(rect(), light);

    const qreal first = m_eye.halfWidth() * 1.12;
    const qreal gap = qMax(13.0, m_eye.halfWidth() * 0.105);
    for (int i = 0; first + i * gap < reach; ++i) {
        const qreal radius = first + i * gap;
        const qreal flat = 0.70 + 0.30 * qMin(1.0, i * gap / (m_eye.halfWidth() * 2));
        QPainterPath wrinkle;
        for (int s = 0; s <= 180; ++s) {
            const qreal a = s * kTau / 180;
            const qreal wobble = radius * 0.022 * std::sin(5 * a + i * 0.32) + radius * 0.016 * std::sin(11 * a - i * 0.21)
                               + radius * 0.02 * std::sin(3 * a + 1.3);
            const QPointF point = center + QPointF(std::cos(a) * (radius + wobble), std::sin(a) * (radius + wobble) * flat);
            s ? wrinkle.lineTo(point) : wrinkle.moveTo(point);
        }
        p.setPen(QPen(alpha(i % 5 == 0 ? Lilac : Violet, i % 5 == 0 ? 0.17 : 0.34), i % 5 == 0 ? 1.2 : 2.2));
        p.drawPath(wrinkle);
    }

    // Calm the skin behind the text.
    const QRectF panel = QRectF(m_panel->geometry()).adjusted(-60, -40, 60, 40);
    const bool tall = m_panel->geometry().left() < width() / 4;
    QLinearGradient calm(tall ? panel.topLeft() : panel.topLeft(), tall ? panel.bottomLeft() : panel.topRight());
    calm.setColorAt(0, alpha(Void, 0));
    calm.setColorAt(0.3, alpha(Void, 0.72));
    calm.setColorAt(1, alpha(Void, 0.82));
    p.fillRect(tall ? QRectF(0, panel.top(), width(), height()) : QRectF(panel.left(), 0, width(), height()), calm);
}

QPainterPath HomeScreen::nerve(int index) const {
    const QPointF end = m_pods[index]->capsuleCenter();
    const QPointF from = end - m_eye.center();
    const QPointF start = m_eye.rim(std::atan2(from.y(), from.x()));
    const QPointF span = end - start;
    const QPointF side(-span.y(), span.x());
    const qreal sway = 0.20 * std::sin(m_time * 1.1 + index * 1.7);
    QPainterPath path(start);
    path.cubicTo(start + span * 0.33 + side * (0.16 + sway), start + span * 0.66 - side * (0.16 + sway), end);
    return path;
}

void HomeScreen::paintNerves(QPainter& p) const {
    for (int i = 0; i < m_pods.size(); ++i) {
        if (i == m_selection->index()) continue;
        const QPainterPath path = nerve(i);
        const bool hot = m_pods[i]->isHot() || m_pods[i]->hasFocus();
        p.strokePath(path, QPen(alpha(Void, 0.6), 7, Qt::SolidLine, Qt::RoundCap));
        p.strokePath(path, QPen(hot ? Cyan : mix(Violet, Lilac, 0.35), hot ? 3 : 2.4, Qt::SolidLine, Qt::RoundCap));
    }
    const QPainterPath path = nerve(m_selection->index());
    neon(p, path, Acid, 3.4);
    for (int k = 0; k < 3; ++k) {   // food travelling to the eye
        const qreal t = 1.0 - std::fmod(m_time * 0.55 + k / 3.0, 1.0);
        const QPointF point = path.pointAtPercent(t);
        halo(p, point, 13, Acid, 0.8);
        p.setPen(Qt::NoPen);
        p.setBrush(Text);
        p.drawRoundedRect(QRectF(point.x() - 4, point.y() - 4, 8, 8), 2, 2);
    }
}

void HomeScreen::paintEvent(QPaintEvent*) {
    if (m_backdrop.isNull()) rebuildBackdrop();
    QPainter p(this);
    p.drawPixmap(0, 0, m_backdrop);
    p.setRenderHint(QPainter::Antialiasing);
    paintNerves(p);
    m_eye.paint(p, devicePixelRatioF());
}
