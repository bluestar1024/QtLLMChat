#ifndef MESSAGEWIDGET_H
#define MESSAGEWIDGET_H

#pragma once
#include "listwidget.h"
#include "thinkingbutton.h"
#include "thinkbackwidget.h"
#include "thinkwidget.h"
#include "textshow.h"
#include "codeshow.h"
#include "textwidget.h"
#include "loadingwidget.h"
// #include "funwidget.h"
#include "copybutton.h"
#include "pushbutton.h"
#include "textboxwidget.h"
#include "imagelabel.h"

#include <QtWidgets/QWidget>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QLabel>
#include <QtCore/QTimer>
#include <QtCore/QRegularExpression>
#include <QtCore/QMetaObject>
#include <QtCore/QMargins>
// #include <QtCore/QQueue>

// extern const QString imagesDir;

class AppContext;

class MessageWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MessageWidget(AppContext *appContext, const QString &text,
                           std::function<void()> copyFun, std::function<void()> renewResponseFun,
                           std::function<void(MessageWidget *)> widgetResizeFun,
                           std::function<void(bool)> getSetTextingFun,
                           std::function<void()> executeNextFun, ListWidget *listWidget,
                           QList<int> &thinkTimeLengthList, int thinkTimeIndex, bool isUser = true,
                           bool thinkIsExpand = true, int maxWidth = 745,
                           QWidget *parent = nullptr);
    ~MessageWidget();

    // template <typename T>
    // void connectResizeFinished(T *receiver, void (T::*slot)());
    // template <typename T>
    // void connectSetTexting(T *receiver, void (T::*slot)(bool));
    // template <typename T>
    // void connectExecuteNext(T *receiver, void (T::*slot)());
    // void toggleWidget();
    void breakHandle();
    void abortRendering();
    void removeRenewResponseButton();
    void removeLoadingWidget();
    void updateFunWidgetSize(qreal curDpi, qreal initDpi);
    // 跨 DPI 屏拖动未释放鼠标时的轻量刷新（与重建链效果一致但不重建控件）：
    // 文本块/代码块重设字体与宽度、思考按钮与复制按钮按比例缩放，最后重算
    // 本控件尺寸；释放鼠标后的完整重建仍会按新字号重建一次
    void updateSize(qreal curDpi, qreal lastDpi, int newMaxWidth);
    bool getThinkIsExpanded();
    void showFunWidget();
    void hideFunWidget();
    bool isRenderingAborted() const { return renderingAborted; }

    void setSize();
    void setText(const QString &text);
    QString getText();
    bool getIsUser();
    TextWidget *getTextWidget();
    TextBoxWidget *getTextBoxWidget();
    bool getIsRemoveloadingWidget();
    void syncThinkTimeLength();
    ListWidget *getListWidget();
    bool hasSelectedText();
    QString getSelectedText();

signals:
    void resizeFinished(MessageWidget *);
    void setTexting(bool);

private slots:
    void onSizeFinished();
    void thinkButtonClicked();

private:
    AppContext *appContext;

    struct CodeBlock
    {
        QString language;
        QString code;
        QString endMarker;
        // 代码块在原文中的区间 [start, end)：start 指向起始围栏（含其前导缩进），
        // end 指向代码内容之后（含结尾围栏），供调用方按偏移切分原文
        int start;
        int end;
        // 起始围栏的前导空格数（列表项内嵌套代码块，如 "   ```python" 的 3）：
        // 0 表示顶格围栏；CodeShow 左侧按此留出等宽空白实现缩进显示
        int indent;
    };

    void buildUserUi();
    void buildAiUi();
    void buildAiUiImpl();
    void setTextImpl(const QString &text);
    QList<CodeBlock> extractCodeBlocks(const QString &text);
    void parseThinkAndResult(const QString &txt, QString &think, QString &result, bool &thinkEnd);
    void adjustAiTextWidgetSize();
    // 嵌套代码块（带缩进围栏）的显示容器：在 CodeShow 左侧留与围栏缩进等宽的空白，
    // 使嵌套在列表项内的代码块视觉上缩进显示；indent <= 0 时返回 nullptr（无需容器）
    QWidget *createCodeShowHost(CodeShow *codeShow, int indent);

    QString copyImagesPath;
    QString copyHoverImagesPath;
    QString renewResponseImagesPath;
    QString renewResponseHoverImagesPath;

    QString text;
    std::function<void()> copyFun;
    std::function<void()> renewResponseFun;
    std::function<void(MessageWidget *)> widgetResizeFun;
    std::function<void(bool)> getSetTextingFun;
    std::function<void()> executeNextFun;
    ListWidget *listWidget;
    QList<int> &thinkTimeLengthList;
    int thinkTimeIndex;
    bool isUser;
    bool thinkIsExpand;
    int maxWidth;

    ImageLabel *imageLabel;
    TextShow *textShow;
    TextWidget *textWidget;
    QVBoxLayout *textLayout;
    TextBoxWidget *textBoxWidget;
    QVBoxLayout *textBoxLayout;
    ThinkingButton *thinkButton;
    ThinkBackWidget *thinkBackWidget;
    QVBoxLayout *thinkBackVLayout;
    QVBoxLayout *subVLayout1;
    QVBoxLayout *subVLayout2;
    QHBoxLayout *mainHLayout;
    LoadingWidget *loadingWidget;
    QWidget *funWidget;
    QHBoxLayout *funHLayout;
    CopyButton *copyButton;
    PushButton *renewResponseButton;
    // 复制/重新生成按钮与 funWidget 的 144 DPI 基准尺寸（构造常量为基准）。
    // 跨屏时按目标 DPI 绝对换算，不再就当前像素乘比例（会逐次累积取整误差）
    QSize baseCopyButtonSize;
    QSize baseRenewResponseButtonSize;
    QSize baseFunWidgetSize;
    QMargins baseFunHLayoutMargins;
    int baseFunHLayoutSpacing;
    // 上述基准当前对应的 DPI（构造时为 144）
    qreal funSizeDpi;
    // 本控件内部布局常量的当前 DPI：构造时取 AppContext 的当前屏 DPI，
    // 轻量刷新（updateSize）时更新；所有 144 基准像素常量按它绝对换算
    qreal layoutDpi;
    // 144 基准像素 → 当前 layoutDpi 下的物理像素（最小值 1）
    int px(int base) const;

    bool thinkButtonHaveCreated;
    QString thinkText;
    QString resultText;
    bool thinkTextIsRecvEnd;
    bool isRecvFirst;
    bool funWidgetIsShow;
    bool loadingWidgetIsRemove;
    bool renewResponseButtonIsRemove;
    // 外部清空/销毁本控件前（新建聊天、切换聊天记录、窗口重建）置位：
    // 渲染等待循环立即退出，且 setText/buildAiUi 不再访问随后会被销毁的成员控件
    bool renderingAborted;
    // 渲染栈深度（setText/buildAiUi 运行期间 > 0）与待销毁标记：
    // abortRendering 只标记不销毁，待渲染栈完全退出后才 deleteLater，
    // 保证嵌套事件循环（loop.exec）与其后续渲染代码执行期间本控件不被销毁
    int renderDepth;
    bool destroyPending;

    QEventLoop loop;
    QTimer checkTimer;
    // QQueue<QTimer *> processQueue;

    QList<ThinkWidget *> thinkTextShowList;
    QList<CodeShow *> thinkCodeShowList;
    QList<TextShow *> resultTextShowList;
    QList<CodeShow *> resultCodeShowList;
    // 与 thinkCodeShowList/resultCodeShowList 平行的缩进容器列表：
    // 无缩进（顶格围栏）的代码块对应 nullptr
    QList<QWidget *> thinkCodeShowHostList;
    QList<QWidget *> resultCodeShowHostList;
};

// template <typename T>
// void MessageWidget::connectResizeFinished(T *receiver, void (T::*slot)())
// {
//     connect(this, &MessageWidget::resizeFinished, receiver, slot);
// }

// template <typename T>
// void MessageWidget::connectSetTexting(T *receiver, void (T::*slot)(bool))
// {
//     connect(this, &MessageWidget::setTexting, receiver, slot);
// }

// template <typename T>
// void MessageWidget::connectExecuteNext(T *receiver, void (T::*slot)())
// {
//     if (isUser)
//         textShow->connectExecuteNext(receiver, slot);
// }

#endif // MESSAGEWIDGET_H
