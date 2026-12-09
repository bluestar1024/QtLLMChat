#include "textwidget.h"
#include "dpiutil.h"

TextWidget::TextWidget(bool isUser, qreal dpi, QWidget *parent)
    : QWidget{ parent }, isUser(isUser), dpi(dpi)
{
    setMouseTracking(true);
}

TextWidget::~TextWidget() { }

void TextWidget::setDpi(qreal dpi)
{
    if (dpi > 0 && !qFuzzyCompare(dpi, this->dpi)) {
        this->dpi = dpi;
        update();
    }
}

void TextWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    const QRect r = rect();
    const int radius = DpiUtil::scalePx(13, dpi);
    path.addRoundedRect(r.x(), r.y(), r.width(), r.height(), radius, radius);

    QBrush brush(Qt::SolidPattern);
    if (isUser)
        brush.setColor(QColor(235, 243, 251));
    else
        brush.setColor(Qt::white);

    painter.setPen(Qt::NoPen);
    painter.setBrush(brush);
    painter.drawPath(path.simplified());
}
