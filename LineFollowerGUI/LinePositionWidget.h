#pragma once
#include <QWidget>

class LinePositionWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LinePositionWidget(QWidget *parent = nullptr);
    void setPosition(float pos); // -1.0 a +1.0

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    float m_pos{0.0f};
};
