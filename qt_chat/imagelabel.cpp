#include "imagelabel.h"
#include "appcontext.h"
#include "dpiutil.h"

#include <QPixmap>

ImageLabel::ImageLabel(AppContext *appContext, bool isUser, QWidget *parent)
    : QLabel(parent), appContext(appContext)
{
    // 位图固定 32×32，控件尺寸随 DPI 缩放；开启自动缩放后 QLabel 会平滑
    // 缩放到控件尺寸并缓存（缩放尺寸变化时才重算），避免小尺寸下被裁剪
    setScaledContents(true);
    updateDpi(this->appContext->currentDpi());

    const QString userImagePath(this->appContext->imagesDir() + "/user.png");
    const QString aiImagePath(this->appContext->imagesDir() + "/ai.png");

    setPixmap(QPixmap(isUser ? userImagePath : aiImagePath));
}

void ImageLabel::updateDpi(qreal dpi)
{
    const int side = DpiUtil::scalePx(32, dpi);
    setFixedSize(side, side);
}
