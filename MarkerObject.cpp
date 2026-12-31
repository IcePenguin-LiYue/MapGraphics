#include "MarkerObject.h"

#include <QFont>
#include <QFontMetricsF>
#include <QMenu>
#include <QAction>

MarkerObject::MarkerObject(const QPixmap &pixmap,
                           const QSize &iconSize,
                           const QPointF &anchor,
                           const QString &label,
                           MapGraphicsObject *parent)
    : MapGraphicsObject(true, parent) // sizeIsZoomInvariant = true，缩放时图标大小保持不变
    , _pixmap(pixmap)
    , _iconSize(iconSize)
    , _anchor(anchor)
    , _label(label)
{
    // 默认置于最上层标点/文字层级，避免被防御圈或测距线遮挡
    this->setZValue(5.0);
    // 不开启 ObjectIsMovable / ObjectIsSelectable / ObjectIsFocusable，避免误拖与默认黑方框
}

MarkerObject::~MarkerObject()
{
}

QRectF MarkerObject::iconDrawRect() const
{
    const qreal w = _iconSize.width();
    const qreal h = _iconSize.height();
    return QRectF(-w * _anchor.x(), -h * _anchor.y(), w, h);
}

QRectF MarkerObject::labelDrawRect() const
{
    if (_label.isEmpty())
        return QRectF();

    QFont font;
    font.setPointSize(9);
    font.setBold(true);
    const QFontMetricsF fm(font);
    const qreal textW = fm.horizontalAdvance(_label);
    const qreal textH = fm.height();
    const qreal padX = 5.0;
    const qreal padY = 2.0;

    const QRectF iconRect = this->iconDrawRect();
    const qreal boxW = textW + padX * 2.0;
    const qreal boxH = textH + padY * 2.0;
    // 文字标签居中放置在图标正上方，留出 3px 间距
    return QRectF(-boxW / 2.0, iconRect.top() - boxH - 3.0, boxW, boxH);
}

QRectF MarkerObject::boundingRect() const
{
    // 合并图标与文字区域；因 PrivateQGraphicsObject 会翻转 Y 轴，取上下左右对称外框防止裁剪
    QRectF combined = this->iconDrawRect();
    const QRectF lblRect = this->labelDrawRect();
    if (!lblRect.isEmpty())
        combined = combined.united(lblRect);

    const qreal pad = 6.0;
    const qreal maxX = qMax(qAbs(combined.left()), qAbs(combined.right())) + pad;
    const qreal maxY = qMax(qAbs(combined.top()), qAbs(combined.bottom())) + pad;
    return QRectF(-maxX, -maxY, maxX * 2.0, maxY * 2.0);
}

bool MarkerObject::containsLocalPx(const QPointF &localPx) const
{
    // localPx 直接为相对锚点的正立屏幕像素坐标（X 向右、Y 向下），无需再经由经纬度反算
    QRectF hitRect = this->iconDrawRect().adjusted(-4.0, -4.0, 4.0, 4.0);
    if (hitRect.contains(localPx))
        return true;

    // 若存在文字标签，也允许右键点中标签删除
    const QRectF lblRect = this->labelDrawRect();
    if (!lblRect.isEmpty() && lblRect.adjusted(-2.0, -2.0, 2.0, 2.0).contains(localPx))
        return true;

    return false;
}

void MarkerObject::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    painter->save();
    // PrivateQGraphicsObject::paint() 默认执行了 scale(1, -1)，此处先翻回 Y 朝下保证图标与文字正立
    painter->scale(1.0, -1.0);
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRectF drawRect = this->iconDrawRect();
    if (!_pixmap.isNull())
    {
        painter->drawPixmap(drawRect.toRect(), _pixmap);
    }
    else
    {
        // 未提供图片时的默认红色圆点占位绘制
        painter->setPen(QPen(Qt::white, 1.5));
        painter->setBrush(QColor(216, 30, 6));
        painter->drawEllipse(drawRect.adjusted(4, 4, -4, -4));
    }

    // 绘制居中文字标签（带半透明深色底角标，确保在浅色/深色地图上均清晰）
    if (!_label.isEmpty())
    {
        const QRectF lblRect = this->labelDrawRect();
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(10, 20, 34, 190));
        painter->drawRoundedRect(lblRect, 3.0, 3.0);

        QFont font;
        font.setPointSize(9);
        font.setBold(true);
        painter->setFont(font);
        painter->setPen(QColor(230, 241, 255));
        painter->drawText(lblRect, Qt::AlignCenter, _label);
    }

    painter->restore();
}

void MarkerObject::setPixmap(const QPixmap &pixmap)
{
    _pixmap = pixmap;
    emit redrawRequested();
}

void MarkerObject::setIconSize(const QSize &iconSize)
{
    _iconSize = iconSize;
    emit redrawRequested();
}

void MarkerObject::setAnchor(const QPointF &anchor)
{
    _anchor = anchor;
    emit redrawRequested();
}

void MarkerObject::setLabel(const QString &label)
{
    _label = label;
    emit redrawRequested();
}

QString MarkerObject::label() const
{
    return _label;
}

void MarkerObject::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    // 右键弹出单个标记删除菜单（无论当前处于何种工具模式均可直接删除）
    QMenu menu;
    QAction *delAction = menu.addAction(QStringLiteral("删除此标记"));
    QAction *chosen = menu.exec(event->screenPos());
    // 消费右键事件，避免继续向下传递触发空白区域右键结束测距等操作
    event->accept();
    if (chosen == delAction)
    {
        emit sig_RequestDelete();
    }
}
