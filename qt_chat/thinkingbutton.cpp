#include "thinkingbutton.h"
#include "appcontext.h"
#include "dpiutil.h"

#include <QtGui/QCursor>
#include <QtGui/QPixmap>
#include <QtMath>

ThinkingButton::ThinkingButton(AppContext *appContext, QWidget *parent)
    : QWidget{ parent },
      appContext(appContext),
      isShowThinkContent(true),
      backgroundColor(QColor(248, 248, 248)),
      thinkTimeLength(0)
{
    setCursor(Qt::PointingHandCursor);
    startThinkTime = QTime::currentTime();

    thinkingIconPath = this->appContext->imagesDir() + "/thinking_icon.png";
    arrowUpPath = this->appContext->imagesDir() + "/arrow_up.png";
    arrowDownPath = this->appContext->imagesDir() + "/arrow_down.png";

    initUI();
}

ThinkingButton::~ThinkingButton() { }

void ThinkingButton::initUI()
{
    textLabel = new QLabel(tr("思考中..."));
    textLabel->setTextFormat(Qt::PlainText);
    textLabel->setMargin(0);
    textLabel->setIndent(0);
    textLabel->setStyleSheet("QLabel{ padding: 0px; margin: 0px; }");

    // 字体族由 AppContext 统一注册缓存，避免每个控件创建时重复注册字体
    const QString &fontFamily = appContext->fontFamily();
    if (!fontFamily.isEmpty()) {
        QFont font(fontFamily);
        font.setPixelSize(appContext->windowFontPixelSize());
        textLabel->setFont(font);
    }
    textLabel->adjustSize();

    int iconSize = qMax(textLabel->height() - scaledPx(6), 1);

    leftIconLabel = new QLabel;
    leftIconLabel->setFixedSize(iconSize, iconSize);
    leftIconLabel->setPixmap(
            QPixmap(thinkingIconPath)
                    .scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    rightIconLabel = new QLabel;
    rightIconLabel->setFixedSize(iconSize, iconSize);
    rightIconLabel->setPixmap(
            QPixmap(arrowUpPath)
                    .scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addWidget(leftIconLabel);
    mainLayout->addWidget(textLabel);
    mainLayout->addWidget(rightIconLabel);
    mainLayout->setContentsMargins(
            DpiUtil::scaleMargins(QMargins(5, 5, 5, 5), appContext->currentDpi()));
    mainLayout->setSpacing(0);

    updateSize();
}

void ThinkingButton::updateSize()
{
    int w = leftIconLabel->width() + textLabel->width() + rightIconLabel->width() + scaledPx(10);
    int h = textLabel->height() + scaledPx(10);
    setFixedSize(w, h);
}

int ThinkingButton::scaledPx(int base) const
{
    return DpiUtil::scalePx(base, appContext->currentDpi());
}

void ThinkingButton::updateDpiSize()
{
    // 标签字体：像素字号不随屏 DPI 自动变化，必须显式重设
    const QString &fontFamily = appContext->fontFamily();
    if (!fontFamily.isEmpty()) {
        QFont font(fontFamily);
        font.setPixelSize(appContext->windowFontPixelSize());
        textLabel->setFont(font);
    }
    textLabel->adjustSize();
    // 图标按新标签高度重算（与 initUI 的换算一致），右侧箭头保持当前展开态方向
    const int iconSize = qMax(textLabel->height() - scaledPx(6), 1);
    leftIconLabel->setFixedSize(iconSize, iconSize);
    leftIconLabel->setPixmap(QPixmap(thinkingIconPath)
                                    .scaled(iconSize, iconSize, Qt::KeepAspectRatio,
                                            Qt::SmoothTransformation));
    rightIconLabel->setFixedSize(iconSize, iconSize);
    rightIconLabel->setPixmap(QPixmap(isShowThinkContent ? arrowUpPath : arrowDownPath)
                                     .scaled(iconSize, iconSize, Qt::KeepAspectRatio,
                                             Qt::SmoothTransformation));
    updateSize();
}

void ThinkingButton::enterEvent(QEnterEvent *)
{
    backgroundColor = QColor(232, 232, 232);
    update();
}

void ThinkingButton::leaveEvent(QEvent *)
{
    backgroundColor = QColor(248, 248, 248);
    update();
}

void ThinkingButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QPainterPath path;
    const int radius = DpiUtil::scalePx(10, appContext->currentDpi());
    path.addRoundedRect(rect(), radius, radius);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QBrush(backgroundColor));
    painter.drawPath(path.simplified());

    painter.end();
}

void ThinkingButton::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
        isShowThinkContent = !isShowThinkContent;

        int iconSize = qMax(textLabel->height() - scaledPx(6), 1);
        QString path = isShowThinkContent ? arrowUpPath : arrowDownPath;
        rightIconLabel->setPixmap(QPixmap(path).scaled(iconSize, iconSize, Qt::KeepAspectRatio,
                                                       Qt::SmoothTransformation));
        emit clicked();
    }
    QWidget::mousePressEvent(e);
}

void ThinkingButton::setIsShowThinkContent(bool show)
{
    isShowThinkContent = show;
    int iconSize = qMax(textLabel->height() - scaledPx(6), 1);
    QString path = show ? arrowUpPath : arrowDownPath;
    rightIconLabel->setPixmap(QPixmap(path).scaled(iconSize, iconSize, Qt::KeepAspectRatio,
                                                   Qt::SmoothTransformation));
}

void ThinkingButton::setThinkEnd()
{
    QTime end = QTime::currentTime();
    thinkTimeLength = startThinkTime.secsTo(end);
    textLabel->setText(QString(tr("已深度思考(用时%1秒)")).arg(thinkTimeLength));
    textLabel->adjustSize();
    updateSize();
}

void ThinkingButton::setThinkTimeLength(int secs)
{
    thinkTimeLength = secs;
    textLabel->setText(QString(tr("已深度思考(用时%1秒)")).arg(thinkTimeLength));
    textLabel->adjustSize();
    updateSize();
}

int ThinkingButton::getThinkTimeLength()
{
    return thinkTimeLength;
}
