#include "TokenPad.h"
#include "Theme.h"
#include <QMouseEvent>
#include <QPainter>

using namespace Theme;

TokenPad::TokenPad(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void TokenPad::setTokens(const QStringList& tokens, const QString& current, const QColor& color) {
    m_tokens = tokens;
    m_current = current;
    m_color = color;
    fitHeight();
    update();
}

void TokenPad::fitHeight() {
    const int lines = (m_tokens.size() + perRow() - 1) / perRow();
    setFixedHeight(int(lines * qMin(52.0, width() / qreal(perRow()))));
}

void TokenPad::resizeEvent(QResizeEvent*) { fitHeight(); }

QRectF TokenPad::keyRect(int i) const {
    const qreal step = qMin(52.0, width() / qreal(perRow()));
    const qreal left = (width() - step * perRow()) / 2;
    return QRectF(left + (i % perRow()) * step, (i / perRow()) * step, step, step).adjusted(2.5, 2.5, -2.5, -2.5);
}

int TokenPad::keyAt(const QPointF& position) const {
    for (int i = 0; i < m_tokens.size(); ++i)
        if (keyRect(i).contains(position)) return i;
    return -1;
}

void TokenPad::mouseMoveEvent(QMouseEvent* event) {
    m_hover = keyAt(event->pos());
    setCursor(m_hover >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void TokenPad::leaveEvent(QEvent*) { m_hover = -1; update(); }

void TokenPad::mousePressEvent(QMouseEvent* event) {
    const int key = keyAt(event->pos());
    if (key >= 0) emit chosen(m_tokens[key]);
}

void TokenPad::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < m_tokens.size(); ++i) {
        const QRectF key = keyRect(i);
        const bool current = m_tokens[i] == m_current;
        QPainterPath shape;
        shape.addRoundedRect(key, 9, 9);
        p.fillPath(shape, current ? m_color : mix(Coal, Violet, i == m_hover ? 0.8 : 0.2));
        p.strokePath(shape, QPen(i == m_hover || current ? m_color : mix(Violet, Lilac, 0.4), 1.6));
        p.setFont(display(int(key.height() * 0.66)));
        p.setPen(current ? Void : Text);
        p.drawText(key, Qt::AlignCenter | Qt::TextDontClip, m_tokens[i]);
    }
}
