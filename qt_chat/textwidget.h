#ifndef TEXTWIDGET_H
#define TEXTWIDGET_H

#pragma once
#include <QtWidgets/QWidget>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtCore/QRect>
#include <QtGui/QBrush>

class TextWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TextWidget(bool isUser = true, qreal dpi = 144.0, QWidget *parent = nullptr);
    ~TextWidget();

    // 圆角半径按 144 基准 13px 与 DPI 换算
    void setDpi(qreal dpi);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    bool isUser;
    qreal dpi;
};

#endif // TEXTWIDGET_H
