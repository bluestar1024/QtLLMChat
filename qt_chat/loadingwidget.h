#ifndef LOADINGWIDGET_H
#define LOADINGWIDGET_H

#include <QtWidgets/QWidget>
#include <QtCore/QTimer>
#include <QtGui/QPen>
#include <QtGui/QColor>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainter>
#include <QtMath>

class AppContext;

class LoadingWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LoadingWidget(AppContext *appContext, QWidget *parent = nullptr);
    ~LoadingWidget();

    // 按目标 DPI 重设尺寸（144 基准 35×35）；绘制比例随控件尺寸自动变化
    void updateDpi(qreal dpi);

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void updateAnimation();

private:
    AppContext *appContext;
    int angle;
    QTimer *timer;
};

#endif // LOADINGWIDGET_H
