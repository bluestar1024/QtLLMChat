#ifndef IMAGELABEL_H
#define IMAGELABEL_H

#pragma once
#include <QtWidgets/QLabel>

// extern const QString imagesDir;

class AppContext;

class ImageLabel : public QLabel
{
    Q_OBJECT
public:
    explicit ImageLabel(AppContext *appContext, bool isUser = true, QWidget *parent = nullptr);

    // 按目标 DPI 重设头像尺寸（144 基准 32×32）；位图由 QLabel 自动平滑缩放
    void updateDpi(qreal dpi);

private:
    AppContext *appContext;
};

#endif // IMAGELABEL_H
