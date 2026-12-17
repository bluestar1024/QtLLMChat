#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#pragma once
#include "widget.h"
#include "titlewidget.h"
#include "funwidget.h"
#include "listwidget.h"
#include "texteditfull.h"
#include "splitter.h"
#include "frame.h"
#include "settingwidget.h"
#include "chatrecordswidget.h"
#include "chatrecordstore.h"
#include "messagethread.h"
#include "messagewidget.h"
#include "itemwidget.h"
#include "messagethread.h"
#include "printlabel.h"
#include "appcontext.h"

// #include <windowsx.h>
#ifdef Q_OS_WIN
#  include <qt_windows.h>
#  include <Windowsx.h>
#  include <dwmapi.h>
#  pragma comment(lib, "user32.lib")
#  pragma comment(lib, "dwmapi.lib")
#  pragma comment(lib, "gdi32.lib")
#  pragma comment(lib, "shcore.lib")
#endif

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QGraphicsDropShadowEffect>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QListWidgetItem>
#include <QtCore/QUrl>
#include <QtCore/QTimer>
#include <QtCore/QString>
#include <QtCore/QByteArray>
#include <QtGui/QScreen>
#include <QtWidgets/QApplication>
#include <QtCore/QVariant>
#include <QtCore/QPropertyAnimation>
#include <QtCore/QQueue>
#include <QtGui/QWindow>
// #include <QtQuick/QQuickWindow>
#include <QtGui/QWindowStateChangeEvent>

// enum class RegionEnum : int {
//     Left = 0,
//     Right,
//     Top,
//     Bottom,
//     LeftTop,
//     LeftBottom,
//     RightTop,
//     RightBottom,
//     Title,
//     Button,
//     Middle
// };

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    // void paintEvent(QPaintEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    // void mouseDoubleClickEvent(QMouseEvent *event) override;
    // void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void titleWidgetInit();
    void funWidgetInit();
    void settingWidgetInit();
    void chatRecordsWidgetInit();
    void checkGraphicsBackend();
    void applyDWMShadow();
    // 按窗口所在屏 DPI 换算的像素字号应用 QToolTip 提示字体（提示显示前
    // 按钮还会按自身所在屏再校正一次，避免初始化时沿用主屏 DPI 使字号偏大）
    void applyToolTipFont();
    // 统一的屏幕 DPI 转换入口：窗口所在屏 DPI 变化时（跨屏拖动结束、系统缩放
    // 设置改变、首次显示时被系统放到 DPI 不同的屏上）重算像素字号，并驱动
    // resizeEvent 的 isDpiChanged 缩放链——窗口与全部部件按 DPI 比例缩放、
    // 各部件 updateSize 重设几何与字体、消息部件（WebEngineView/CodeEditor）
    // 以新字号更新。atomicRefresh=true 用于系统缩放变更等非拖拽场景：先冻结
    // 画面等待全部 MessageWidget 子视口重排量测完成，再一次性应用窗口几何并
    // 重绘，避免过渡期显示上一比例的旧字体残影
    void applyScreenDpiChange(int newDpi, bool atomicRefresh = true);
    // 窗口所在屏变化（QWindow::screenChanged）：系统 DPI 设置变更时窗口在
    // 拓扑重算中会临时跨屏再回到原屏，期间按临时屏 DPI 执行过缩放链，回到
    // 原屏后没有可靠的 WM_DPICHANGED 时序，界面会停留在临时屏字号/尺寸上
    // （整体偏大）。这里在屏变化后自动按窗口实际所在屏 DPI 校正（拖拽中由
    // resizeEvent 拦截路径处理，释放时 WM_EXITSIZEMOVE 兜底）
    void onScreenChanged(QScreen *newScreen);
    // 显示拓扑变化（插拔/断电重连/RDP/改缩放）后重建缓存的屏列表并重连 DPI 信号
    void refreshScreenList();
    // DPI 稳定后校验（延迟一段时间再比较窗口实际所在屏 DPI 与 curDpi）：
    // 系统缩放设置变更期间 Qt 报告的屏/DPI 会短暂错误，校正所依赖的屏信号
    // 可能不再到达或来得过早，这里作为兜底保证界面最终自动回到正确字号/尺寸
    void scheduleDpiSettleCheck();
    // 按物理尺寸基准换算某 DPI 下的窗口目标尺寸（baseWindowSize × dpi /
    // baseWindowDpi）：跨屏拖动与系统缩放变化统一用该基准，避免系统在 DPI
    // 切换过渡期临时缩放窗口污染尺寸基准，导致来回拖动后窗口/部件比例失常
    QSize dpiScaledSize(qreal dpi) const;
    // 按 144 DPI 基准重设分栏的两个容器：chatShowWidget / chatInputWidget 的
    // 最小高度与两个布局的内边距都参与 DPI 换算（固定像素在低 DPI 屏上物理
    // 偏大、高 DPI 屏上偏小）
    void applyLayoutDpiScale(qreal dpi);
    // 按 144 DPI 基准重设 splitter 中 chatInputWidget 的高度：QSplitter 在窗口
    // resize 时保持既有比例/子项尺寸分配，不会按 sizeHint 随屏 DPI 换算，
    // 不重设则低 DPI 屏上输入框保持 144 DPI 的像素高度、物理偏高
    void applyChatInputHeightForDpi();
    // 把 splitter 中 chatInput pane 的当前高度折算回 144 DPI 基准并写回
    // baseChatInputHeight：用户拖动胶囊或分隔条改变高度后调用，跨屏/窗口缩放
    // 期间的临时布局不会走到这里，避免污染基准
    void writeBackChatInputHeightBase();
    // 按 144 DPI 基准重设两个浮动提示标签（emptyTextLabel / textCopyLabel）的
    // 位置：纵向取标题栏 + 功能栏 + 聊天显示区高度（均已由各自的 DPI 缩放链
    // 换算）+ 基准间距（同样按 dpi 换算），横向在窗口内居中
    void updateFloatingLabelPosition(qreal dpi);
#ifdef Q_OS_WIN
    // 取当前原生窗口句柄：仅当平台窗口已创建完成时返回有效句柄，否则返回
    // nullptr；不做任何创建动作（对比 winId() 会触发窗口创建——在窗口创建
    // 过程中分发的消息处理里调用会造成创建重入、CreateWindowEx 失败）
    HWND nativeHandle() const;
#endif
    // 确保窗口样式包含边缘拉伸所需的位（WS_THICKFRAME 等）：Qt 平台层在部分路径
    // 会按 windowFlags 重算样式整体写回 GWL_STYLE（FramelessWindowHint 窗口不含
    // 这些位），一旦丢失鼠标将无法拖拽窗口边缘；检测缺失时补齐并重算非客户区
    void ensureFrameStyle(const char *reason);
    // 轻量检查窗口样式，缺失时延迟到事件循环空闲补齐：供 WM_NCCALCSIZE /
    // WM_NCHITTEST / WM_ENTERSIZEMOVE / WM_EXITSIZEMOVE 等高频或在拖拽模态
    // 循环内触发的消息处理调用，避免在消息处理过程中同步重写样式
    void scheduleFrameStyleEnsure();
    // 诊断：鼠标在拉伸边缘/非拉伸区之间切换时打印一次当前命中区域与窗口样式
    void logHitTestRegion(const char *region);
    // 判断 WM_DPICHANGED 是否属于“调整非窗口所在屏缩放比例”触发的系统伪通知：
    // Windows 的窗口位置记忆会在调整其它屏缩放时向本窗口发送其它屏 DPI/旧位置
    // 的建议矩形，合法 DPI 变化（窗口所在屏缩放/跨屏拖动）在消息到达时窗口所在
    // 显示器 DPI 已等于 newDpi 且建议矩形仍在本窗口显示器内
    bool isForeignDpiChange(HWND hwnd, int newDpi, const RECT *suggested) const;
    // 吞掉伪 WM_DPICHANGED 后的状态复位：用 SWP_NOREDRAW 做 1px nudge 再恢复原位，
    // 让系统把窗口内部 DPI 状态复位回当前显示器 DPI（同时吞掉嵌套的纠正消息），
    // 并记录短暂拦截窗口，用于在 WM_WINDOWPOSCHANGING 中否决系统随后发起的跨屏强移
    void suppressForeignDpiChange(HWND hwnd);
    // 伪 DPI 变化防护状态：nudge 期间吞掉嵌套消息；nudge 后短暂否决跨屏强制移动
    bool isDpiSyncNudging = false;
    qint64 foreignDpiSuppressUntil = 0;
    void isItemShowFull(QWidget *widget);
    // 窗口是否贴住当前屏工作区边缘（Aero Snap 半屏/四分之一屏、贴边最大化）：
    // 此时窗口几何由系统布局决定，DPI 缩放链不得按比例 resize 覆盖
    bool isSnappedToScreenEdge() const;
    bool isWindowMaximized() const;
    // ---- 睡眠唤醒/关屏再开屏的窗口还原 ----
    // 睡眠/关屏前记录窗口位置、尺寸、DPI 与所在屏身份；原屏回来后：
    //   - 睡眠唤醒：唤醒瞬间原屏不在则立即把窗口移回主屏（屏内相对位置
    //     不变，越界夹回主屏可用区域）；原屏在唤醒后 5 秒（拓扑稳定时长）
    //     内回来才还原，超时保持主屏现状
    //   - 关屏再开屏：原屏何时回来都还原
    // 事件来源：WM_POWERBROADCAST 的 PBT_APMSUSPEND/PBT_APMRESUME* 与
    // GUID_CONSOLE_DISPLAY_STATE（显示器电源开/关）通知
    void capturePowerRestoreSnapshot(bool suspend);
    void tryRestoreAfterPowerEvent();
    void restorePowerSnapshot();
    void clearPowerRestoreSnapshot();
    // 按名称/序列号/几何+DPI 在当前屏列表中查找快照对应的原屏（唤醒瞬间 EDID
    // 可能读不到、名称退化，单个判据都不可靠）
    QScreen *findPowerRestoreScreen() const;
    // 按窗口实际所在显示器的 DPI（GetDpiForWindow）校正缩放状态：
    // 睡眠唤醒超时不还原位置/尺寸后，防止窗口停在旧坐标而 Qt 仍按临时屏
    // DPI 记账，导致原屏回来时物理尺寸放大（1.5 倍）
    void reconcileDpiWithActualMonitor();
    // 睡眠唤醒（PBT_APMRESUME* 或心跳检测到睡眠时间跳变）：把快照升级为睡眠
    // 场景，从此刻起算还原稳定时长，并立即尝试还原
    void onSuspendWakeObserved(const char *source);
    // 以“此刻 + 还原稳定时长”重设还原截止线（取较晚者）：显示器上电/会话解锁
    // 才是用户真正回来的时刻，自动唤醒可能比它早十几秒（71.txt）
    void extendRestoreDeadline(const char *reason);
    // 唤醒后安全网：超过稳定时长仍未见到原屏且窗口悬在原屏坐标时移回主屏，
    // 避免窗口永久不可见（最小化窗口不抢占）
    void scheduleSuspendSafetyNet();
    // 睡眠唤醒且原屏未回来：窗口若仍停在原屏坐标（睡眠期间系统只改了屏归属
    // 没挪坐标），将其移回主屏——屏内相对位置不变，越界部分夹回主屏可用
    // 区域，再按主屏 DPI 缩放（物理尺寸几乎不变）
    void relocateAfterSuspendWake();
    // void regionDivision();
    // void UiStretch();
    // void UiDrag(QPoint globalPos);
    void messageFinish();
    void textCopy();
    // 重新生成响应：从消息列表末尾向前找最后一条用户消息重新发起请求。
    // isAutoRetry=true 表示空文本自动重试来源（AI 空回复时自动重新响应），
    // 受 maxEmptyRenewCount 次数上限约束，且用户主动停止后立即结束重试链
    void messageRenewResponse(bool isAutoRetry = false);
    // 新建聊天记录会话并写入消息（对应原"新建记录文件"），withholdCurSession
    // 为 true 时仅写库、不把新会话设为当前会话
    void createChatRecordSession(bool withholdCurSession, const QList<ChatMessageRecord> &messages);
    void saveCurChatRecord(bool withholdCurSession = false);
    void chatRecordsGenerateItem(QString searchText = "");
    void generateCurChatRecord(bool lastIsToggle = true, bool useThinkExpandList = false);
    // 流式追加期间被按下界面的移动/拉伸（DefWindowProc 会启动原生模态循环，压在
    // MessageWidget 的渲染等待 QEventLoop::exec 之上，导致松开鼠标前该 setText
    // 无法返回、流式停摆）：nativeEvent 在渲染等待进行中暂缓启动，等渲染等待结束
    // 后由本函数在顶层用当前光标位置重放 WM_NCLBUTTONDOWN，交回 DefWindowProc 启动
    // 真正的 OS 模态循环——snap 靠边效果完整保留
    void replayNativeResize();
    void cancelPendingNativeResize();
    // 切换聊天记录/新建聊天的重入保护：generateCurChatRecord 创建 MessageWidget 时会进入
    // 渲染等待的嵌套事件循环，快速连续点击的记录列表事件会在构建中途重入本流程。
    // 重入时只记录最新目标，等当前流程（切换/重建）结束后统一执行，避免半成品列表
    // 被写回数据库（会话记录被截断）、新旧会话消息混入同一列表（显示与记录不符）。
    // sessionId 为会话 id（-1 表示新建聊天）
    void requestChatRecordSwitch(int sessionId, bool isNewChat);
    // 真正执行一次会话切换/新建聊天：停止接收线程、保存当前记录、清空列表后重建/置空
    void applyChatRecordSwitch(int sessionId, bool isNewChat);
    // 会话切换/新建聊天时停止接收链：清空积压队列、复位流式渲染状态、
    // 断开接收链上指向旧消息控件的裸指针（旧控件随后被 deleteLater/clear 销毁）
    void resetRecvChain();
    // 按聊天记录部件的展开状态计算 chatShow 宽度（不读取 chatShow->width()，
    // 避免展开/收起动画过程中读到的中间宽度影响 MessageWidget 最大宽度）
    int chatShowWidth(bool recordsExpanded) const;
    // MessageWidget 的最大宽度：与展开状态无关，未展开时约为 chatShow 宽度的 2/3，
    // 展开时 AI 消息达到该宽度后右边缘与用户消息 ImageLabel 右边缘对齐
    int messageWidgetMaxWidth() const;
    // 按指定主部件宽度与 DPI 计算 MessageWidget 最大宽度：系统缩放冻结切换时
    // 主窗口尚未 resize，需提前按目标尺寸算出刷新用的最大宽度
    int messageWidgetMaxWidthForWidth(int mainWidgetWidth, qreal dpi) const;
    // 冻结旧画面，等待本次 DPI 刷新触发的全部 ThinkWidget 量测回调稳定（含超时兜底）
    void waitForAtomicDpiMessageRefresh(const QList<MessageWidget *> &widgets,
                                        quint64 generation);
    // 系统缩放变更在 WM_DPICHANGED 进入平台层处理前预刷新消息内容：Qt 平台层会
    // 在收到该消息时立即把原生窗口改到新 DPI 建议矩形，若此时内容尚未更新，
    // 新窗口尺寸中会短暂显示上一比例的旧内容形成残影。这里先冻结画面完成全部
    // MessageWidget 重排量测，随后交回 Qt 处理窗口几何，resizeEvent 链尾一次切换
    void beginAtomicDpiPreRefresh(int newDpi, const QRect &suggestedRect);
    void finishAtomicDpiRefresh(quint64 generation);
    // 按当前 chatShow 宽度同步单个 item 部件的尺寸、布局边距与 sizeHint
    void updateItemLayout(QWidget *itemWidget, MessageWidget *messageWidget, QListWidgetItem *item);
    // 聊天记录部件展开/收起后只调整 item 布局边距，不重建 MessageWidget
    void messageWidgetItemRelayout();
    // 跨 DPI 屏拖动未释放鼠标前的轻量刷新：按新 DPI 重设各 MessageWidget
    // 内文本/代码块的字体与尺寸（不重建控件，避免阻塞拖拽模态循环），
    // 使消息区域在未释放鼠标时就呈现正确比例
    void messageWidgetUpdateSize(qreal curDpi, qreal lastDpi, int maxWidthOverride = -1);
    // 非拖拽宽度变化（最大化/恢复/Snap/程序化 resize）与 DPI 过渡的立即刷新：
    // 0ms 单次触发合并同一事件循环内的多次请求；fromDpi/toDpi 有效时表示
    // DPI 过渡（DPI 链尾传入 lastDpi/curDpi），一次过渡只换算一次
    void scheduleMessageImmediateRefresh(qreal fromDpi = 0, qreal toDpi = 0);
    void refreshMessageWidgetsImmediate();
    // 拖拽中的宽度轻量刷新调度：拖拽期间 resizeEvent/WM_SIZE 触发非常频繁，
    // 按 80ms 合并后统一执行一次；释放后定时器仍会补上最终宽度
    void scheduleMessageWidthRefresh();
    void refreshMessageWidgetsDuringDrag();
    // 按“待应用 DPI 对 + 当前窗口宽度”执行一次轻量刷新；最大宽度与 DPI 均
    // 未变化时跳过
    void refreshMessageWidgets(qreal fromDpi, qreal toDpi);

    // 用户消息 item 的右侧留白：用户消息 ImageLabel 右边缘与 chatShow 右边缘的距离，
    // 同时也是 AI 消息达到最大宽度时右边缘的对齐基准（144 基准值）
    static constexpr int itemRightMargin = 25;
    // item 布局的上下留白（144 基准值）
    static constexpr int itemVerticalMargin = 5;
    // MessageWidget 最大宽度下限，避免窗口过窄时算出非正值（144 基准值）
    static constexpr int minMessageWidgetMaxWidth = 300;
    // 上述 144 基准常量按窗口当前 DPI 换算后的物理像素
    int itemRightMarginPx() const;
    int itemVerticalMarginPx() const;
    int minMessageWidgetMaxWidthPx() const;
    // 空文本自动重新响应（AI 空回复自动重试）的最大次数上限
    static constexpr int maxEmptyRenewCount = 5;

    AppContext *appContext;

    // QQuickWindow *qwindow;

    FunWidget *chatFun;
    ListWidget *chatShow;
    TextEditFull *chatInput;
    Widget *chatShowWidget;
    Widget *chatInputWidget;
    Widget *contentWidget;
    QVBoxLayout *chatShowVLayout;
    QVBoxLayout *chatInputVLayout;
    QVBoxLayout *contentVLayout;
    Splitter *splitter;
    Widget *mainWidget;
    QVBoxLayout *mainVLayout;
    TitleWidget *titleWidget;
    QList<MessageWidget *> messageWidgetList;
    QQueue<QString> messageQueue;
    QList<int> thinkTimeLengthList;
    SettingWidget *settingWidget;
    ChatRecordsWidget *chatRecordsWidget;
    QPropertyAnimation *settingAnimationMove;
    QPropertyAnimation *chatRecordsAnimationMove;
    bool settingWidgetIsOpen;
    bool chatRecordsWidgetIsOpen;
    // 当前会话 id（-1 表示无当前会话，即新聊天）
    int curChatSessionId = -1;
    PrintLabel *emptyTextLabel;
    PrintLabel *textCopyLabel;

    bool isShowFirst;
    bool isProcessing;
    // generateCurChatRecord 正在按会话加载构建消息列表（列表为半成品，禁止序列化写回数据库）
    bool isBuildingChatRecord;
    // 上一次构建被连续点击中止（列表只含部分消息，不代表任何会话的完整内容）
    bool isChatRecordBuildAbandoned;
    // 切换聊天记录/新建聊天流程执行中（含被推迟目标的执行阶段）
    bool isSwitchingChatRecord;
    // 构建期间收到、等待执行的切换目标（快速连续点击只保留最后一次）
    bool hasPendingChatSwitch;
    bool pendingChatSwitchIsNewChat;
    int pendingChatSessionId = -1;
    bool pushButtonIsPress;
    QScreen *lastScreen;
    QScreen *curScreen;
    qreal initDpi, lastDpi, curDpi;
    bool screenChanged;
    QList<bool> thinkExpandedList;
    bool isSending;
    bool isThreadFinished;
    bool isContinueShow;
    // 空文本自动重新响应（AI 空回复自动重试）的已执行次数：达到
    // maxEmptyRenewCount 上限或用户主动停止（thread->stop）后结束本次重试链
    int emptyRenewCount = 0;
    // bool isScreenMax;
    // bool isScreenHalf;
    // QRect lastNormalGeometry;
    // 最近一次普通（非最大化/非贴边/非最小化）状态下的窗口几何与 DPI：
    // 最大化时记录快照用（Qt normalGeometry 在无边框窗口上带 DWM 边框偏移）
    QRect lastNormalGeometry;
    qreal lastNormalDpi = 0;
    void rememberNormalGeometry();
    // DPI 缩放的物理尺寸基准（见 dpiScaledSize）：只在用户主动改变窗口尺寸时
    // 更新；系统在 DPI 切换过渡期临时缩放窗口、DPI 缩放链内部的 resize 都
    // 不更新，保证多次跨屏拖动 / 系统缩放设置变化后尺寸不漂移
    QSize baseWindowSize;
    qreal baseWindowDpi;
    // 睡眠唤醒/关屏再开屏前的窗口现场：窗口几何/DPI/尺寸基准 + 原屏身份
    // （名称/序列号/几何+DPI）。suspend 为 true 表示睡眠场景（带还原截止时刻），
    // 为 false 表示关屏场景（原屏何时回来都还原）
    struct PowerRestoreSnapshot {
        bool valid = false;
        bool suspend = false;
        qint64 deadlineMs = 0;
        // 唤醒后是否已把窗口按“原屏未回来”的规则定位到主屏（moveWindowToPrimary）。
        // 超时判定据此区分“窗口已被主屏接管”和“窗口从未离开原屏坐标”：
        // 系统在原屏回来时可能先把窗口拉回原坐标，几何判断不可靠
        bool relocated = false;
        // 快照时窗口处于最大化：windowGeometry 记录的是普通（还原）几何，
        // 还原/定位几何后再重新最大化
        bool maximized = false;
        QRect windowGeometry;
        qreal windowDpi = 0;
        QSize windowBaseSize;
        qreal windowBaseDpi = 0;
        QString screenName;
        QString screenSerial;
        QRect screenGeometry;
        int screenDpi = 0;
    };
    PowerRestoreSnapshot powerRestore;
    // 按名称/序列号/几何+DPI 在屏列表中查找快照对应的屏（唤醒瞬间 EDID 可能
    // 读不到、名称退化，单个判据都不可靠）
    static QScreen *findScreenForSnapshot(const PowerRestoreSnapshot &snapshot);
    // 按快照把窗口定位到主屏（屏内相对位置不变、夹取、主屏 DPI 缩放）。
    // 最小化时先改写 WINDOWPLACEMENT 恢复位置，否则系统恢复窗口会按最小化
    // 前的位置覆盖移动结果
    void moveWindowToPrimary(const PowerRestoreSnapshot &snapshot, const char *reason);
    // 睡眠超时后原屏回来：系统可能延迟（本机实测约 1 秒，不确定）按旧位置把
    // 窗口拉回原屏。跳过还原后进入看守期：窗口一旦落入原屏即按唤醒规则移回
    // 主屏；用户开始拖动窗口（意图放置）或到期即撤销
    struct KeepOffScreenGuard {
        bool active = false;
        qint64 expireMs = 0;
        PowerRestoreSnapshot snapshot;
    };
    KeepOffScreenGuard keepOffGuard;
    void enforceKeepOffScreen();
    // RegisterPowerSettingNotification（GUID_CONSOLE_DISPLAY_STATE）注册句柄
    void *powerNotifyHandle = nullptr;
    // RegisterSuspendResumeNotification 注册句柄：Modern Standby 下 PBT_APM*
    // 广播不一定送达，注册后由系统直接投递睡眠/唤醒通知
    void *suspendResumeHandle = nullptr;
    // 会话解锁通知（wtsapi32.dll 动态加载）：锁屏时真正“回来”发生在解锁
    // 之后，解锁时刻也作为唤醒锚点（与显示器上电取较晚者）
    void *wtsApiModule = nullptr;
    void *wtsRegisterFn = nullptr;
    void *wtsUnregisterFn = nullptr;
    void *wtsHwnd = nullptr;
    bool wtsRegistered = false;
    // 显示器当前是否处于断电/关屏状态（GUID_CONSOLE_DISPLAY_STATE=0）
    bool displayOffState = false;
    // 最近一次用户输入（鼠标/键盘）时刻：区分系统误最大化和用户主动最大化
    qint64 lastUserInputTick = 0;
    // 睡眠心跳（测试用，验证后移除）：PBT 唤醒通知可能缺失或迟到，用 1 秒
    // 定时器记录墙钟时间，间隔超过 6 秒判定发生睡眠，作为唤醒时刻的兜底
    qint64 suspendHeartbeatWallMs = 0;
    // chatInput 的高度基准（按 144 DPI 屏的像素高度，即“物理高度基准”）：
    // splitter 在窗口 resize 时保持既有比例分配，低 DPI 屏上 chatInputWidget
    // 不会按 sizeHint 自行缩小，需在 DPI 变化时据此重新分配 pane 高度；
    // 用户拖动 splitter 改变高度时回写（折算回 144 DPI）
    int baseChatInputHeight;
    // 胶囊拖动起点：按下时的鼠标全局纵坐标与 splitter 两 pane 的尺寸快照，
    // 拖动中据此一次性换算目标高度（不逐帧累加，避免取整误差累积）
    int chatInputGripStartY;
    QList<int> chatInputGripStartSizes;
    bool isSizeMoveDrag;
    // 拖拽中 WM_MOVING 检测到窗口中心进入 DPI 不同的屏（跨 DPI 屏拖动）：
    // 系统随后会按 DPI 缩放窗口并触发 resizeEvent，由 resizeEvent 提前执行
    // 完整 DPI 缩放链（见 resizeEvent 拦截），避免与释放时缩放链重复缩放
    bool isDpiDragPending;
    int pendingDragDpi;
    // 本次拖拽已在 resizeEvent 拦截中执行过 DPI 缩放链：
    // WM_EXITSIZEMOVE 的 DPI 分支据此跳过（curDpi 已更新）
    bool dpiDragHandled;
    // 本次拖拽中用户拖动窗口边缘拉伸过（收到 WM_SIZING）：此时最终尺寸是用户
    // 设定的尺寸，跨屏释放后不得按 DPI 基准覆盖（仅移动的跨屏拖动才按基准校正）
    bool userResizeDuringDrag;
    // 拖拽中消息宽度轻量刷新的节流定时器与上次刷新的最大宽度：
    // 单次触发型定时器保证一次拖拽中的连续 resize 只做一次刷新；
    // 最大宽度未变化（仅上下拉伸）时跳过，避免无谓的文本重新量测
    QTimer messageWidthRefreshTimer;
    // 非拖拽宽度变化（最大化/恢复/Snap/程序化 resize）与 DPI 过渡的立即
    // 轻量刷新：0ms 单次触发合并同一事件循环内的多次请求
    QTimer messageImmediateRefreshTimer;
    // 待应用的 DPI 过渡（from → to）：DPI 链尾设置、执行一次后清零；
    // 连续过渡合并为“最初 DPI → 最新 DPI”，保证一次过渡只换算一次
    qreal pendingRefreshFromDpi = 0;
    qreal pendingRefreshToDpi = 0;
    int lastMessageWidthRefreshMaxWidth = -1;
    // 被暂缓的界面移动/拉伸：渲染等待进行中收到 WM_NCLBUTTONDOWN 时记录命中区域，
    // 由 nativeResizeReplayTimer 轮询到渲染等待结束后在顶层重放（见 replayNativeResize）
    bool pendingNativeResize = false;
    int pendingNativeResizeHit = 0;
    // 本次被暂缓的按下是否构成双击的第二击：首击若在渲染等待中被吞掉，
    // 系统不会再生成 WM_NCLBUTTONDBLCLK，由这里配对并补发
    bool pendingPressIsDouble = false;
    // 最近一次被当作单击吞掉的标题栏点击（时间戳/屏幕坐标），用于识别双击
    qint64 lastDeferredClickTick = 0;
    QPoint lastDeferredClickPos;
    QTimer nativeResizeReplayTimer;
    // 正在补发非客户区按下（replayNativeResize / 点击补发）：nativeEvent 收到
    // 自己发出的 WM_NCLBUTTONDOWN 时不再暂缓，直接交给 DefWindowProc 启动模态循环
    bool isReplayingNativePress = false;
    // bool isChangeRectFirst;
    QList<QScreen *> screens;
    // RegionEnum regionDir;
    // int padding;
    // int cursorGlobalX;
    // int cursorGlobalY;
    // QPoint uiGlobalTL;
    // QPoint uiGlobalBR;
    // int uiRectWidth;
    // int uiRectHeight;
    // QPoint pressPosDistanceUiGlobalTL;
    bool isDpiChanged;
    // 系统缩放变更的冻结切换：进行中重入保护；消息已提前按目标 DPI 刷新完成
    // 时由 resizeEvent 链尾跳过再次调度消息刷新
    bool isAtomicDpiRefresh = false;
    bool dpiMessageRefreshPreCompleted = false;
    quint64 atomicDpiRefreshGeneration = 0;
    // bool mouseLeftButtonIsPress;
    QMap<QString, QVariant> widgetSizeDict;
    bool avoidRepeatSelfFun;
    bool first;
    // bool messageSendWidgetIsFinished;
    // int borderLen;
    // 样式补齐任务已排队标记：WM_NCCALCSIZE/WM_NCHITTEST 等高频消息里避免重复入队
    bool styleEnsurePosted = false;
    // 上一次 WM_NCHITTEST 命中区域（仅变化时打印诊断日志，避免高频噪声）
    QByteArray lastHitTestRegion;

    int currentScrollValue = 0;
    int maxScrollValue = 0;
    ChatRecordStore *chatRecordStore = nullptr;

    MessageWidget *messageSendWidget;
    MessageWidget *messageRecvWidget;
    ItemWidget *itemSendWidget;
    ItemWidget *itemRecvWidget;
    QHBoxLayout *itemSendHLayout;
    QHBoxLayout *itemRecvHLayout;
    QListWidgetItem *sendItem;
    QListWidgetItem *recvItem;
    MessageThread *thread;
    QString message;

    MessageWidget *messageWidget = nullptr;
    QHBoxLayout *itemHLayout = nullptr;
    ItemWidget *itemWidget = nullptr;
    QListWidgetItem *item = nullptr;

private slots:
    void onDpiChanged();
    // 输入框顶部胶囊拖动改高：按下记录起点快照，移动按位移调整 pane 高度，
    // 松手把结果写回高度基准（胶囊拖动取代了 splitter 分隔条）
    void chatInputResizeGripPressed(int globalY);
    void chatInputResizeGripMoved(int globalY);
    void chatInputResizeGripReleased();
    void uiMinimize();
    void uiMaximize();
    void uiClose();
    void settingButtonClicked();
    void chatRecordsUiAnimationMove(const QVariant &value);
    void chatRecordsUiMoveFinished();
    void setScrollValue();
    void showChatRecords();
    void showSearchRecords();
    void clearAllChatRecords();
    void generateChatRecord(QListWidgetItem *item);
    void messageWidgetResize(MessageWidget *selfMessageWidget);
    void sendMessage();
    void onExecuteNext();
    void startThread();
    void messageStart();
    void queueMessage(const QString &text);
    void recvMessage(const QString &text);
    void onThreadFinished();
    void getSetTexting(bool);
    void newChat();
};
#endif // MAINWINDOW_H
