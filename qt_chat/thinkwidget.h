#ifndef THINKWIDGET_H
#define THINKWIDGET_H

#pragma once
#include "webengineview.h"
#include "markdownparser.h"
#include "htmlrenderer.h"

#include <QtWidgets/QWidget>
#include <QtGui/QFont>
#include <QtGui/QFontMetricsF>
#include <QtWidgets/QHBoxLayout>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtCore/QFileInfo>
#include <QtCore/QVector>

// extern const QString fontFilePath;
// extern const QString mathjaxScriptPath;
// extern const int windowFontPixelSize;

class AppContext;
class WebEngineView;
class QShowEvent;

class ThinkWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ThinkWidget(AppContext *appContext, const QString &text = "",
                         std::function<void()> sizeFinishFun = nullptr, int maxWidth = 810,
                         QWidget *parent = nullptr);
    ~ThinkWidget();

    void setText(const QString &text);
    QString getText();
    // 旧控件被摘除/即将销毁前调用（新建聊天、切换记录、窗口重建）：
    // 停止尺寸探测定时器、中止页面加载并断开 page 信号，避免其异步回调
    // （loadFinished/contentsSizeChanged/runJavaScript 结果）在控件销毁前
    // 进入后续事件循环（如新会话渲染的嵌套等待）中触发
    void stopPendingWork();
    // void toggleWidget();
    bool hasSelectedText() const;
    QString getSelectedText() const;
    // void setIsEmitSizeFinish(bool flag);
    // bool getIsEmitSizeFinish();
    void setIsSizeFinish(bool flag);
    bool getIsSizeFinish();
    int getMaxWidth() const { return maxWidth; }
    // 跨 DPI 屏拖动未释放鼠标时的轻量刷新（不重建控件、不重载页面）：
    // 重设字体与页面内像素字号、按新最大宽度重设初始宽度，随后由内容量测
    // 回调按新字号回写精确尺寸（否则未释放前文本仍按旧屏字号显示）
    void updateSize(qreal curDpi, qreal lastDpi, int newMaxWidth);
    // 隐藏/最小化/关屏期间跨 DPI 轻量刷新时页面视口可能长期不同步，量测被
    // 放弃后保留的是粗略换算尺寸；重新显示时再触发一次量测，避免停留在
    // 错误尺寸（75.txt：首个 thinkWidget 文本不显示）
    void showEvent(QShowEvent *event) override;

signals:
    void setSizeFinished();
    // 一次 updateSize() 请求对应的页面重排+量测已完成（含放弃量测的收敛路径）：
    // 供 MainWindow 系统缩放变更时等待全部消息视口更新稳定后再解除冻结
    void updateSizeFinished(ThinkWidget *widget);

protected:
    WebEngineView *webEngineView;
    QHBoxLayout *mainHLayout;
    QSize webEngineSize;
    QTimer *updateSizeTimer;
    bool isSetTextEnd;
    // bool isEmitSizeFinish;
    bool isSizeFinish;
    // 页面加载流程是否已结束（loadFinished 到达，无论成败）：用于区分
    // "加载中尺寸未稳定"与"已加载但内容为空（高度 0）"两种量不到正尺寸的情形
    bool isPageLoaded;
    // 页面加载完成后连续量到无效尺寸（w/h <= 0）的次数：空内容块（如流式
    // 输出中未闭合的 "**" 解析后无 HTML 输出）高度恒为 0，限次后按当前
    // 尺寸收敛，避免渲染等待循环永远等不到 isSizeFinish 而卡死
    int invalidSizeCount;
    // 页面视口宽度与控件宽度未同步时的等待次数（跨 DPI 轻量刷新后重排
    // 尚未提交）：限次后放弃本次量测，避免隐藏控件下无限轮询
    int viewportMismatchCount;
    // 最近一次 updateSize() 请求尚未发出 updateSizeFinished() 信号
    bool sizeUpdatePending = false;
    bool waitForValidSize();
    // 144 基准像素 → 当前屏 DPI 下的物理像素（供子类按当前 DPI 换算布局常量）
    int scaledPx(int base) const;
    // 结束本次 updateSize() 请求并通知等待方（重复调用仅首次生效）
    void notifySizeUpdateFinished();

private slots:
    void onPageLoadFinished(bool success);
    void onContentsSizeChanged(const QSizeF &size);
    virtual void onUpdateSize();

private:
    AppContext *appContext;

    // void measureText(const QString &text, int &labelWidth, int &labelHeight) const;
    QString htmlReplaceText(const QString &text) const;
    struct TableInfo
    {
        // 表格块在原文中的区间 [start, end)：end 指向最后一行行尾的换行符
        // （不含），无换行时为文本末尾——切分后段文本时从该换行符起算
        int start = -1;
        int end = -1;
        QStringList items;
        QStringList alignList;
        int row = 0;
        int col = 0;
        bool complete = false;
    };
    QVector<TableInfo> getTables(const QString &text) const;
    bool isTableRow(const QString &line) const;
    QStringList splitTableRow(const QString &row) const;
    QString buildHtmlText(const QString &text) const;
    QString tableToHtml(const TableInfo &tbl) const;
    QString markdownToHtml(const QString &text) const;
    QString getAlignmentClass(const QString &fmt) const;

    QString text;
    std::function<void()> sizeFinishFun;
    int maxWidth;

    QFont font;
    QFontMetricsF *fontMetrics;

    QString mathJaxCdn;
    QString htmlText;
    QString fullHtmlText;
};

#endif // THINKWIDGET_H
