#include "CircleObject.h"

#include <QtDebug>
#include <QKeyEvent>

CircleObject::CircleObject(qreal radius,bool sizeIsZoomInvariant, QColor fillColor, MapGraphicsObject *parent) :
    MapGraphicsObject(sizeIsZoomInvariant,parent), _fillColor(fillColor)
{
    _radius = qMax<qreal>(radius,0.01);

    //this->setFlag(MapGraphicsObject::ObjectIsSelectable);
    //this->setFlag(MapGraphicsObject::ObjectIsMovable);
    //this->setFlag(MapGraphicsObject::ObjectIsFocusable);
}

CircleObject::~CircleObject()
{
}

QRectF CircleObject::boundingRect() const
{
    return QRectF(-1*_radius,
                  -1*_radius,
                  2*_radius,
                  2*_radius);
}

void CircleObject::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)
    painter->setRenderHint(QPainter::Antialiasing,true);

    // 渐变中心在红点位置，半径 = 光晕扩散范围
    QRadialGradient glow(QPointF(0, 0), _radius);

    _fillColor.setAlpha(10);
    glow.setColorAt(0.0, _fillColor);   // 中心偏透明

    _fillColor.setAlpha(20);
    glow.setColorAt(0.7, _fillColor);   // 边缘开始减弱透明度

    _fillColor.setAlpha(100);
    glow.setColorAt(1.0, _fillColor);   // 边缘透明度拉倒最低

    painter->setBrush(glow);

    painter->drawEllipse(QPointF(0,0),
                         _radius,
                         _radius);
}

qreal CircleObject::radius() const
{
    return _radius;
}

void CircleObject::setRadius(qreal radius)
{
    _radius = radius;
    this->redrawRequested();
}

//protected
//virtual from MapGraphicsObject
void CircleObject::keyReleaseEvent(QKeyEvent *event)
{
    if (event->matches(QKeySequence::Delete))
    {
        this->deleteLater();
        event->accept();
    }
    else
        event->ignore();
}
