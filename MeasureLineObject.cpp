#include "MeasureLineObject.h"

#include "guts/Conversions.h"
#include <QFont>
#include <QFontMetricsF>
#include <QPainterPath>
#include <QMenu>
#include <QAction>
#include <cmath>

static const double EARTH_RADIUS_METERS = 6371000.0;
static const double DEG_TO_RAD = 3.14159265358979323846 / 180.0;

MeasureLineObject::MeasureLineObject(const QPixmap &nodePixmap,
                                     const QSize &nodeIconSize,
                                     const QPointF &nodeAnchor,
                                     MapGraphicsObject *parent)
    : MapGraphicsObject(false, parent) // sizeIsZoomInvariant = false，线段按真实米制 ENU 绘制
    , _hasPreview(false)
    , _nodePixmap(nodePixmap)
    , _nodeIconSize(nodeIconSize)
    , _nodeAnchor(nodeAnchor)
    , _lineColor(QColor(216, 30, 6, 235)) // 与 locate_red.png 呼应的亮红色
    , _metersPerPixel(30.0)
{
    // 测距线置于防御圈/反制区上方，低于最顶层独立标点
    this->setZValue(3.5);
    // 关闭默认拖动、选中黑方框与 Delete 自删
}

MeasureLineObject::~MeasureLineObject()
{
}

void MeasureLineObject::addPoint(const QPointF &lonLat)
{
    _points.append(lonLat);
    this->updateCenterFromPoints();
    emit redrawRequested();
}

void MeasureLineObject::setPreviewPoint(const QPointF &lonLat)
{
    _hasPreview = true;
    _previewPoint = lonLat;
    this->updateCenterFromPoints();
    emit redrawRequested();
}

void MeasureLineObject::clearPreviewPoint()
{
    if (!_hasPreview)
        return;

    _hasPreview = false;
    this->updateCenterFromPoints();
    emit redrawRequested();
}

int MeasureLineObject::pointCount() const
{
    return _points.size();
}

QVector<QPointF> MeasureLineObject::points() const
{
    return _points;
}

double MeasureLineObject::totalDistanceMeters() const
{
    double total = 0.0;
    for (int i = 1; i < _points.size(); ++i)
    {
        total += MeasureLineObject::haversineDistance(_points.at(i - 1), _points.at(i));
    }
    return total;
}

QString MeasureLineObject::formatDistance(double meters)
{
    if (meters < 1000.0)
        return QString::number(meters, 'f', 0) + QStringLiteral(" m");
    return QString::number(meters / 1000.0, 'f', 2) + QStringLiteral(" km");
}

double MeasureLineObject::haversineDistance(const QPointF &llA, const QPointF &llB)
{
    const double lat1 = llA.y() * DEG_TO_RAD;
    const double lat2 = llB.y() * DEG_TO_RAD;
    const double dLat = (llB.y() - llA.y()) * DEG_TO_RAD;
    const double dLon = (llB.x() - llA.x()) * DEG_TO_RAD;

    const double sinLat = std::sin(dLat / 2.0);
    const double sinLon = std::sin(dLon / 2.0);
    const double a = sinLat * sinLat + std::cos(lat1) * std::cos(lat2) * sinLon * sinLon;
    const double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(qMax(0.0, 1.0 - a)));
    return EARTH_RADIUS_METERS * c;
}

double MeasureLineObject::pointToSegmentDistance(const QPointF &p, const QPointF &a, const QPointF &b)
{
    const double vx = b.x() - a.x();
    const double vy = b.y() - a.y();
    const double lenSq = vx * vx + vy * vy;
    if (lenSq <= 1e-9)
        return std::hypot(p.x() - a.x(), p.y() - a.y());

    const double t = qBound(0.0, ((p.x() - a.x()) * vx + (p.y() - a.y()) * vy) / lenSq, 1.0);
    const double projX = a.x() + t * vx;
    const double projY = a.y() + t * vy;
    return std::hypot(p.x() - projX, p.y() - projY);
}

void MeasureLineObject::updateCenterFromPoints()
{
    if (_points.isEmpty())
        return;

    qreal minLon = _points.at(0).x();
    qreal maxLon = minLon;
    qreal minLat = _points.at(0).y();
    qreal maxLat = minLat;

    for (int i = 1; i < _points.size(); ++i)
    {
        const QPointF &pt = _points.at(i);
        minLon = qMin(minLon, pt.x());
        maxLon = qMax(maxLon, pt.x());
        minLat = qMin(minLat, pt.y());
        maxLat = qMax(maxLat, pt.y());
    }

    if (_hasPreview)
    {
        minLon = qMin(minLon, _previewPoint.x());
        maxLon = qMax(maxLon, _previewPoint.x());
        minLat = qMin(minLat, _previewPoint.y());
        maxLat = qMax(maxLat, _previewPoint.y());
    }

    this->setPos(QPointF((minLon + maxLon) / 2.0, (minLat + maxLat) / 2.0));
}

QPointF MeasureLineObject::llToLocalENU(const QPointF &lonLat) const
{
    const Position refPos(this->pos(), 0.0);
    const Position ptPos(lonLat, 0.0);
    const QVector3D enu = Conversions::lla2enu(ptPos, refPos);
    return QPointF(enu.x(), enu.y());
}

QRectF MeasureLineObject::boundingRect() const
{
    if (_points.isEmpty())
        return QRectF(-50.0, -50.0, 100.0, 100.0);

    qreal maxAbsX = 0.0;
    qreal maxAbsY = 0.0;

    for (int i = 0; i < _points.size(); ++i)
    {
        const QPointF enu = this->llToLocalENU(_points.at(i));
        maxAbsX = qMax(maxAbsX, qAbs(enu.x()));
        maxAbsY = qMax(maxAbsY, qAbs(enu.y()));
    }

    if (_hasPreview)
    {
        const QPointF enu = this->llToLocalENU(_previewPoint);
        maxAbsX = qMax(maxAbsX, qAbs(enu.x()));
        maxAbsY = qMax(maxAbsY, qAbs(enu.y()));
    }

    // 外扩留出节点图标与距离标签绘制及点击范围；同时确保宽高恒大于 0，避免单点或水平/垂直线除零
    const qreal padMeters = qMax(80.0 * _metersPerPixel, 100.0);
    const qreal halfW = qMax(maxAbsX + padMeters, padMeters);
    const qreal halfH = qMax(maxAbsY + padMeters, padMeters);
    return QRectF(-halfW, -halfH, halfW * 2.0, halfH * 2.0);
}

bool MeasureLineObject::contains(const QPointF &geoPos) const
{
    if (_points.isEmpty() || _metersPerPixel <= 0.0)
        return false;

    const QPointF p = this->llToLocalENU(geoPos);
    // 恒定屏幕像素容差：线段 7px，节点图标 14px（绝不使用外接矩形框，避免挡住其他标点右键删除）
    const qreal nodeHitMeters = 14.0 * _metersPerPixel;
    const qreal segHitMeters = 7.0 * _metersPerPixel;

    QVector<QPointF> enuPts;
    enuPts.reserve(_points.size());
    for (int i = 0; i < _points.size(); ++i)
    {
        const QPointF pt = this->llToLocalENU(_points.at(i));
        enuPts.append(pt);
        if (std::hypot(p.x() - pt.x(), p.y() - pt.y()) <= nodeHitMeters)
            return true;
    }

    for (int i = 1; i < enuPts.size(); ++i)
    {
        if (MeasureLineObject::pointToSegmentDistance(p, enuPts.at(i - 1), enuPts.at(i)) <= segHitMeters)
            return true;
    }

    return false;
}

void MeasureLineObject::drawLabelAt(QPainter *painter, const QPointF &screenPos, const QString &text,
                                    const QColor &textColor, const QColor &bgColor, qreal offsetY) const
{
    if (text.isEmpty())
        return;

    painter->save();
    // 仅保留平移至目标点的屏幕像素坐标系（1 单位 = 1 像素，正立不随缩放变形）
    painter->setTransform(QTransform::fromTranslate(screenPos.x(), screenPos.y()));

    QFont font;
    font.setPointSize(9);
    font.setBold(true);
    const QFontMetricsF fm(font);
    const qreal padX = 5.0;
    const qreal padY = 2.0;
    const qreal boxW = fm.horizontalAdvance(text) + padX * 2.0;
    const qreal boxH = fm.height() + padY * 2.0;
    const QRectF bgRect(-boxW / 2.0, offsetY - boxH, boxW, boxH);

    painter->setPen(QPen(QColor(122, 175, 227, 110), 1.0));
    painter->setBrush(bgColor);
    painter->drawRoundedRect(bgRect, 3.0, 3.0);

    painter->setFont(font);
    painter->setPen(textColor);
    painter->drawText(bgRect, Qt::AlignCenter, text);

    painter->restore();
}

void MeasureLineObject::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    if (_points.isEmpty())
        return;

    // 缓存当前变换（包含 PrivateQGraphicsObject 的米制缩放和 Y 翻转），并计算精确的“米/像素”比例
    const QTransform baseT = painter->transform();
    const qreal pxPerMeter = std::hypot(baseT.m11(), baseT.m12());
    if (pxPerMeter > 1e-9)
        _metersPerPixel = 1.0 / pxPerMeter;

    painter->setRenderHint(QPainter::Antialiasing, true);

    // 将所有已确认节点转为局部 ENU 米制坐标
    QVector<QPointF> enuPts;
    enuPts.reserve(_points.size());
    for (int i = 0; i < _points.size(); ++i)
        enuPts.append(this->llToLocalENU(_points.at(i)));

    // 1. 绘制已确认折线实线（必须 setCosmetic(true)，保证各缩放级别线宽恒为 2px）
    if (enuPts.size() >= 2)
    {
        QPainterPath solidPath;
        solidPath.moveTo(enuPts.at(0));
        for (int i = 1; i < enuPts.size(); ++i)
            solidPath.lineTo(enuPts.at(i));

        // 外层柔和白光描边增强在深/浅底图上的辨识度
        QPen outlinePen(QColor(255, 255, 255, 160), 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        outlinePen.setCosmetic(true);
        painter->setPen(outlinePen);
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(solidPath);

        QPen linePen(_lineColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        linePen.setCosmetic(true);
        painter->setPen(linePen);
        painter->drawPath(solidPath);
    }

    // 2. 绘制鼠标移动时的虚线预览段
    QPointF enuPreview;
    if (_hasPreview)
    {
        enuPreview = this->llToLocalENU(_previewPoint);
        QPen previewPen(QColor(216, 30, 6, 175), 1.8, Qt::DashLine, Qt::RoundCap);
        previewPen.setCosmetic(true);
        painter->setPen(previewPen);
        painter->drawLine(enuPts.last(), enuPreview);
    }

    // 3. 切换为 1:1 正立屏幕像素坐标系绘制缩小版节点图标（锚点对齐节点经纬度，缩放不漂移、不倒置）
    const QRectF nodeRect(-_nodeIconSize.width() * _nodeAnchor.x(),
                          -_nodeIconSize.height() * _nodeAnchor.y(),
                          _nodeIconSize.width(),
                          _nodeIconSize.height());
    for (int i = 0; i < enuPts.size(); ++i)
    {
        const QPointF screenPos = baseT.map(enuPts.at(i));
        painter->save();
        painter->setTransform(QTransform::fromTranslate(screenPos.x(), screenPos.y()));
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        if (!_nodePixmap.isNull())
        {
            painter->drawPixmap(nodeRect.toRect(), _nodePixmap);
        }
        else
        {
            painter->setPen(QPen(Qt::white, 1.5));
            painter->setBrush(_lineColor);
            painter->drawEllipse(QPointF(0, 0), 4.0, 4.0);
        }
        painter->restore();
    }

    // 4. 在每段中点上方绘制分段距离标签
    double totalMeters = 0.0;
    for (int i = 1; i < enuPts.size(); ++i)
    {
        const double segMeters = MeasureLineObject::haversineDistance(_points.at(i - 1), _points.at(i));
        totalMeters += segMeters;
        const QPointF midScreen = baseT.map((enuPts.at(i - 1) + enuPts.at(i)) / 2.0);
        this->drawLabelAt(painter, midScreen, MeasureLineObject::formatDistance(segMeters),
                          QColor(230, 241, 255), QColor(10, 20, 34, 195), -6.0);
    }

    // 仅在 >= 3 个节点时，于终点上方额外标注总距离（避免 2 点时分段距与总距重复）
    if (_points.size() >= 3)
    {
        const QPointF lastScreen = baseT.map(enuPts.last());
        const QString totalText = QStringLiteral("总计: %1").arg(MeasureLineObject::formatDistance(totalMeters));
        this->drawLabelAt(painter, lastScreen, totalText,
                          QColor(0, 224, 190), QColor(10, 20, 34, 215), -(_nodeIconSize.height() * _nodeAnchor.y()) - 4.0);
    }

    // 5. 若处于虚线预览阶段，在中点显示预览分段距（若已有历史段则附带预览总距）
    if (_hasPreview)
    {
        const double previewSegMeters = MeasureLineObject::haversineDistance(_points.last(), _previewPoint);
        const QPointF midPreviewScreen = baseT.map((enuPts.last() + enuPreview) / 2.0);
        QString previewText = MeasureLineObject::formatDistance(previewSegMeters);
        if (_points.size() >= 2)
        {
            previewText = QStringLiteral("%1 (总 %2)")
                    .arg(previewText, MeasureLineObject::formatDistance(totalMeters + previewSegMeters));
        }
        this->drawLabelAt(painter, midPreviewScreen, previewText,
                          QColor(255, 220, 140), QColor(10, 20, 34, 190), -6.0);
    }
}

void MeasureLineObject::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    // 任意模式下右键点击测距线或节点，均弹出删除菜单
    QMenu menu;
    QAction *delAction = menu.addAction(QStringLiteral("删除此测距"));
    QAction *chosen = menu.exec(event->screenPos());
    // 消费右键事件，防止再触发空白区域右键结束当前绘制
    event->accept();
    if (chosen == delAction)
    {
        emit sig_RequestDelete();
    }
}
