#include "PlayScreen.h"
#include "BoardView.h"
#include "GameIcon.h"
#include "NeonButton.h"
#include "Theme.h"
#include "TokenPad.h"
#include "../core/AppSettings.h"
#include <QBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>

using namespace Theme;

// ---------------------------------------------------------------- WatcherEye

WatcherEye::WatcherEye(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(56);
    setMaximumHeight(170);
    m_eye.setAura(false);
    m_timer.setInterval(33);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_eye.advance(qMin(0.1, m_clock.restart() / 1000.0));
        update();
    });
}

void WatcherEye::setMotion(bool enabled) {
    m_motion = enabled;
    if (enabled && isVisible()) { m_clock.start(); m_timer.start(); }
    else m_timer.stop();
}

void WatcherEye::lookAtGlobal(const QPoint& point) {
    m_eye.lookAt(mapFromGlobal(point));
    if (!m_motion) m_eye.settle();
    update();
}

void WatcherEye::paintEvent(QPaintEvent*) {
    QPainter p(this);
    m_eye.paint(p, devicePixelRatioF());
}

void WatcherEye::resizeEvent(QResizeEvent*) {
    m_eye.setGeometry(QRectF(rect()).center(), qMin(width() * 0.30, height() * 0.62));
}

void WatcherEye::showEvent(QShowEvent*) { setMotion(m_motion); }
void WatcherEye::hideEvent(QHideEvent*) { m_timer.stop(); }

// ---------------------------------------------------------------- PlayScreen

PlayScreen::PlayScreen(AppSettings* settings, QWidget* parent) : QWidget(parent), m_settings(settings) {
    setFocusPolicy(Qt::StrongFocus);
    m_board = new BoardView;
    m_watcher = new WatcherEye;
    m_side = new QWidget;

    auto label = [](const QColor& color, const QFont& font) {
        auto* result = new QLabel;
        result->setFont(font);
        result->setWordWrap(true);
        result->setStyleSheet(QStringLiteral("color: %1;").arg(color.name()));
        return result;
    };
    m_name = label(Text, display(46));
    m_status = label(Acid, display(34));
    m_hint = label(Muted, body(15));
    for (QLabel*& player : m_players) {
        player = label(Text, body(17, true));
        player->setWordWrap(false);
        player->setTextFormat(Qt::PlainText);
        player->setMinimumHeight(44);
    }
    m_status->setTextFormat(Qt::PlainText);
    m_pad = new TokenPad;
    m_restart = new NeonButton(QStringLiteral("New round"), NeonButton::Outline);
    m_home = new NeonButton(QStringLiteral("Home"), NeonButton::Outline);
    for (NeonButton* button : { m_restart, m_home }) button->setTextSize(22);

    auto* side = new QVBoxLayout(m_side);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(9);
    side->addWidget(m_watcher, 1);
    side->addWidget(m_name);
    side->addWidget(m_players[0]);
    side->addWidget(m_players[1]);
    side->addWidget(m_status);
    side->addWidget(m_hint);
    side->addWidget(m_pad);
    side->addStretch(1);
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(6);
    buttons->addWidget(m_restart);
    buttons->addWidget(m_home);
    side->addLayout(buttons);

    m_layout = new QBoxLayout(QBoxLayout::LeftToRight, this);
    m_layout->addWidget(m_side);
    m_layout->addWidget(m_board, 1);

    m_computerDelay.setSingleShot(true);      // a short pause feels like thinking
    connect(&m_computerDelay, &QTimer::timeout, this, [this] { if (m_session) m_session->playComputerTurn(); });
    m_hintTimer.setSingleShot(true);
    connect(&m_hintTimer, &QTimer::timeout, this, [this] { showHint(m_game.controls, false); });
    connect(m_pad, &TokenPad::chosen, this, [this](const QString& token) {
        if (m_session) m_session->setToken(token);
        m_board->setFocus();
    });
    connect(m_restart, &NeonButton::clicked, this, &PlayScreen::restartRequested);
    connect(m_home, &NeonButton::clicked, this, &PlayScreen::homeRequested);
}

void PlayScreen::start(const GameInfo& game, std::unique_ptr<GameSession> session) {
    stop();
    m_game = game;
    m_session = std::move(session);
    m_name->setText(game.name);
    m_watcher->eye().setPupilIcon(GameIcon::pixmap(game.id, 64, devicePixelRatioF()));
    m_board->setDropMode(game.id == GameId::FourInRow);
    m_board->setSession(m_session.get(), m_settings->motionEnabled());
    m_watcher->setMotion(m_settings->motionEnabled());
    m_watcher->eye().setMood(EyeCreature::Mood::Calm);
    connect(m_session.get(), &GameSession::changed, this, &PlayScreen::refresh);
    connect(m_session.get(), &GameSession::rejected, this, [this](const QString& reason) { showHint(reason, true); });
    showHint(game.controls, false);
    refresh();
    m_board->setFocus();
}

void PlayScreen::stop() {
    m_computerDelay.stop();
    m_hintTimer.stop();
    m_board->setSession(nullptr, false);
    m_session.reset();
}

void PlayScreen::showHint(const QString& text, bool warning) {
    m_hint->setText(text);
    m_hint->setStyleSheet(QStringLiteral("color: %1;").arg((warning ? QColor(0xFF, 0xC2, 0x4A) : Muted).name()));
    if (warning) m_hintTimer.start(2600);
}

void PlayScreen::refresh() {
    const QVector<int> scores = m_session->scores();
    const bool finished = m_session->isFinished();
    const int active = finished ? m_session->winner() : m_session->currentSide();

    for (int s = 0; s < 2; ++s) {
        QString text = QStringLiteral("%1   %2").arg(m_session->sideMark(s), m_session->playerName(s));
        if (m_game.id == GameId::Word) text = m_session->playerName(s);
        if (m_game.id == GameId::Numerical)
            text = QStringLiteral("%1 (%2)").arg(m_session->playerName(s), s == 0 ? QStringLiteral("odd") : QStringLiteral("even"));
        if (!scores.isEmpty()) text += QStringLiteral("   Score: %1").arg(scores[s]);
        m_players[s]->setText(text);
        const bool on = s == active;
        m_players[s]->setStyleSheet(QStringLiteral(
            "color: %1; background: %2; border: 2px solid %3; border-radius: 12px; padding: 4px 14px;")
            .arg(on ? Void.name() : side(s).name(), on ? side(s).name() : Coal.name(), side(s).name()));
    }

    if (finished) {
        m_status->setText(m_session->winner() < 0 ? QStringLiteral("It's a draw!")
                          : QStringLiteral("%1 wins!").arg(m_session->playerName(m_session->winner())));
        m_watcher->eye().setMood(m_session->winner() < 0 ? EyeCreature::Mood::Sleepy : EyeCreature::Mood::Excited);
        m_hintTimer.stop();
        showHint(m_game.goal, false);
    } else if (m_session->isComputerTurn()) {
        m_status->setText(QStringLiteral("Computer is thinking…"));
        m_computerDelay.start(m_settings->motionEnabled() ? 420 : 60);
    } else {
        m_status->setText(QStringLiteral("%1's turn").arg(m_session->playerName(m_session->currentSide())));
    }

    m_pad->setVisible(m_game.id == GameId::Word || m_game.id == GameId::Numerical);
    m_pad->setTokens(m_session->tokens(), m_session->token(), side(m_session->currentSide()));
    if (m_session->lastMove().x() >= 0)
        m_watcher->lookAtGlobal(m_board->mapToGlobal(m_board->cellCenter(m_session->lastMove()).toPoint()));
}

void PlayScreen::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    const bool tall = width() < height() * 0.95;
    const int margin = qBound(32, width() / 30, 60);
    m_layout->setContentsMargins(margin, margin * 4 / 5, margin, margin * 4 / 5);
    m_layout->setSpacing(margin);
    m_layout->setDirection(tall ? QBoxLayout::BottomToTop : QBoxLayout::RightToLeft);
    m_side->setMinimumWidth(0);
    m_side->setMaximumWidth(tall ? QWIDGETSIZE_MAX : qBound(290, int(width() * 0.29), 420));
    if (!tall) m_side->setMinimumWidth(m_side->maximumWidth());

    // Short windows get tighter text so the letter pad still fits.
    const bool compact = !tall && height() < 700;
    m_name->setFont(display(compact ? 34 : 46));
    m_status->setFont(display(compact ? 26 : 34));
    m_hint->setFont(body(compact ? 13 : 15));
    for (QLabel* player : m_players) player->setMinimumHeight(compact ? 36 : 44);
    m_side->layout()->setSpacing(compact ? 5 : 9);
    m_watcher->setVisible(!tall && height() >= 700);
    m_backdrop = QPixmap();
}

void PlayScreen::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) { emit homeRequested(); return; }
    const QString typed = event->text().toUpper();
    if (m_session && m_session->tokens().contains(typed) && !typed.isEmpty()) { m_session->setToken(typed); return; }
    QWidget::keyPressEvent(event);
}

// Inside the pupil: darkness, with the iris visible all around the edge.
void PlayScreen::paintEvent(QPaintEvent*) {
    if (m_backdrop.isNull()) {
        const qreal ratio = devicePixelRatioF();
        m_backdrop = QPixmap(size() * ratio);
        m_backdrop.setDevicePixelRatio(ratio);
        m_backdrop.fill(Void);
        QPainter p(&m_backdrop);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF center = QRectF(rect()).center();
        const qreal reach = std::hypot(width(), height()) / 2;
        QRadialGradient glowing(center, reach);
        glowing.setColorAt(0.0, Skin);
        glowing.setColorAt(0.62, Void);
        glowing.setColorAt(1.0, mix(Void, Acid, 0.10));
        p.fillRect(rect(), glowing);
        QRandomGenerator seeded(13);
        for (int i = 0; i < 320; ++i) {
            const qreal a = i * 6.2831853 / 320;
            const QPointF direction(std::cos(a), std::sin(a));
            // Distance from the centre to the window edge in this direction
            const qreal edge = qMin(std::abs(direction.x()) > 1e-6 ? width() / 2.0 / std::abs(direction.x()) : 1e9,
                                    std::abs(direction.y()) > 1e-6 ? height() / 2.0 / std::abs(direction.y()) : 1e9);
            const qreal inner = edge - (6 + seeded.generateDouble() * qBound(16, width() / 60, 26));
            p.setPen(QPen(alpha(i % 9 == 0 ? Pink : i % 4 == 0 ? Cyan : Acid, 0.35 + 0.4 * seeded.generateDouble()),
                          2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(center + direction * inner, center + direction * (edge + 10));
        }
    }
    QPainter p(this);
    p.drawPixmap(0, 0, m_backdrop);
}
