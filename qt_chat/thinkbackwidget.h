#ifndef THINKBACKWIDGET_H
#define THINKBACKWIDGET_H

#include <QtWidgets/QWidget>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QBrush>
#include <QtGui/QPen>

class ThinkBackWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ThinkBackWidget(qreal dpi = 144.0, QWidget *parent = nullptr);
    ~ThinkBackWidget();

    // 圆角与左侧竖线等绘制常量按 144 基准与 DPI 换算
    void setDpi(qreal dpi);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    qreal dpi;
};

#endif // THINKBACKWIDGET_H
