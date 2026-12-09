#include "loadingwidget.h"
#include "appcontext.h"
#include "dpiutil.h"

LoadingWidget::LoadingWidget(AppContext *appContext, QWidget *parent)
    : QWidget(parent), appContext(appContext), angle(0)
{
    updateDpi(this->appContext->currentDpi());
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &LoadingWidget::updateAnimation);
    timer->start(1);
}

LoadingWidget::~LoadingWidget() { }

void LoadingWidget::updateDpi(qreal dpi)
{
    const int side = DpiUtil::scalePx(35, dpi);
    setFixedSize(side, side);
}

void LoadingWidget::updateAnimation()
{
    angle = (angle + 9) % 360;
    update();
}

void LoadingWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 绘制常量按 144 基准 35px 与当前实际尺寸的比例换算：控件尺寸已按 DPI
    // 缩放，这里不再依赖具体 DPI，任何尺寸下视觉比例一致
    const qreal s = width() / 35.0;
    const qreal w = width();
    const qreal h = height();
    const qreal r = (w - 10 * s) / 2.0;

    qreal x1 = w / 2.0 + qCos(qDegreesToRadians(static_cast<qreal>(angle))) * r;
    qreal y1 = h / 2.0 + qSin(qDegreesToRadians(static_cast<qreal>(angle))) * r;
    qreal x2 = w / 2.0 - qCos(qDegreesToRadians(static_cast<qreal>(angle))) * r;
    qreal y2 = h / 2.0 - qSin(qDegreesToRadians(static_cast<qreal>(angle))) * r;

    QLinearGradient gradient(x1, y1, x2, y2);
    gradient.setColorAt(0, QColor(224, 224, 224));
    gradient.setColorAt(1, QColor(100, 100, 100));

    QPen pen;
    pen.setBrush(gradient);
    pen.setWidthF(qMax(3 * s, 1.0));
    pen.setCapStyle(Qt::RoundCap);
    painter.setPen(pen);

    QRectF rect = this->rect().adjusted(5 * s, 5 * s, -5 * s, -5 * s);
    painter.drawArc(rect, -angle * 16, -180 * 16);
}
