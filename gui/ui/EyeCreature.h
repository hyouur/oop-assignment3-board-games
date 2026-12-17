#pragma once

#include <QPixmap>
#include <QPointF>
#include <QRandomGenerator>
#include <QVector>
#include <QPainterPath>

// The creature behind the app: one eye that looks, blinks and reacts.
// Not a widget. Its owner calls advance() and paint().
class EyeCreature {
public:
    enum class Mood { Calm, Excited, Sleepy };

    EyeCreature();

    void setGeometry(const QPointF& center, qreal halfWidth);
    QPointF center() const { return m_center; }
    qreal halfWidth() const { return m_halfWidth; }
    qreal pupilSize() const;
    QPointF pupilCenter() const;

    void lookAt(const QPointF& point);       // in the owner's coordinates
    void setMood(Mood mood) { m_mood = mood; }
    void setPupilIcon(const QPixmap& icon) { m_icon = icon; }
    void blink();
    void setAura(bool on) { m_aura = on; m_socket = QPixmap(); }   // light around the eye

    void advance(qreal seconds);             // one animation step
    void settle();                           // jump to the final pose (no motion)

    // Point on the eyelid in the direction of angle (radians).
    QPointF rim(qreal angle) const;
    void paint(QPainter& p, qreal devicePixelRatio);

private:
    QPainterPath lids(qreal open) const;
    void rebuildLayers(qreal devicePixelRatio);
    void rebuildIris(qreal devicePixelRatio);
    qreal restingLid() const;
    qreal restingPupil() const;

    QPointF m_center;
    qreal m_halfWidth = 100;
    QPointF m_gaze;          // -1 .. 1 on both axes
    QPointF m_gazeTarget;
    qreal m_lid = 1.0;
    qreal m_pupil = 1.0;
    qreal m_blinkPhase = -1; // 0 .. 1 while blinking
    qreal m_untilBlink = 3.0;
    Mood m_mood = Mood::Calm;
    QPixmap m_icon;
    QPixmap m_iris;
    QPixmap m_socket;        // aura and skin folds, never change
    QPixmap m_ball;          // eyeball with its veins
    qreal m_layerRatio = 0;
    qreal m_layerGlow = -1;
    bool m_aura = true;
    QRandomGenerator m_random;
};
