#ifndef MEASURELINEOBJECT_H
#define MEASURELINEOBJECT_H

#include <QVector>
#include <QPixmap>
#include <QSize>
#include <QColor>
#include <QPointF>
#include "MapGraphics_global.h"
#include "MapGraphicsObject.h"
#include "Position.h"

/**
 * @brief 连续多点折线测距图元（米制 ENU 坐标）。
 *
 * 支持：
 * - 双击依次追加节点，已定段用 cosmetic 实线绘制；
 * - 鼠标移动阶段提供虚线预览段与预览距离；
 * - 每个确认节点绘制缩小版固定像素图标（如 locate_red.png，针尖锚点 (0.50, 0.80)）；
 * - 每段中点上方显示分段距离，>= 3 个点时在终点上方额外显示总距离；
 * - 精确按折线段/节点像素距离进行命中判定，右键弹出“删除此测距”菜单。
 */
class MAPGRAPHICSSHARED_EXPORT MeasureLineObject : public MapGraphicsObject
{
    Q_OBJECT
public:
    explicit MeasureLineObject(const QPixmap &nodePixmap = QPixmap(),
                               const QSize &nodeIconSize = QSize(20, 20),
                               const QPointF &nodeAnchor = QPointF(0.50, 0.80),
                               MapGraphicsObject *parent = nullptr);
    ~MeasureLineObject() override;

    QRectF boundingRect() const override;
    bool contains(const QPointF &geoPos) const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

    /// 追加一个已确认的折线节点（经纬度）
    void addPoint(const QPointF &lonLat);
    /// 设置鼠标移动时的预览终点（仅绘制虚线，不计入正式节点）
    void setPreviewPoint(const QPointF &lonLat);
    /// 清除预览虚线
    void clearPreviewPoint();

    /// 返回当前已确认节点数量
    int pointCount() const;
    /// 返回所有已确认节点（经纬度）
    QVector<QPointF> points() const;
    /// 计算已确认折线的总距离（米，Haversine 球面距离）
    double totalDistanceMeters() const;

    /// 静态工具：按米/公里格式化距离文本（<1000m 显示 m，>=1000m 显示 km）
    static QString formatDistance(double meters);
    /// 静态工具：使用球面 Haversine 公式计算两点大圆距离（米）
    static double haversineDistance(const QPointF &llA, const QPointF &llB);

signals:
    /**
     * @brief 用户在右键菜单中选择“删除此测距”时发出
     */
    void sig_RequestDelete();

protected:
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;

private:
    /// 重新计算包含所有节点（及可选预览点）的包围盒中心并更新 this->pos()
    void updateCenterFromPoints();
    /// 将某经纬度转换为相对 this->pos() 的 ENU 米制坐标
    QPointF llToLocalENU(const QPointF &lonLat) const;
    /// 在指定屏幕逻辑坐标处绘制带深色半透明底角的正立文字标签
    void drawLabelAt(QPainter *painter, const QPointF &screenPos, const QString &text,
                     const QColor &textColor, const QColor &bgColor, qreal offsetY) const;
    /// 点 P 到线段 AB 的最短距离（同坐标系）
    static double pointToSegmentDistance(const QPointF &p, const QPointF &a, const QPointF &b);

    QVector<QPointF> _points;     // 已确认节点（x=经度，y=纬度）
    bool _hasPreview;             // 是否存在虚线预览点
    QPointF _previewPoint;        // 预览点经纬度

    QPixmap _nodePixmap;          // 节点图标
    QSize _nodeIconSize;          // 节点图标像素大小（缩小版 20x20）
    QPointF _nodeAnchor;          // 节点图标锚点比例
    QColor _lineColor;            // 已定段实线颜色

    // 缓存最近一次绘制时的“米/像素”比例，供 contains() 做恒定像素容差命中判定
    mutable qreal _metersPerPixel;
};

#endif // MEASURELINEOBJECT_H
