#pragma once

#include <QStringList>
#include <QWidget>

// Keypad for the games where you choose a number or a letter first.
class TokenPad : public QWidget {
    Q_OBJECT
public:
    explicit TokenPad(QWidget* parent = nullptr);
    void setTokens(const QStringList& tokens, const QString& current, const QColor& color);

signals:
    void chosen(const QString& token);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    int perRow() const { return m_tokens.size() <= 9 ? 5 : width() > 560 ? 13 : 7; }
    void fitHeight();
    QRectF keyRect(int index) const;
    int keyAt(const QPointF& position) const;

    QStringList m_tokens;
    QString m_current;
    QColor m_color;
    int m_hover = -1;
};
