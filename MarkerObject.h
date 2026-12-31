#ifndef MARKEROBJECT_H
#define MARKEROBJECT_H

#include <QPixmap>
#include <QSize>
#include <QString>
#include <QColor>
#include "MapGraphics_global.h"
#include "MapGraphicsObject.h"

/**
 * @brief 通用图标标点图元（屏幕像素尺寸固定，不随地图缩放变化）。
 *
 * 支持自定义图标、锚点比例（如水滴定位针的针尖位置）和正立文字标签，
 * 默认关闭拖拽/选中/Delete 自删，并支持在任意模式下右键菜单发出删除请求。
 */
class MAPGRAPHICSSHARED_EXPORT MarkerObject : public MapGraphicsObject
{
    Q_OBJECT
public:
    /**
     * @param pixmap   标点图标（为空时自动绘制默认红色圆形占位点）
     * @param iconSize 图标在屏幕上的显示尺寸（像素）
     * @param anchor   锚点比例（0~1），对应经纬度对齐到图标中的位置；
     *                 实测 locate_red.png (128x128) 针尖位于 (64, 102)，比例为 (0.50, 0.80)
     * @param label    显示在图标上方的文字标签（如 "P1"）
     */
    explicit MarkerObject(const QPixmap &pixmap = QPixmap(),
                          const QSize &iconSize = QSize(30, 30),
                          const QPointF &anchor = QPointF(0.50, 0.80),
                          const QString &label = QString(),
                          MapGraphicsObject *parent = nullptr);
    ~MarkerObject() override;

    QRectF boundingRect() const override;
    bool usesLocalPxContains() const override { return true; }
    bool containsLocalPx(const QPointF &localPx) const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

    void setPixmap(const QPixmap &pixmap);
    void setIconSize(const QSize &iconSize);
    void setAnchor(const QPointF &anchor);
    void setLabel(const QString &label);
    QString label() const;

signals:
    /**
     * @brief 用户在右键菜单中选择“删除此标记”时发出
     */
    void sig_RequestDelete();

protected:
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

private:
    /// 计算图标在“锚点为原点、Y 向下”正立像素坐标系下的绘制矩形
    QRectF iconDrawRect() const;
    /// 计算文字标签及其背景在正立像素坐标系下的绘制矩形
    QRectF labelDrawRect() const;

    QPixmap _pixmap;
    QSize _iconSize;
    QPointF _anchor;
    QString _label;
};

#endif // MARKEROBJECT_H
