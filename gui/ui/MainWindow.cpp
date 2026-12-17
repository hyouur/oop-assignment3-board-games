#include "MainWindow.h"
#include "HomeScreen.h"
#include "PlayScreen.h"
#include "SettingsPanel.h"
#include "Theme.h"
#include "../core/AppSettings.h"
#include "../core/GameSelection.h"
#include <QKeyEvent>
#include <QMessageBox>
#include <QPainter>
#include <QStackedLayout>
#include <QVariantAnimation>
#include <cmath>
#include <memory>

// --------------------------------------------------------- SwallowTransition

SwallowTransition::SwallowTransition(QWidget* parent) : QWidget(parent) { hide(); }

void SwallowTransition::run(const QPointF& from, qreal startSize, std::function<void()> atDarkest) {
    if (isVisible()) return;
    m_from = from;
    m_startSize = startSize;
    m_progress = 0;
    resize(parentWidget()->size());
    show();
    raise();
    setFocus();          // ignore keys until the next screen is ready

    auto* animation = new QVariantAnimation(this);
    animation->setDuration(820);
    animation->setStartValue(0.0);
    animation->setEndValue(2.0);
    auto pending = std::make_shared<std::function<void()>>(std::move(atDarkest));
    connect(animation, &QVariantAnimation::valueChanged, this, [this, pending](const QVariant& v) {
        m_progress = v.toReal();
        if (m_progress >= 1.0 && *pending) {
            auto action = std::move(*pending);
            *pending = nullptr;
            action();
            raise();
        }
        update();
    });
    connect(animation, &QVariantAnimation::finished, this, &QWidget::hide);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void SwallowTransition::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (m_progress >= 1.0) {
        p.fillRect(rect(), Theme::alpha(Theme::Void, 2.0 - m_progress));
        return;
    }
    const qreal ease = m_progress * m_progress * m_progress;
    const qreal size = m_startSize + ease * std::hypot(width(), height()) * 2.4;
    QPainterPath mouth;
    mouth.addRoundedRect(QRectF(m_from.x() - size / 2, m_from.y() - size / 2, size, size), size * 0.2, size * 0.2);
    p.fillPath(mouth, Theme::Void);
    Theme::neon(p, mouth, Theme::Acid, 3 + 7 * m_progress);
}

// ---------------------------------------------------------------- MainWindow

MainWindow::MainWindow(GameSelection* selection, AppSettings* settings, QWidget* parent)
    : QWidget(parent), m_selection(selection), m_settings(settings) {
    setWindowTitle(QStringLiteral("BLINK"));
    setMinimumSize(760, 560);
    setStyleSheet(Theme::styleSheet());

    // Runs before the screens hear about a change, so they repaint with it.
    auto applyGlow = [this] { Theme::setGlow(m_settings->glowPercent() / 100.0); };
    applyGlow();
    connect(m_settings, &AppSettings::changed, this, applyGlow);

    m_home = new HomeScreen(selection, settings);
    m_play = new PlayScreen(settings);
    m_screens = new QStackedLayout(this);
    m_screens->setContentsMargins(0, 0, 0, 0);
    m_screens->addWidget(m_home);
    m_screens->addWidget(m_play);
    m_settingsPanel = new SettingsPanel(settings, this);
    m_transition = new SwallowTransition(this);

    connect(m_selection, &GameSelection::launchRequested, this, &MainWindow::launchSelected);
    connect(m_home, &HomeScreen::settingsRequested, m_settingsPanel, &SettingsPanel::open);
    connect(m_home, &HomeScreen::exitRequested, this, &QWidget::close);
    connect(m_settingsPanel, &SettingsPanel::closed, m_home, &HomeScreen::focusSelection);
    connect(m_settingsPanel, &SettingsPanel::fullScreenToggled, this, &MainWindow::setFullScreen);
    connect(m_play, &PlayScreen::restartRequested, this, &MainWindow::startSession);
    connect(m_play, &PlayScreen::homeRequested, this, &MainWindow::goHome);
}

bool MainWindow::startSession() {
    QString error;
    auto session = GameSessionFactory::create(m_selection->game().id, m_selection->opponent(),
                                              m_settings->playerOne(), m_settings->playerTwo(), &error);
    if (!session) {
        QMessageBox::warning(this, windowTitle(), error);
        return false;
    }
    m_play->start(m_selection->game(), std::move(session));
    return true;
}

void MainWindow::launchSelected() {
    if (m_transition->isVisible() || m_screens->currentWidget() == m_play) return;
    if (!startSession()) return;
    auto open = [this] {
        m_screens->setCurrentWidget(m_play);
        m_play->setFocus();
    };
    if (m_settings->motionEnabled()) m_transition->run(m_home->pupilCenter(), m_home->pupilSize(), open);
    else open();
}

void MainWindow::goHome() {
    if (m_transition->isVisible()) return;
    auto open = [this] {
        m_play->stop();
        m_screens->setCurrentWidget(m_home);
    };
    if (m_settings->motionEnabled()) m_transition->run(QRectF(rect()).center(), 0, open);
    else open();
}

void MainWindow::setFullScreen(bool on) { on ? showFullScreen() : showNormal(); }

void MainWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    m_settingsPanel->resize(size());
    m_transition->resize(size());
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_F11) setFullScreen(!isFullScreen());
    else QWidget::keyPressEvent(event);
}
