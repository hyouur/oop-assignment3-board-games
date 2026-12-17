#include "GamePanel.h"
#include "NeonButton.h"
#include "Theme.h"
#include "../core/GameSelection.h"
#include <QBoxLayout>
#include <QLabel>

using namespace Theme;

namespace {
    QLabel* label(const QColor& color, bool wrap = false) {
        auto* result = new QLabel;
        result->setStyleSheet(QStringLiteral("color: %1;").arg(color.name()));
        result->setWordWrap(wrap);
        return result;
    }
}

GamePanel::GamePanel(GameSelection* selection, QWidget* parent)
    : QWidget(parent), m_selection(selection) {
    m_title = label(Acid);
    m_title->setText(QStringLiteral("BLINK"));
    m_tagline = label(Muted, true);
    m_tagline->setText(QStringLiteral("Twelve games feed one eye. Pick one before it blinks."));
    m_name = label(Text);
    m_fullName = label(Muted);
    m_summary = label(Text, true);
    m_goal = label(Muted, true);
    m_opponentLabel = label(Text);
    m_opponentLabel->setText(QStringLiteral("Who are you playing?"));

    m_friend = new NeonButton(QStringLiteral("Friend"), NeonButton::Chip);
    m_random = new NeonButton(QStringLiteral("Random"), NeonButton::Chip);
    m_smart = new NeonButton(QStringLiteral("Smart"), NeonButton::Chip);
    m_start = new NeonButton(QStringLiteral("Start game"), NeonButton::Primary);
    m_settings = new NeonButton(QStringLiteral("Settings"), NeonButton::Outline);
    m_exit = new NeonButton(QStringLiteral("Exit"), NeonButton::Outline);

    auto* opponents = new QHBoxLayout;
    opponents->setSpacing(4);
    for (NeonButton* chip : { m_friend, m_random, m_smart }) {
        chip->setAutoExclusive(true);
        opponents->addWidget(chip);
    }
    auto* secondary = new QHBoxLayout;
    secondary->setSpacing(6);
    secondary->addWidget(m_settings);
    secondary->addWidget(m_exit);

    m_info = new QVBoxLayout;
    for (QLabel* item : { m_title, m_tagline }) m_info->addWidget(item);
    m_info->addStretch(1);
    for (QLabel* item : { m_name, m_fullName, m_summary, m_goal }) m_info->addWidget(item);
    m_info->addStretch(1);

    m_actions = new QVBoxLayout;
    m_actions->addWidget(m_opponentLabel);
    m_actions->addLayout(opponents);
    m_actions->addWidget(m_start);
    m_actions->addLayout(secondary);

    m_columns = new QBoxLayout(QBoxLayout::TopToBottom, this);
    m_columns->setContentsMargins(0, 0, 0, 0);
    m_columns->addLayout(m_info, 1);
    m_columns->addLayout(m_actions);

    connect(m_friend, &NeonButton::clicked, this, [this] { m_selection->setOpponent(Opponent::Friend); });
    connect(m_random, &NeonButton::clicked, this, [this] { m_selection->setOpponent(Opponent::Random); });
    connect(m_smart, &NeonButton::clicked, this, [this] { m_selection->setOpponent(Opponent::Smart); });
    connect(m_start, &NeonButton::clicked, m_selection, &GameSelection::launch);
    connect(m_settings, &NeonButton::clicked, this, &GamePanel::settingsRequested);
    connect(m_exit, &NeonButton::clicked, this, &GamePanel::exitRequested);
    connect(m_selection, &GameSelection::selectionChanged, this, &GamePanel::refresh);
    connect(m_selection, &GameSelection::opponentChanged, this, &GamePanel::refresh);
    arrange(1.0, false);
    refresh();
}

void GamePanel::refresh() {
    const GameInfo& game = m_selection->game();
    m_name->setText(game.name);
    m_fullName->setText(QStringLiteral("%1  |  %2").arg(game.fullName, game.boardLabel));
    m_summary->setText(game.summary);
    m_goal->setText(game.goal);

    const Opponent opponent = m_selection->opponent();
    m_smart->setEnabled(game.hasSmartAi);
    m_smart->setToolTip(game.hasSmartAi ? QString() : QStringLiteral("This game has no smart opponent"));
    (opponent == Opponent::Friend ? m_friend : opponent == Opponent::Random ? m_random : m_smart)->setChecked(true);
}

void GamePanel::arrange(qreal scale, bool sideBySide) {
    auto px = [scale](int size) { return qRound(size * scale); };
    m_columns->setDirection(sideBySide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    m_columns->setSpacing(sideBySide ? px(40) : px(10));
    m_columns->setStretch(0, 1);
    m_columns->setStretch(1, sideBySide ? 1 : 0);
    m_info->setSpacing(px(5));
    m_actions->setSpacing(px(9));
    m_actions->setAlignment(sideBySide ? Qt::AlignVCenter : Qt::Alignment());

    m_title->setFont(display(px(128)));
    m_tagline->setFont(body(qMax(13, px(17))));
    m_name->setFont(display(px(54)));
    m_fullName->setFont(body(qMax(12, px(15))));
    m_summary->setFont(body(qMax(14, px(20)), true));
    m_goal->setFont(body(qMax(13, px(17))));
    m_opponentLabel->setFont(body(qMax(13, px(17)), true));
    for (NeonButton* chip : { m_friend, m_random, m_smart }) chip->setTextSize(qMax(13, px(17)));
    m_start->setTextSize(px(36));
    for (NeonButton* button : { m_settings, m_exit }) button->setTextSize(qMax(16, px(22)));
}
