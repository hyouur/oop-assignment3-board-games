#pragma once

#include <QAbstractButton>
#include <QVariantAnimation>

// Eyelid-shaped button with hover, pressed, focus, checked and disabled states.
class NeonButton : public QAbstractButton {
    Q_OBJECT
public:
    enum Style {
        Primary,   // filled, one per screen
        Outline,   // secondary actions
        Chip       // checkable choice
    };

    NeonButton(const QString& text, Style style, QWidget* parent = nullptr);

    void setTextSize(int pixels);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void hoverChanged(bool hovered);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void animateTo(qreal value);

    Style m_style;
    int m_pixels = 18;
    qreal m_heat = 0;     // 0 idle .. 1 hovered, animated
    QVariantAnimation m_heatAnimation;
};
