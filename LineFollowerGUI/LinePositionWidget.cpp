#include "LinePositionWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

LinePositionWidget::LinePositionWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(300, 50);
}

void LinePositionWidget::setPosition(float pos)
{
    m_pos = std::clamp(pos, -1.0f, 1.0f);
    update();
}

void LinePositionWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int margin = 20;
    const int trackY  = height() / 2;
    const int trackH  = 8;
    const int markerR = 10;

    const int trackX1 = margin;
    const int trackX2 = width() - margin;
    const int trackW  = trackX2 - trackX1;

    // Track background
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(60, 60, 60));
    p.drawRoundedRect(trackX1, trackY - trackH / 2, trackW, trackH, 4, 4);

    // Zona centro (verde tenue)
    const int centerW = trackW / 10;
    p.setBrush(QColor(50, 120, 50, 120));
    p.drawRect(trackX1 + trackW / 2 - centerW / 2, trackY - trackH / 2, centerW, trackH);

    // Ticks de -1, 0, +1
    p.setPen(QColor(150, 150, 150));
    for (float tick : {-1.0f, 0.0f, 1.0f}) {
        int x = trackX1 + static_cast<int>((tick + 1.0f) / 2.0f * trackW);
        p.drawLine(x, trackY - trackH, x, trackY + trackH);
    }

    // Marcador
    float normalised = (m_pos + 1.0f) / 2.0f;
    int markerX = trackX1 + static_cast<int>(normalised * trackW);

    // Color del marcador: verde en centro, rojo en extremos
    int red   = static_cast<int>(std::abs(m_pos) * 255);
    int green = static_cast<int>((1.0f - std::abs(m_pos)) * 200);
    p.setPen(QPen(Qt::white, 1.5));
    p.setBrush(QColor(red, green, 0));
    p.drawEllipse(QPoint(markerX, trackY), markerR, markerR);

    // Etiquetas -1 y +1
    p.setPen(QColor(180, 180, 180));
    QFont f = p.font();
    f.setPointSize(8);
    p.setFont(f);
    p.drawText(trackX1 - margin + 2, trackY + 5, "-1");
    p.drawText(trackX2 + 2,          trackY + 5, "+1");
}
