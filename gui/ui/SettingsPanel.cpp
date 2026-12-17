#include "SettingsPanel.h"
#include "NeonButton.h"
#include "Theme.h"
#include "../core/AppSettings.h"
#include <QApplication>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QSlider>

using namespace Theme;

SettingsPanel::SettingsPanel(AppSettings* settings, QWidget* parent)
    : QWidget(parent), m_settings(settings) {
    m_form = new QWidget(this);
    auto* grid = new QGridLayout(m_form);
    grid->setContentsMargins(34, 22, 34, 24);
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(13);
    grid->setColumnStretch(1, 1);

    auto* title = new QLabel(QStringLiteral("Settings"));
    title->setFont(display(46));
    title->setStyleSheet(QStringLiteral("color: %1;").arg(Acid.name()));
    grid->addWidget(title, 0, 0, 1, 2);

    int row = 1;
    auto addRow = [&](const QString& text, QWidget* field) {
        auto* label = new QLabel(text);
        label->setFont(body(16, true));
        label->setStyleSheet(QStringLiteral("color: %1;").arg(Text.name()));
        label->setBuddy(field);
        grid->addWidget(label, row, 0);
        grid->addWidget(field, row++, 1);
    };
    auto nameField = [] {
        auto* edit = new QLineEdit;
        edit->setFont(body(16));
        edit->setMaxLength(18);
        return edit;
    };
    auto pair = [](NeonButton*& first, const QString& a, NeonButton*& second, const QString& b) {
        auto* box = new QWidget;
        auto* layout = new QHBoxLayout(box);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);
        first = new NeonButton(a, NeonButton::Chip);
        second = new NeonButton(b, NeonButton::Chip);
        for (NeonButton* chip : { first, second }) {
            chip->setTextSize(15);
            chip->setAutoExclusive(true);
            layout->addWidget(chip);
        }
        return box;
    };

    m_playerOne = nameField();
    m_playerTwo = nameField();
    m_glow = new QSlider(Qt::Horizontal);
    m_glow->setRange(0, 100);
    m_glow->setPageStep(20);
    addRow(QStringLiteral("Player 1 name"), m_playerOne);
    addRow(QStringLiteral("Player 2 name"), m_playerTwo);
    addRow(QStringLiteral("Glow"), m_glow);
    addRow(QStringLiteral("Motion"), pair(m_motionOn, QStringLiteral("On"), m_motionOff, QStringLiteral("Off")));
    addRow(QStringLiteral("Display"), pair(m_windowed, QStringLiteral("Window"), m_fullScreen, QStringLiteral("Full screen")));

    m_done = new NeonButton(QStringLiteral("Done"), NeonButton::Primary);
    m_done->setTextSize(26);
    grid->addWidget(m_done, row, 0, 1, 2);

    connect(m_playerOne, &QLineEdit::editingFinished, this, [this] { m_settings->setPlayerOne(m_playerOne->text()); });
    connect(m_playerTwo, &QLineEdit::editingFinished, this, [this] { m_settings->setPlayerTwo(m_playerTwo->text()); });
    connect(m_glow, &QSlider::valueChanged, this, [this](int value) { m_settings->setGlowPercent(value); });
    connect(m_motionOn, &NeonButton::clicked, this, [this] { m_settings->setMotionEnabled(true); });
    connect(m_motionOff, &NeonButton::clicked, this, [this] { m_settings->setMotionEnabled(false); });
    connect(m_windowed, &NeonButton::clicked, this, [this] { emit fullScreenToggled(false); });
    connect(m_fullScreen, &NeonButton::clicked, this, [this] { emit fullScreenToggled(true); });
    connect(m_done, &NeonButton::clicked, this, &SettingsPanel::close);
    hide();
}

void SettingsPanel::open() {
    m_playerOne->setText(m_settings->playerOne());
    m_playerTwo->setText(m_settings->playerTwo());
    m_glow->setValue(m_settings->glowPercent());
    (m_settings->motionEnabled() ? m_motionOn : m_motionOff)->setChecked(true);
    (window()->isFullScreen() ? m_fullScreen : m_windowed)->setChecked(true);
    resize(parentWidget()->size());
    show();
    raise();
    m_playerOne->setFocus();
}

void SettingsPanel::close() {
    if (!isVisible()) return;
    m_settings->setPlayerOne(m_playerOne->text());
    m_settings->setPlayerTwo(m_playerTwo->text());
    hide();
    emit closed();
}

QRect SettingsPanel::card() const {
    QRect area(0, 0, qMin(500, width() - 32), qMin(m_form->sizeHint().height(), height() - 16));
    area.moveCenter(rect().center());
    return area;
}

void SettingsPanel::resizeEvent(QResizeEvent*) { m_form->setGeometry(card()); }

void SettingsPanel::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), alpha(Void, 0.78));
    QPainterPath shape;
    shape.addRoundedRect(card(), 26, 26);
    p.fillPath(shape, Skin);
    neon(p, shape, Lilac, 2, 0.6);
}

void SettingsPanel::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) close();
    else QWidget::keyPressEvent(event);
}

void SettingsPanel::mousePressEvent(QMouseEvent* event) {
    if (!card().contains(event->pos())) close();
}

bool SettingsPanel::focusNextPrevChild(bool next) {
    // Keep Tab inside the panel while it is open.
    QWidget* candidate = QApplication::focusWidget();
    for (int guard = 0; candidate && guard < 200; ++guard) {
        candidate = next ? candidate->nextInFocusChain() : candidate->previousInFocusChain();
        if (m_form->isAncestorOf(candidate) && candidate->isVisible() && candidate->isEnabled()
            && (candidate->focusPolicy() & Qt::TabFocus)) {
            candidate->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
            return true;
        }
    }
    return false;
}
