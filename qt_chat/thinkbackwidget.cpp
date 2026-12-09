#include "thinkbackwidget.h"
#include "dpiutil.h"

ThinkBackWidget::ThinkBackWidget(qreal dpi, QWidget *parent) : QWidget{ parent }, dpi(dpi) { }

ThinkBackWidget::~ThinkBackWidget() { }

void ThinkBackWidget::setDpi(qreal dpi)
{
    if (dpi > 0 && !qFuzzyCompare(dpi, this->dpi)) {
        this->dpi = dpi;
        update();
    }
}

void ThinkBackWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int radius = DpiUtil::scalePx(13, dpi);
    QPainterPath backgroundPath;
    backgroundPath.addRoundedRect(rect(), radius, radius);

    QBrush backgroundBrush(Qt::SolidPattern);
    backgroundBrush.setColor(QColor(244, 244, 252));

    painter.setPen(Qt::NoPen);
    painter.setBrush(backgroundBrush);
    painter.drawPath(backgroundPath.simplified());

    QPainterPath path;
    path.addRect(rect().x() + DpiUtil::scalePx(14, dpi), rect().y() + DpiUtil::scalePx(12, dpi),
                 DpiUtil::scalePx(2, dpi),
                 rect().height() - 2 * DpiUtil::scalePx(12, dpi));

    QBrush brush(Qt::SolidPattern);
    brush.setColor(QColor(172, 188, 220));

    painter.setPen(Qt::NoPen);
    painter.setBrush(brush);
    painter.drawPath(path.simplified());
}
