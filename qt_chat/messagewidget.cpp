#include "messagewidget.h"
#include "appcontext.h"
#include "dpiutil.h"

#include <QtCore/QMutexLocker>
#include <QtCore/QPointer>

MessageWidget::MessageWidget(AppContext *appContext, const QString &text,
                             std::function<void()> copyFun, std::function<void()> renewResponseFun,
                             std::function<void(MessageWidget *)> widgetResizeFun,
                             std::function<void(bool)> getSetTextingFun,
                             std::function<void()> executeNextFun, ListWidget *listWidget,
                             QList<int> &thinkTimeLengthList, int thinkTimeIndex, bool isUser,
                             bool thinkIsExpand, int maxWidth, QWidget *parent)
    : QWidget(parent),
      appContext(appContext),
      text(text),
      copyFun(copyFun),
      renewResponseFun(renewResponseFun),
      widgetResizeFun(widgetResizeFun),
      getSetTextingFun(getSetTextingFun),
      executeNextFun(executeNextFun),
      listWidget(listWidget),
      thinkTimeLengthList(thinkTimeLengthList),
      thinkTimeIndex(thinkTimeIndex),
      isUser(isUser),
      thinkIsExpand(thinkIsExpand),
      maxWidth(maxWidth),
      imageLabel(nullptr),
      textShow(nullptr),
      textWidget(nullptr),
      textLayout(nullptr),
      textBoxWidget(nullptr),
      textBoxLayout(nullptr),
      thinkButton(nullptr),
      thinkBackWidget(nullptr),
      thinkBackVLayout(nullptr),
      subVLayout1(nullptr),
      subVLayout2(nullptr),
      mainHLayout(nullptr),
      loadingWidget(nullptr),
      funWidget(nullptr),
      funHLayout(nullptr),
      copyButton(nullptr),
      renewResponseButton(nullptr),
      baseCopyButtonSize(16, 16),
      baseRenewResponseButtonSize(16, 16),
      baseFunWidgetSize(isUser ? QSize(26, 26) : QSize(52, 26)),
      baseFunHLayoutMargins(5, 5, 5, 5),
      baseFunHLayoutSpacing(10),
      funSizeDpi(DpiUtil::kBaseDpi),
      layoutDpi(appContext->currentDpi()),
      thinkButtonHaveCreated(false),
      thinkText(""),
      resultText(""),
      thinkTextIsRecvEnd(false),
      isRecvFirst(true),
      funWidgetIsShow(false),
      loadingWidgetIsRemove(true),
      renewResponseButtonIsRemove(true),
      renderingAborted(false),
      renderDepth(0),
      destroyPending(false)
{
    setMouseTracking(true);

    connect(this, &MessageWidget::resizeFinished, this->widgetResizeFun);
    connect(this, &MessageWidget::setTexting, this->getSetTextingFun);

    imageLabel = new ImageLabel(this->appContext, isUser);
    textWidget = new TextWidget(isUser, layoutDpi);
    textLayout = new QVBoxLayout(textWidget);
    textLayout->setSpacing(0);
    if (this->isUser)
        textLayout->setContentsMargins(DpiUtil::scaleMargins(QMargins(5, 0, 5, 0), layoutDpi));
    else
        textLayout->setContentsMargins(DpiUtil::scaleMargins(QMargins(15, 5, 15, 5), layoutDpi));

    textBoxWidget = new TextBoxWidget();
    textBoxLayout = new QVBoxLayout(textBoxWidget);
    textBoxLayout->setSpacing(0);
    textBoxLayout->setContentsMargins(0, 0, 0, 0);

    funWidget = new QWidget();
    qDebug() << "MessageWidget funWidget:" << funWidget;
    funHLayout = new QHBoxLayout(funWidget);
    funHLayout->setContentsMargins(DpiUtil::scaleMargins(baseFunHLayoutMargins, layoutDpi));
    copyButton = new CopyButton(this->appContext, "复制");
    qDebug() << "this:" << this << "qobject_cast<MessageWidget *>(copyButton->parent()):"
             << qobject_cast<MessageWidget *>(copyButton->parent());
    copyButton->setFixedSize(DpiUtil::scaleSize(baseCopyButtonSize, layoutDpi));
    copyImagesPath = this->appContext->imagesDir() + "/copy.png";
    copyHoverImagesPath = this->appContext->imagesDir() + "/copy_hover.png";
    copyButton->setStyleSheet(QString("QPushButton{ border-image:url(%1); }"
                                      "QPushButton:hover{ border-image:url(%2); }")
                                      .arg(copyImagesPath, copyHoverImagesPath));
    connect(copyButton, &QPushButton::clicked, this->copyFun);
    funHLayout->addWidget(copyButton);
    // qDebug() << "this:" << this
    //          << "qobject_cast<MessageWidget *>(copyButton->parent()):" << copyButton->parent();
    // copyButton->setParent(this);
    // qDebug() << "this:" << this << "qobject_cast<MessageWidget *>(copyButton->parent()):"
    //          << qobject_cast<MessageWidget *>(copyButton->parent());
    copyButton->hide();

    if (!isUser) {
        renewResponseButton = new PushButton(this->appContext, "重新生成响应");
        renewResponseButton->setFixedSize(DpiUtil::scaleSize(baseRenewResponseButtonSize, layoutDpi));
        renewResponseImagesPath = this->appContext->imagesDir() + "/renewResponse.png";
        renewResponseHoverImagesPath = this->appContext->imagesDir() + "/renewResponse_hover.png";
        renewResponseButton->setStyleSheet(
                QString("QPushButton{ border-image:url(%1); }"
                        "QPushButton:hover{ border-image:url(%2); }")
                        .arg(renewResponseImagesPath, renewResponseHoverImagesPath));
        connect(renewResponseButton, &QPushButton::clicked, this->renewResponseFun);
        funHLayout->addWidget(renewResponseButton);
        renewResponseButton->hide();
        renewResponseButtonIsRemove = false;
    }
    funHLayout->setSpacing(DpiUtil::scalePx(baseFunHLayoutSpacing, layoutDpi, 0));
    funWidget->setFixedSize(DpiUtil::scaleSize(baseFunWidgetSize, layoutDpi));
    funSizeDpi = layoutDpi;

    checkTimer.setInterval(2);

    // 构造渲染期间置流式状态，使嵌套事件循环内的窗口重建请求延迟执行，防止控件重复创建与悬空访问
    emit setTexting(true);
    if (isUser)
        buildUserUi();
    else
        buildAiUi();

    subVLayout1 = new QVBoxLayout();
    subVLayout1->setAlignment(Qt::AlignTop);
    subVLayout1->setContentsMargins(0, 0, 0, 0);
    subVLayout2 = new QVBoxLayout();
    subVLayout2->setAlignment(Qt::AlignTop);
    subVLayout2->setContentsMargins(0, 0, 0, 0);
    mainHLayout = new QHBoxLayout(this);
    mainHLayout->setContentsMargins(0, 0, 0, 0);
    mainHLayout->setSpacing(px(5));
    if (isUser) {
        // mainHLayout->addWidget(textBoxWidget);
        // mainHLayout->addWidget(imageLabel);
        subVLayout1->addWidget(textBoxWidget);
        subVLayout2->addWidget(imageLabel);
    } else {
        // mainHLayout->addWidget(imageLabel);
        // mainHLayout->addWidget(textBoxWidget);
        subVLayout1->addWidget(imageLabel);
        subVLayout2->addWidget(textBoxWidget);
    }
    mainHLayout->addLayout(subVLayout1);
    mainHLayout->addLayout(subVLayout2);
    setFixedSize(qMin(imageLabel->width() + textBoxWidget->width() + px(5), this->maxWidth),
                 qMax(imageLabel->height(), textBoxWidget->height()));
    // emit resizeFinished(this);
    // 构造渲染完成，若有待执行的重建，将在事件循环空闲时执行
    emit setTexting(false);
}

MessageWidget::~MessageWidget() { }

void MessageWidget::buildUserUi()
{
    // sizeFinishFun 捕获裸 this：控件销毁链（如 chatShow->clear()）中子控件析构可能
    // 触发信号回调到这里，用 QPointer 保护，对象已销毁时安全跳过
    QPointer<MessageWidget> self(this);
    textShow = new TextShow(
            appContext, text,
            [self]() {
                if (self)
                    self->onSizeFinished();
            },
            executeNextFun, maxWidth - imageLabel->width() - px(15));
    // connect(textShow, &TextShow::executeNext, this->executeNextFun);
    // connect(textShow, &ThinkWidget::setSizeFinished, this, &MessageWidget::onSizeFinished);
    // if (textShow->getIsEmitSizeFinish()) {
    //     textShow->setIsEmitSizeFinish(false);
    //     emit textShow->setSizeFinished();
    // }
    textLayout->addWidget(textShow);
    textWidget->setFixedSize(textShow->width() + px(10), textShow->height());
    textBoxLayout->addWidget(textWidget);
    textBoxLayout->addWidget(funWidget);
    textBoxWidget->setFixedSize(qMax(textWidget->width(), funWidget->width()),
                                textWidget->height() + funWidget->height());
}

// buildAiUi/setText 的渲染栈包装：abortRendering 中止（新建聊天/切换记录/窗口重建）
// 只标记不销毁，待渲染栈完全退出后才 deleteLater —— 嵌套事件循环（loop.exec）及
// 其后续代码执行期间保证本控件存活（外部/父级销毁已由 abortRendering 摘除父级阻断）
void MessageWidget::buildAiUi()
{
    ++renderDepth;
    if (appContext)
        appContext->pushRenderWait();
    buildAiUiImpl();
    if (appContext)
        appContext->popRenderWait();
    if (--renderDepth == 0 && destroyPending)
        deleteLater();
}

void MessageWidget::buildAiUiImpl()
{
    // 控件已被外部中止渲染（会话已清空/即将销毁）：跳过构建，避免在其上继续创建子控件
    if (renderingAborted)
        return;
    parseThinkAndResult(text, thinkText, resultText, thinkTextIsRecvEnd);
    qDebug() << "parseThinkAndResult:" << thinkText << "and" << resultText << this;
    thinkBackWidget = new ThinkBackWidget(layoutDpi, this);
    thinkBackVLayout = new QVBoxLayout(thinkBackWidget);
    thinkBackVLayout->setContentsMargins(
            DpiUtil::scaleMargins(QMargins(30, 0, 15, 0), layoutDpi));
    thinkBackVLayout->setSpacing(0);

    if (!thinkText.isEmpty() && !QString("</think>").contains(thinkText)) {
        qDebug() << "new ThinkingButton()";
        thinkButton = new ThinkingButton(appContext);
        thinkButton->setIsShowThinkContent(thinkIsExpand);
        thinkButton->connectButtonClick(this, &MessageWidget::thinkButtonClicked);
        thinkButtonHaveCreated = true;
        textLayout->addWidget(thinkButton);

        auto thinkCodeBlocks = extractCodeBlocks(thinkText);
        QStringList thinkSplitTextList;
        // 按代码块在原文中的偏移切分：普通文本段（language 为空）无法用 "```\n" 反查围栏
        int thinkTextPos = 0;
        qDebug() << "thinkText:" << thinkText << this;
        for (const auto &codeBlock : thinkCodeBlocks) {
            thinkSplitTextList.append(thinkText.mid(thinkTextPos, codeBlock.start - thinkTextPos));
            thinkTextPos = codeBlock.end;
            qDebug() << "codeBlock:" << codeBlock.language << codeBlock.code << codeBlock.endMarker;
            QPointer<MessageWidget> thinkCodeSelf(this);
            auto *codeShow = new CodeShow(
                    appContext, codeBlock.code, codeBlock.language,
                    [thinkCodeSelf]() {
                        if (thinkCodeSelf)
                            thinkCodeSelf->onSizeFinished();
                    },
                    // 缩进围栏代码块：CodeShow 宽度缩窄 indent*8，加缩进容器后
                    // 总宽与顶格代码块一致（CodeShow 宽 = 容器宽 - 缩进宽）
                    maxWidth - imageLabel->width() - px(80) - px(codeBlock.indent * 8), this);
            qDebug() << "new CodeShow";
            codeShow->hide();
            qDebug() << "hide CodeShow";
            codeShow->connectCodeCopyButtonClick(copyFun);
            qDebug() << "connect CodeShow";
            thinkCodeShowList.append(codeShow);
            thinkCodeShowHostList.append(createCodeShowHost(codeShow, codeBlock.indent));
            qDebug() << "append CodeShow";
        }
        thinkSplitTextList.append(thinkText.mid(thinkTextPos));
        qDebug() << "thinkSplitTextList:" << thinkSplitTextList;
        for (const auto &splitText : thinkSplitTextList) {
            if (!splitText.trimmed().isEmpty()) {
                QPointer<MessageWidget> thinkTextSelf(this);
                thinkTextShowList.append(new ThinkWidget(
                        appContext, splitText,
                        [thinkTextSelf]() {
                            if (thinkTextSelf)
                                thinkTextSelf->onSizeFinished();
                        },
                        maxWidth - imageLabel->width() - px(80), this));
                // connect(thinkTextShowList.last(), &ThinkWidget::setSizeFinished, this,
                //         &MessageWidget::onSizeFinished);
                // if (thinkTextShowList.last()->getIsEmitSizeFinish()) {
                //     thinkTextShowList.last()->setIsEmitSizeFinish(false);
                //     emit thinkTextShowList.last()->setSizeFinished();
                // }
            }
        }
        int j = 0;
        for (int i = 0; i < thinkCodeShowList.size(); ++i) {
            if (!thinkSplitTextList[i].trimmed().isEmpty()) {
                thinkBackVLayout->addWidget(thinkTextShowList[i - j]);
                // 防重入：流式追加期间（重建后的全量刷新等）嵌套事件循环会递归进入本等待块，
                // 同一 QEventLoop 实例重复 exec() 打印警告并立即返回 -1，且 [&] 捕获的
                // eventLoopQuitConnect 悬空导致崩溃；重入时跳过等待，渲染完成由
                // sizeFinishFun -> onSizeFinished 兜底触发布局更新
                if (!loop.isRunning()) {
                    QMetaObject::Connection eventLoopQuitConnect =
                            QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                                if (thinkTextShowList[i - j]->getIsSizeFinish()) {
                                    thinkTextShowList[i - j]->setIsSizeFinish(false);
                                    bool ok = QObject::disconnect(eventLoopQuitConnect);
                                    qDebug() << "connect-1" << ok;
                                    checkTimer.stop();
                                    loop.quit();
                                    qDebug() << "loop quit-1";
                                }
                            });
                    checkTimer.start();
                    qDebug() << "checkTimer start-1";
                    loop.exec();
                    qDebug() << "loop exec-1";
                    // 外部已清空会话并中止渲染（重建完成前用户点击新建聊天/切换会话）：
                    // 立即退出，不再访问随后会被销毁的成员控件
                    if (renderingAborted)
                        return;
                }
            } else
                j += 1;
            // 嵌套代码块带缩进容器：容器代替 CodeShow 加入布局，左侧留出缩进空白
            QWidget *codeShowHost = thinkCodeShowHostList[i];
            if (codeShowHost) {
                thinkBackVLayout->addWidget(codeShowHost);
                codeShowHost->show();
            } else {
                thinkBackVLayout->addWidget(thinkCodeShowList[i]);
            }
            thinkCodeShowList[i]->show();
            onSizeFinished();
        }
        // 尾段判断须与上方 ThinkWidget 创建过滤条件（trimmed 非空）一致：尾段为纯空白
        // （如代码块后跟换行）时没有对应控件，继续添加会重复添加上一段控件（布局错乱）
        // 或访问空列表崩溃（think 以代码块开头时 thinkTextShowList 为空）
        if (!thinkSplitTextList.last().trimmed().isEmpty()) {
            thinkBackVLayout->addWidget(thinkTextShowList.last());
            // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
            if (!loop.isRunning()) {
                QMetaObject::Connection eventLoopQuitConnect =
                        QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                            if (thinkTextShowList.last()->getIsSizeFinish()) {
                                thinkTextShowList.last()->setIsSizeFinish(false);
                                bool ok = QObject::disconnect(eventLoopQuitConnect);
                                qDebug() << "disconnect0" << ok;
                                checkTimer.stop();
                                loop.quit();
                                qDebug() << "loop quit0";
                            }
                        });
                checkTimer.start();
                qDebug() << "checkTimer start0";
                loop.exec();
                qDebug() << "loop exec0";
                // 外部已清空会话并中止渲染（重建完成前用户点击新建聊天/切换会话）：
                // 立即退出，不再访问随后会被销毁的成员控件
                if (renderingAborted)
                    return;
            }
        }
        textLayout->addWidget(thinkBackWidget);
        thinkBackWidget->setVisible(thinkIsExpand);
        if (thinkTextIsRecvEnd && isRecvFirst) {
            thinkButton->setThinkEnd();
            isRecvFirst = false;
        }
    }

    if (!resultText.isEmpty()) {
        auto resultCodeBlocks = extractCodeBlocks(resultText);
        QStringList resultSplitTextList;
        // 按代码块在原文中的偏移切分：普通文本段（language 为空）无法用 "```\n" 反查围栏
        int resultTextPos = 0;
        qDebug() << "resultText:" << resultText << this;
        for (const auto &codeBlock : resultCodeBlocks) {
            resultSplitTextList.append(
                    resultText.mid(resultTextPos, codeBlock.start - resultTextPos));
            resultTextPos = codeBlock.end;
            QPointer<MessageWidget> resultCodeSelf(this);
            auto *codeShow = new CodeShow(
                    appContext, codeBlock.code, codeBlock.language,
                    [resultCodeSelf]() {
                        if (resultCodeSelf)
                            resultCodeSelf->onSizeFinished();
                    },
                    // 缩进围栏代码块：CodeShow 宽度缩窄 indent*8（宽 = 容器宽 - 缩进宽）
                    maxWidth - imageLabel->width() - px(35) - px(codeBlock.indent * 8), this);
            codeShow->hide();
            codeShow->connectCodeCopyButtonClick(copyFun);
            resultCodeShowList.append(codeShow);
            resultCodeShowHostList.append(createCodeShowHost(codeShow, codeBlock.indent));
        }
        resultSplitTextList.append(resultText.mid(resultTextPos));
        for (const auto &splitText : resultSplitTextList) {
            if (!splitText.trimmed().isEmpty()) {
                QPointer<MessageWidget> resultTextSelf(this);
                resultTextShowList.append(new TextShow(
                        appContext, splitText,
                        [resultTextSelf]() {
                            if (resultTextSelf)
                                resultTextSelf->onSizeFinished();
                        },
                        nullptr, maxWidth - imageLabel->width() - px(35), this));
                // connect(resultTextShowList.last(), &ThinkWidget::setSizeFinished, this,
                //         &MessageWidget::onSizeFinished);
                // if (resultTextShowList.last()->getIsEmitSizeFinish()) {
                //     resultTextShowList.last()->setIsEmitSizeFinish(false);
                //     emit resultTextShowList.last()->setSizeFinished();
                // }
            }
        }
        int j = 0;
        for (int i = 0; i < resultCodeShowList.size(); ++i) {
            if (!resultSplitTextList[i].trimmed().isEmpty()) {
                textLayout->addWidget(resultTextShowList[i - j]);
                // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
                if (!loop.isRunning()) {
                    QMetaObject::Connection eventLoopQuitConnect =
                            QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                                if (resultTextShowList[i - j]->getIsSizeFinish()) {
                                    resultTextShowList[i - j]->setIsSizeFinish(false);
                                    bool ok = QObject::disconnect(eventLoopQuitConnect);
                                    qDebug() << "disconnect-1" << ok;
                                    checkTimer.stop();
                                    loop.quit();
                                    qDebug() << "loop quit-1";
                                }
                            });
                    checkTimer.start();
                    qDebug() << "checkTimer start-1";
                    loop.exec();
                    qDebug() << "loop exec-1";
                    // 外部已清空会话并中止渲染（重建完成前用户点击新建聊天/切换会话）：
                    // 立即退出，不再访问随后会被销毁的成员控件
                    if (renderingAborted)
                        return;
                }
            } else
                j += 1;
            // 嵌套代码块带缩进容器：容器代替 CodeShow 加入布局，左侧留出缩进空白
            QWidget *codeShowHost = resultCodeShowHostList[i];
            if (codeShowHost) {
                textLayout->addWidget(codeShowHost);
                codeShowHost->show();
            } else {
                textLayout->addWidget(resultCodeShowList[i]);
            }
            resultCodeShowList[i]->show();
            onSizeFinished();
        }
        // 尾段判断须与上方 TextShow 创建过滤条件（trimmed 非空）一致，避免纯空白尾段
        // 重复添加上一段控件（布局错乱）或访问空列表崩溃（正文以代码块开头时）
        if (!resultSplitTextList.last().trimmed().isEmpty()) {
            textLayout->addWidget(resultTextShowList.last());
            // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
            if (!loop.isRunning()) {
                QMetaObject::Connection eventLoopQuitConnect =
                        QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                            if (resultTextShowList.last()->getIsSizeFinish()) {
                                resultTextShowList.last()->setIsSizeFinish(false);
                                bool ok = QObject::disconnect(eventLoopQuitConnect);
                                qDebug() << "disconnect0" << ok;
                                checkTimer.stop();
                                loop.quit();
                                qDebug() << "loop quit0";
                            }
                        });
                checkTimer.start();
                qDebug() << "checkTimer start0";
                loop.exec();
                qDebug() << "loop exec0";
                // 外部已清空会话并中止渲染（重建完成前用户点击新建聊天/切换会话）：
                // 立即退出，不再访问随后会被销毁的成员控件
                if (renderingAborted)
                    return;
            }
        }
    }

    adjustAiTextWidgetSize();
    loadingWidget = new LoadingWidget(appContext);
    textBoxLayout->addWidget(textWidget);
    textBoxLayout->addWidget(loadingWidget);
    textBoxWidget->setFixedSize(qMax(textWidget->width(), loadingWidget->width()),
                                textWidget->height() + loadingWidget->height());
    loadingWidgetIsRemove = false;
    qDebug() << "buildAiUi" << thinkText << resultText;
}

QList<MessageWidget::CodeBlock> MessageWidget::extractCodeBlocks(const QString &text)
{
    QList<CodeBlock> list;
    // 语言标识允许为空："```\n...```" 视为普通文本段（language 为空串，渲染时不做语法高亮）。
    // 起始围栏允许前导空格（列表项内嵌套代码块，如 "   ```python"），结尾围栏同样允许
    // 前导空格；前导空格数计入 indent，渲染时 CodeShow 左侧留出等宽空白实现缩进显示
    QRegularExpression re("(?:^|\\n)([ ]*)```(\\w*)\\n(.*?)(?:\\n?[ ]*```|$)",
                          QRegularExpression::DotMatchesEverythingOption);
    auto matchIterator = re.globalMatch(text);
    while (matchIterator.hasNext()) {
        auto match = matchIterator.next();
        QString lang = match.captured(2);
        if (!lang.isEmpty() && lang != "cpp" && lang != "python" && lang != "glsl"
            && lang != "lua")
            continue;
        QString code = match.captured(3);
        const int indent = match.captured(1).size();
        // 剥去代码内容行前与围栏一致的前导缩进（列表项缩进），保留代码自身相对缩进
        if (indent > 0) {
            const QStringList lines = code.split('\n');
            QStringList stripped;
            for (const QString &line : lines) {
                int lead = 0;
                while (lead < line.size() && lead < indent && line[lead] == ' ')
                    ++lead;
                stripped.append(line.mid(lead));
            }
            code = stripped.join('\n');
        }
        bool hasEndFence = match.capturedEnd(3) < text.size();
        QString endMarker = hasEndFence ? QString("```") : QString();
        // capturedStart(1) 指向围栏（或围栏前缩进）开头，作为切分起点；
        // end 取完整匹配结束位置：结尾围栏允许带前导空格，不能按 "```" 长度 +3 计算
        int start = static_cast<int>(match.capturedStart(1));
        list.append({ lang, code, endMarker, start, static_cast<int>(match.capturedEnd(0)),
                      indent });
    }
    return list;
}

QWidget *MessageWidget::createCodeShowHost(CodeShow *codeShow, int indent)
{
    if (indent <= 0)
        return nullptr;
    // 每空格 8px 缩进空白；CodeShow 创建时已按 indent 缩窄（宽 = 容器宽 - 缩进宽），
    // 容器总宽与顶格代码块一致；Fixed 水平策略防止 QVBoxLayout 将容器拉伸到布局宽
    //（拉伸会使 adjustAiTextWidgetSize 取到的容器宽度逐次膨胀）
    QWidget *host = new QWidget(this);
    host->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    QHBoxLayout *hostLayout = new QHBoxLayout(host);
    hostLayout->setContentsMargins(px(indent * 8), 0, 0, 0);
    hostLayout->setSpacing(0);
    hostLayout->addWidget(codeShow);
    return host;
}

void MessageWidget::parseThinkAndResult(const QString &txt, QString &think, QString &result,
                                        bool &thinkEnd)
{
    thinkEnd = false;
    if (txt.contains("<think>")) {
        int p1 = txt.indexOf("<think>") + 7;
        int p2 = txt.indexOf("</think>", p1);
        if (p2 > 0) {
            think = txt.mid(p1, p2 - p1);
            result = txt.mid(p2 + 8);
            thinkEnd = true;
        } else {
            think = txt.mid(p1);
        }
    } else if (!QString("<think>").contains(txt) && !txt.isEmpty()) {
        result = txt;
        thinkEnd = true;
    }
}

void MessageWidget::setSize()
{
    // 外部已中止渲染（会话已清空/控件即将销毁）：跳过布局更新，避免访问已废弃成员
    if (renderingAborted)
        return;
    qDebug() << "MessageWidget setSize start" << this;
    if (isUser) {
        qDebug() << "MessageWidget setSize ing0" << this;
        if (!textShow)
            return;
        textWidget->setFixedSize(textShow->width() + px(10), textShow->height());
        textBoxWidget->setFixedSize(qMax(textWidget->width(), funWidget->width()),
                                    textWidget->height() + funWidget->height());
    } else {
        qDebug() << "MessageWidget setSize ing1" << this;
        adjustAiTextWidgetSize();
        if (loadingWidgetIsRemove)
            textBoxWidget->setFixedSize(qMax(textWidget->width(), funWidget->width()),
                                        textWidget->height() + funWidget->height());
        else
            textBoxWidget->setFixedSize(qMax(textWidget->width(), loadingWidget->width()),
                                        textWidget->height() + loadingWidget->height());
        qDebug() << "textBoxWidget:" << textBoxWidget->width() << textBoxWidget->height();
    }
    qDebug() << "MessageWidget setSize ing2" << this;
    setFixedSize(qMin(imageLabel->width() + textBoxWidget->width() + px(5), maxWidth),
                 qMax(imageLabel->height(), textBoxWidget->height()));
    qDebug() << "MessageWidget size:" << this->width() << this->height();
    qDebug() << "MessageWidget setSize end" << this;
}

void MessageWidget::adjustAiTextWidgetSize()
{
    int thinkBackWidth = 0, thinkBackHeight = 0;
    for (auto *thinkWidget : thinkTextShowList) {
        // for (auto *thinkWidget :
        //      thinkBackWidget->findChildren<ThinkWidget *>(Qt::FindDirectChildrenOnly)) {
        thinkBackWidth = qMax(thinkBackWidth, thinkWidget->width());
        thinkBackHeight += thinkWidget->height();
        qDebug() << "thinkTextShowList:" << thinkBackWidth << thinkBackHeight;
    }
    for (int i = 0; i < thinkCodeShowList.size(); ++i) {
        // 嵌套代码块带缩进容器：容器宽度（含左侧缩进空白）计入 think 区域宽
        CodeShow *codeShow = thinkCodeShowList[i];
        QWidget *host = thinkCodeShowHostList[i];
        thinkBackWidth = qMax(thinkBackWidth, host ? host->width() : codeShow->width());
        thinkBackHeight += codeShow->height();
        qDebug() << "thinkCodeShowList:" << thinkBackWidth << thinkBackHeight;
    }
    if (!thinkTextShowList.isEmpty() || !thinkCodeShowList.isEmpty()) {
        thinkBackWidth += px(45);
        thinkBackWidget->setFixedSize(thinkBackWidth, thinkBackHeight);
        qDebug() << "!List.isEmpty:" << thinkBackWidth << thinkBackHeight;
    }

    int thinkWidth = 0, thinkHeight = 0;
    int resultWidth = 0, resultHeight = 0;
    bool hasThink = !thinkText.isEmpty() && !QString("</think>").contains(thinkText);
    if (hasThink) {
        if (thinkIsExpand) {
            thinkWidth = qMax(thinkButton->width(), thinkBackWidget->width());
            thinkHeight = thinkButton->height() + thinkBackWidget->height();
        } else {
            thinkWidth = thinkButton->width();
            thinkHeight = thinkButton->height();
        }
        qDebug() << "hasThink:" << thinkWidth << thinkHeight;
    }
    if (!resultText.isEmpty()) {
        for (auto *textShow : resultTextShowList) {
            // for (auto *textShow : textWidget->findChildren<TextShow *>(Qt::FindDirectChildrenOnly)) {
            resultWidth = qMax(resultWidth, textShow->width());
            resultHeight += textShow->height();
            qDebug() << "resultTextShowList:" << resultWidth << resultHeight;
        }
        for (int i = 0; i < resultCodeShowList.size(); ++i) {
            // 嵌套代码块带缩进容器：容器宽度（含左侧缩进空白）计入正文区域宽
            CodeShow *codeShow = resultCodeShowList[i];
            QWidget *host = resultCodeShowHostList[i];
            resultWidth = qMax(resultWidth, host ? host->width() : codeShow->width());
            resultHeight += codeShow->height();
            qDebug() << "resultCodeShowList:" << resultWidth << resultHeight;
        }
    }

    textWidget->setFixedSize(qMax(thinkWidth, resultWidth) + px(30),
                             thinkHeight + resultHeight + px(10));
    qDebug() << "textWidget:" << textWidget->width() << textWidget->height();
}

bool MessageWidget::getThinkIsExpanded()
{
    if (!isUser)
        return thinkIsExpand;
    else
        return false;
}

void MessageWidget::thinkButtonClicked()
{
    thinkIsExpand = !thinkIsExpand;
    thinkBackWidget->setVisible(thinkIsExpand);
    setSize();
    emit resizeFinished(this);
}

void MessageWidget::syncThinkTimeLength()
{
    qDebug() << "syncThinkTimeLength before";
    if (!thinkText.isEmpty() && !QString("</think>").contains(thinkText)) {
        qDebug() << "syncThinkTimeLength before1";
        // thinkButton 在首次解析出 thinkText 时才创建：构建早期（空文本/中止渲染）
        // 被调用时跳过，避免访问未创建的成员
        if (!thinkButtonHaveCreated || !thinkButton)
            return;
        // 窗口重建后本控件可能持有过期的 thinkTimeIndex，列表越界时忽略同步
        if (thinkTimeIndex < 0 || thinkTimeIndex >= thinkTimeLengthList.size()) {
            qDebug() << "syncThinkTimeLength index out of range" << thinkTimeIndex
                     << thinkTimeLengthList.size();
            return;
        }
        if (thinkButton->getThinkTimeLength() == 0)
            thinkButton->setThinkTimeLength(thinkTimeLengthList[thinkTimeIndex]);
        else
            thinkTimeLengthList[thinkTimeIndex] = thinkButton->getThinkTimeLength();
        qDebug() << "syncThinkTimeLength after1";
    }
    qDebug() << "syncThinkTimeLength after";
}

void MessageWidget::showFunWidget()
{
    if (funWidgetIsShow)
        return;
    if (!loadingWidgetIsRemove)
        return;
    // qDebug() << "showFunWidget copyButton before:" << funHLayout->indexOf(copyButton);
    // if (-1 == funHLayout->indexOf(copyButton))
    //     funHLayout->insertWidget(0, copyButton);
    copyButton->show();
    // qDebug() << "showFunWidget copyButton after:" << funHLayout->indexOf(copyButton);
    if (!renewResponseButtonIsRemove) {
        // qDebug() << "showFunWidget renewResponseButton before:" << funHLayout->indexOf(renewResponseButton);
        // if (-1 == funHLayout->indexOf(renewResponseButton))
        //     funHLayout->addWidget(renewResponseButton);
        renewResponseButton->show();
        // qDebug() << "showFunWidget renewResponseButton after:" << funHLayout->indexOf(renewResponseButton);
    }
    funWidgetIsShow = true;
    // qDebug() << "showFunWidget funWidget:" << textBoxLayout->indexOf(funWidget);
}

void MessageWidget::hideFunWidget()
{
    if (!funWidgetIsShow)
        return;
    copyButton->hide();
    if (!renewResponseButtonIsRemove)
        renewResponseButton->hide();
    funWidgetIsShow = false;
}

bool MessageWidget::getIsUser()
{
    return isUser;
}

QString MessageWidget::getText()
{
    return text;
}

TextWidget *MessageWidget::getTextWidget()
{
    return textWidget;
}

TextBoxWidget *MessageWidget::getTextBoxWidget()
{
    return textBoxWidget;
}

bool MessageWidget::getIsRemoveloadingWidget()
{
    return loadingWidgetIsRemove;
}

int MessageWidget::px(int base) const
{
    return DpiUtil::scalePx(base, layoutDpi);
}

void MessageWidget::updateSize(qreal curDpi, qreal lastDpi, int newMaxWidth)
{
    // 跨 DPI 屏拖动尚未释放鼠标时：完整重建被推迟到释放后（重建耗时，会阻塞
    // 拖拽模态循环），这里只做轻量刷新，使字体与各部件尺寸立即符合新屏比例
    if (renderingAborted || lastDpi <= 0 || curDpi <= 0 || newMaxWidth <= 0)
        return;
    const int oldMaxWidth = maxWidth;
    // 子控件尺寸当前所处的 DPI。不能用调用方传入的 lastDpi 反推：一次跨屏
    // 过渡中本方法会被重复调用（拖拽拦截路径直接刷新一次，0ms 合并刷新再
    // 执行一次），第二次时子控件已按新 DPI 换算过；若仍按 lastDpi 折算，
    // 反推出的偏移量会再次乘比例，ThinkBack/代码块等宽度逐次缩小，消息
    // 右边缘随之左移（144 DPI 实测 ThinkBackWidget 与消息右边缘间隙由
    // 51px 增至 75px、AI 消息宽度由 745px 降至 710px，与用户消息右边缘错位）
    const qreal childrenDpi = layoutDpi > 0 ? layoutDpi : lastDpi;
    maxWidth = newMaxWidth;
    // 布局常量（头像、边距、间距、内衬）同步换到新 DPI：跨屏释放不重建控件，
    // 只走本轻量刷新路径，必须在这里一并更新
    layoutDpi = curDpi;
    imageLabel->updateDpi(curDpi);
    if (!isUser && loadingWidget && !loadingWidgetIsRemove)
        loadingWidget->updateDpi(curDpi);
    textWidget->setDpi(curDpi);
    if (thinkBackWidget) {
        thinkBackWidget->setDpi(curDpi);
        thinkBackVLayout->setContentsMargins(
                DpiUtil::scaleMargins(QMargins(30, 0, 15, 0), layoutDpi));
    }
    if (isUser)
        textLayout->setContentsMargins(DpiUtil::scaleMargins(QMargins(5, 0, 5, 0), layoutDpi));
    else
        textLayout->setContentsMargins(DpiUtil::scaleMargins(QMargins(15, 5, 15, 5), layoutDpi));
    mainHLayout->setSpacing(px(5));
    // 子控件创建时的宽度 = 当时的 maxWidth - 偏移量（头像宽 + 固定间隙 + 代码
    // 缩进等）；偏移量由“旧 maxWidth - 子控件自身当前最大宽度”反推，刷新后
    // 的宽度与重建结果一致，不必在各处重复维护宽度常量
    // ThinkWidget 内部会再减去左右边距（10，按其当前所处 DPI 换算），
    // 反推时用 childrenDpi 还原该值；偏移量本身是 childrenDpi 下的物理像素，
    // 按 childrenDpi → curDpi 归一后再换算，避免轻量刷新后的可用宽度与重建结果
    // 不一致，也避免同一过渡中重复调用时偏移量被反复放大
    auto textBlockMaxWidth = [&](ThinkWidget *w) {
        const int offset = oldMaxWidth - (w->getMaxWidth() + DpiUtil::scalePx(10, childrenDpi));
        return qMax(newMaxWidth - DpiUtil::rescalePx(offset, childrenDpi, curDpi, 0), 1);
    };
    auto codeBlockMaxWidth = [&](CodeShow *w) {
        const int offset = oldMaxWidth - w->getMaxWidth();
        return qMax(newMaxWidth - DpiUtil::rescalePx(offset, childrenDpi, curDpi, 0), 1);
    };
    if (isUser) {
        if (textShow)
            textShow->updateSize(curDpi, childrenDpi, textBlockMaxWidth(textShow));
    } else {
        for (auto *thinkWidget : thinkTextShowList)
            thinkWidget->updateSize(curDpi, childrenDpi, textBlockMaxWidth(thinkWidget));
        for (auto *textShow : resultTextShowList)
            textShow->updateSize(curDpi, childrenDpi, textBlockMaxWidth(textShow));
        for (auto *codeShow : thinkCodeShowList)
            codeShow->updateSize(curDpi, childrenDpi, codeBlockMaxWidth(codeShow));
        for (auto *codeShow : resultCodeShowList)
            codeShow->updateSize(curDpi, childrenDpi, codeBlockMaxWidth(codeShow));
        // 嵌套代码块的缩进容器：缩进空白按比例缩放，容器宽度随代码块同步
        auto updateCodeHosts = [&](const QList<CodeShow *> &codeShows,
                                   const QList<QWidget *> &hosts) {
            const int count = qMin(codeShows.size(), hosts.size());
            for (int i = 0; i < count; ++i) {
                QWidget *host = hosts.at(i);
                if (!host)
                    continue;
                QHBoxLayout *hostLayout = qobject_cast<QHBoxLayout *>(host->layout());
                const int indent = hostLayout ? hostLayout->contentsMargins().left() : 0;
                // 缩进值从子控件实际所处的 DPI（childrenDpi）换算到新 DPI：
                // 同一过渡中重复调用时不会就已被换算过的值再乘一次比例
                const int newIndent = DpiUtil::rescalePx(indent, childrenDpi, curDpi, 0);
                if (hostLayout)
                    hostLayout->setContentsMargins(newIndent, 0, 0, 0);
                host->setFixedWidth(codeShows.at(i)->width() + newIndent);
            }
        };
        updateCodeHosts(thinkCodeShowList, thinkCodeShowHostList);
        updateCodeHosts(resultCodeShowList, resultCodeShowHostList);
        if (thinkButtonHaveCreated && thinkButton)
            thinkButton->updateDpiSize();
    }
    // 复制/重新生成按钮与边距按新 DPI 缩放，并同步重算本控件尺寸
    updateFunWidgetSize(curDpi, lastDpi);
    setSize();
    qDebug() << "MessageWidget updateSize" << curDpi << lastDpi << "maxWidth" << maxWidth << this;
}

void MessageWidget::updateFunWidgetSize(qreal curDpi, qreal initDpi)
{
    // 基准尺寸均以 144 DPI 给出：按目标 DPI 绝对换算（不再就当前像素乘比例，
    // 避免跨屏来回后按钮/边距逐次被取整放大或缩小）
    Q_UNUSED(initDpi);
    if (curDpi <= 0)
        curDpi = DpiUtil::kBaseDpi;

    const QSize copySize = DpiUtil::scaleSize(baseCopyButtonSize, curDpi);
    copyButton->setFixedSize(copySize);
    funHLayout->setContentsMargins(DpiUtil::scaleMargins(baseFunHLayoutMargins, curDpi));
    const QSize funWidgetSize = DpiUtil::scaleSize(baseFunWidgetSize, curDpi);
    funHLayout->setSpacing(DpiUtil::scalePx(baseFunHLayoutSpacing, curDpi, 0));
    if (isUser) {
        funWidget->setFixedSize(funWidgetSize);
        textBoxWidget->setFixedSize(qMax(textWidget->width(), funWidget->width()),
                                    textWidget->height() + funWidget->height());
    } else {
        if (!renewResponseButtonIsRemove) {
            renewResponseButton->setFixedSize(
                    DpiUtil::scaleSize(baseRenewResponseButtonSize, curDpi));
        }
        funWidget->setFixedSize(funWidgetSize);
        if (!loadingWidgetIsRemove)
            return;
        textBoxWidget->setFixedSize(qMax(textWidget->width(), funWidget->width()),
                                    textWidget->height() + funWidget->height());
    }
    setFixedSize(qMin(imageLabel->width() + textBoxWidget->width() + px(5), maxWidth),
                 qMax(imageLabel->height(), textBoxWidget->height()));
    funSizeDpi = curDpi;
}

// void MessageWidget::toggleWidget()
// {
//     if (isUser) {
//         if (textShow) {
//             connect(textShow, &TextShow::setSizeFinished, this, &MessageWidget::onSizeFinished);
//             textShow->toggleWidget();
//         }
//     } else {
//         for (auto *thinkWidget : thinkTextShowList) {
//             connect(thinkWidget, &ThinkWidget::setSizeFinished, this,
//                     &MessageWidget::onSizeFinished);
//             thinkWidget->toggleWidget();
//         }
//         for (auto *textShow : resultTextShowList) {
//             connect(textShow, &ThinkWidget::setSizeFinished, this, &MessageWidget::onSizeFinished);
//             textShow->toggleWidget();
//         }
//     }
// }

void MessageWidget::breakHandle()
{
    if (!thinkTextIsRecvEnd) {
        // thinkButton 尚未创建（AI 回复为空/尚未开始流式时停止发送或切换会话）：跳过
        if (thinkButtonHaveCreated && thinkButton) {
            thinkButton->setThinkEnd();
            // 窗口重建后本控件可能持有过期的 thinkTimeIndex，列表越界时忽略同步
            if (thinkTimeIndex >= 0 && thinkTimeIndex < thinkTimeLengthList.size())
                thinkTimeLengthList[thinkTimeIndex] = thinkButton->getThinkTimeLength();
        }
    }
}

// 外部清空会话/销毁控件前调用（新建聊天、切换聊天记录、窗口重建）：
// 追加文本时 setText/buildAiUi 正在嵌套事件循环（loop.exec）中同步等待子控件渲染，
// 点击这类按钮的事件会在该嵌套循环内被处理：旧控件随 chatShow->clear() 被 deleteLater 后，
// 等待条件（子控件 getIsSizeFinish）永远无法满足，等待循环若继续运行、或在控件销毁后
// 返回渲染栈继续访问 thinkButton/thinkTextShowList 等成员，将导致悬空访问崩溃。
// 这里置位中止标志并唤醒等待循环，使渲染栈在控件销毁前从等待点安全退出
void MessageWidget::abortRendering()
{
    if (renderingAborted)
        return;
    renderingAborted = true;
    // 断开旧等待 lambda：其按引用捕获局部连接变量，渲染栈退出后该变量已失效
    checkTimer.stop();
    checkTimer.disconnect();
    if (loop.isRunning())
        loop.quit();
    // 中止所有子渲染控件的 WebEngine 异步活动（尺寸定时器/页面加载/page 信号）：
    // 它们随本控件延迟销毁，销毁前窗口期内的异步回调若进入后续事件循环
    // （如新会话渲染的嵌套等待）会在旧控件上触发渲染完成链，与新控件活动叠加
    for (auto *thinkWidget : thinkTextShowList)
        if (thinkWidget)
            thinkWidget->stopPendingWork();
    for (auto *textShow : resultTextShowList)
        if (textShow)
            textShow->stopPendingWork();
    if (textShow)
        textShow->stopPendingWork();
    // 渲染栈被中止后不会执行到 setText 末尾的 setTexting(false)，此处补发复位
    // MainWindow 的渲染中标志，避免其重建流程被永久挂起
    emit setTexting(false);
    // 从父链摘除：外部清空（chatShow 的 item widget 被 releaseEditor->deleteLater）
    // 会在事件队列中被处理且其组合层级可能比当前事件处理更深，若无此摘除，
    // 本控件会作为子控件随父级同步销毁 —— 而此刻渲染栈（loop.exec）可能尚未退出。
    // 摘除后本控件的销毁完全由渲染栈退出时接管（destroyPending），
    // 保证 exec 与后续渲染代码执行期间成员始终有效
    if (parentWidget()) {
        hide();
        setParent(nullptr);
    }
    destroyPending = true;
    if (renderDepth == 0)
        deleteLater();
}

void MessageWidget::removeRenewResponseButton()
{
    if (isUser || renewResponseButtonIsRemove)
        return;
    funHLayout->removeWidget(renewResponseButton);
    renewResponseButton->deleteLater();
    renewResponseButtonIsRemove = true;
    int w = copyButton->width() + funHLayout->contentsMargins().left()
            + funHLayout->contentsMargins().right();
    int h = copyButton->height() + funHLayout->contentsMargins().top()
            + funHLayout->contentsMargins().bottom();
    funWidget->setFixedSize(w, h);
    // 同步更新 144 DPI 基准：当前像素按已应用 DPI 折算，后续跨屏据此换算
    baseFunWidgetSize = DpiUtil::toBaseSize(QSize(w, h), funSizeDpi);
}

// 渲染栈包装（同 buildAiUi）：中止后销毁推迟到渲染栈退出，保证栈内访问安全
void MessageWidget::setText(const QString &text)
{
    ++renderDepth;
    if (appContext)
        appContext->pushRenderWait();
    setTextImpl(text);
    if (appContext)
        appContext->popRenderWait();
    if (--renderDepth == 0 && destroyPending)
        deleteLater();
}

void MessageWidget::setTextImpl(const QString &text)
{
    // 控件已被外部中止渲染（会话已清空/即将销毁）：忽略本次追加
    if (renderingAborted)
        return;
    qDebug() << "MessageWidget setText start" << this;
    this->text = text;
    if (isUser) {
        if (textShow)
            textShow->setText(this->text);
        // setSize();
        return;
    }

    emit setTexting(true);

    parseThinkAndResult(this->text, thinkText, resultText, thinkTextIsRecvEnd);
    qDebug() << "MessageWidget setText ing0" << this;
    if (!thinkText.isEmpty() && !QString("</think>").contains(thinkText)) {
        if (!thinkButtonHaveCreated) {
            thinkButton = new ThinkingButton(appContext);
            thinkButton->setIsShowThinkContent(thinkIsExpand);
            thinkButton->connectButtonClick(this, &MessageWidget::thinkButtonClicked);
            thinkButtonHaveCreated = true;
            textLayout->addWidget(thinkButton);
            textLayout->addWidget(thinkBackWidget);
            thinkBackWidget->setVisible(thinkIsExpand);
        }

        qDebug() << "MessageWidget setText ing1" << this;
        auto thinkCodeBlocks = extractCodeBlocks(thinkText);
        QStringList thinkSplitTextList;
        // 按代码块在原文中的偏移切分：普通文本段（language 为空）无法用 "```\n" 反查围栏
        int thinkTextPos = 0;
        qDebug() << "setText thinkText:" << thinkText << this;
        int thinkCodeShowListLastLen = thinkCodeShowList.size() - 1;
        for (int i = 0; i < thinkCodeBlocks.size(); i++) {
            thinkSplitTextList.append(
                    thinkText.mid(thinkTextPos, thinkCodeBlocks[i].start - thinkTextPos));
            thinkTextPos = thinkCodeBlocks[i].end;
            if (thinkCodeShowListLastLen < i) {
                QPointer<MessageWidget> thinkCodeSelf(this);
                auto *codeShow = new CodeShow(
                        appContext, thinkCodeBlocks[i].code, thinkCodeBlocks[i].language,
                        [thinkCodeSelf]() {
                            if (thinkCodeSelf)
                                thinkCodeSelf->onSizeFinished();
                        },
                        maxWidth - imageLabel->width() - px(80) - px(thinkCodeBlocks[i].indent * 8),
                        this);
                codeShow->hide();
                codeShow->connectCodeCopyButtonClick(copyFun);
                // codeShow->setVisible(thinkIsExpand);
                thinkCodeShowList.append(codeShow);
                thinkCodeShowHostList.append(
                        createCodeShowHost(codeShow, thinkCodeBlocks[i].indent));
            } else {
                thinkCodeShowList[i]->setText(thinkCodeBlocks[i].code, thinkCodeBlocks[i].language);
                qDebug() << "thinkCodeShowList setText end";
            }
            qDebug() << "thinkCodeBlocks[" << i << "]:" << thinkCodeBlocks[i].language
                     << thinkCodeBlocks[i].code.left(5) << "and" << thinkCodeBlocks[i].code.right(5)
                     << "and" << thinkCodeBlocks[i].endMarker << "end";
        }
        thinkSplitTextList.append(thinkText.mid(thinkTextPos));
        qDebug() << "thinkSplitTextList:" << thinkSplitTextList;
        int i = 0;
        int thinkTextShowListLastLen = thinkTextShowList.size() - 1;
        qDebug() << "thinkTextShowListLastLen:" << thinkTextShowListLastLen;
        for (const auto &splitText : thinkSplitTextList) {
            if (!splitText.trimmed().isEmpty()) {
                if (thinkTextShowListLastLen < i) {
                    QPointer<MessageWidget> thinkTextSelf(this);
                    ThinkWidget *thinkWidget = new ThinkWidget(
                            appContext, splitText,
                            [thinkTextSelf]() {
                                if (thinkTextSelf)
                                    thinkTextSelf->onSizeFinished();
                            },
                            maxWidth - imageLabel->width() - px(80), this);
                    // thinkWidget->setVisible(thinkIsExpand);
                    thinkTextShowList.append(thinkWidget);
                    // connect(thinkWidget, &ThinkWidget::setSizeFinished, this,
                    //         &MessageWidget::onSizeFinished);
                    // if (thinkWidget->getIsEmitSizeFinish()) {
                    //     thinkWidget->setIsEmitSizeFinish(false);
                    //     emit thinkWidget->setSizeFinished();
                    // }
                } else {
                    if (splitText.trimmed() != thinkTextShowList[i]->getText()) {
                        // QEventLoop externalLoop, internalLoop;
                        // QTimer processTimer;
                        // processTimer.setInterval(2);
                        // processQueue.enqueue(&processTimer);
                        // QMetaObject::Connection processConnection =
                        //         QObject::connect(&processTimer, &QTimer::timeout, [&]() {
                        //             if (!processQueue.isEmpty()
                        //                 && processQueue.head() == &processTimer) {
                        //                 bool ok = QObject::disconnect(processConnection);
                        //                 qDebug() << "disconnect2 processConnection" << ok;
                        //                 processTimer.stop();
                        thinkTextShowList[i]->setText(splitText);
                        // qDebug() << "internalLoop:" << &internalLoop
                        //          << "externalLoop:" << &externalLoop
                        //          << "checkTimer:" << &checkTimer
                        //          << "processTimer:" << &processTimer;
                        // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
                        if (!loop.isRunning()) {
                            QMetaObject::Connection eventLoopQuitConnect =
                                    QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                                        if (thinkTextShowList[i]->getIsSizeFinish()) {
                                            qDebug() << "getIsSizeFinish before:"
                                                     << thinkTextShowList[i]->getIsSizeFinish()
                                                     << thinkTextShowList[i];
                                            thinkTextShowList[i]->setIsSizeFinish(false);
                                            qDebug() << "getIsSizeFinish after:"
                                                     << thinkTextShowList[i]->getIsSizeFinish()
                                                     << thinkTextShowList[i];
                                            bool ok = QObject::disconnect(eventLoopQuitConnect);
                                            qDebug() << "disconnect2" << ok;
                                            checkTimer.stop();
                                            // qDebug()
                                            //         << "internalLoop:" << &internalLoop
                                            //         << "externalLoop:" << &externalLoop
                                            //         << "checkTimer:" << &checkTimer
                                            //         << "processTimer:" << &processTimer;
                                            loop.quit();
                                            qDebug() << "loop quit2";
                                        }
                                    });
                            checkTimer.start();
                            qDebug() << "checkTimer start2";
                            loop.exec();
                            qDebug() << "loop exec2";
                            // 外部已清空会话并中止渲染（追加期间点击新建聊天/切换会话）：
                            // 立即退出，不再访问随后会被销毁的成员控件
                            if (renderingAborted)
                                return;
                        }
                        // externalLoop.quit();
                        // qDebug() << "externalLoop quit";
                        //             }
                        //         });
                        // qDebug() << "internalLoop:" << &internalLoop
                        //          << "externalLoop:" << &externalLoop << "checkTimer:" << &checkTimer
                        //          << "processTimer:" << &processTimer;
                        // processTimer.start();
                        // qDebug() << "processTimer start2";
                        // externalLoop.exec();
                        // qDebug() << "externalLoop exec2";
                        // processQueue.dequeue();
                    }
                }
                i += 1;
            }
        }
        int j = 0;
        for (int i = 0; i < thinkCodeShowList.size(); ++i) {
            if (!thinkSplitTextList[i].trimmed().isEmpty()) {
                if (thinkTextShowListLastLen < i - j) {
                    // QEventLoop externalLoop, internalLoop;
                    // QTimer processTimer;
                    // processTimer.setInterval(2);
                    // processQueue.enqueue(&processTimer);
                    // QMetaObject::Connection processConnection =
                    //         QObject::connect(&processTimer, &QTimer::timeout, [&]() {
                    //             if (!processQueue.isEmpty()
                    //                 && processQueue.head() == &processTimer) {
                    //                 bool ok = QObject::disconnect(processConnection);
                    //                 qDebug() << "disconnect processConnection" << ok;
                    //                 processTimer.stop();
                    thinkBackVLayout->addWidget(thinkTextShowList[i - j]);
                    // qDebug() << "internalLoop:" << &internalLoop
                    //          << "externalLoop:" << &externalLoop
                    //          << "checkTimer:" << &checkTimer
                    //          << "processTimer:" << &processTimer;
                    // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
                    if (!loop.isRunning()) {
                        QMetaObject::Connection eventLoopQuitConnect =
                                QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                                    if (thinkTextShowList[i - j]->getIsSizeFinish()) {
                                        qDebug() << "getIsSizeFinish before:"
                                                 << thinkTextShowList[i - j]->getIsSizeFinish()
                                                 << thinkTextShowList[i - j];
                                        thinkTextShowList[i - j]->setIsSizeFinish(false);
                                        qDebug() << "getIsSizeFinish after:"
                                                 << thinkTextShowList[i - j]->getIsSizeFinish()
                                                 << thinkTextShowList[i - j];
                                        bool ok = QObject::disconnect(eventLoopQuitConnect);
                                        qDebug() << "disconnect" << ok;
                                        checkTimer.stop();
                                        // qDebug() << "internalLoop:" << &internalLoop
                                        //          << "externalLoop:" << &externalLoop
                                        //          << "checkTimer:" << &checkTimer
                                        //          << "processTimer:" << &processTimer;
                                        loop.quit();
                                        qDebug() << "loop quit";
                                    }
                                });
                        checkTimer.start();
                        qDebug() << "checkTimer start";
                        loop.exec();
                        qDebug() << "loop exec";
                        // 外部已清空会话并中止渲染（追加期间点击新建聊天/切换会话）：
                        // 立即退出，不再访问随后会被销毁的成员控件
                        if (renderingAborted)
                            return;
                    }
                    // externalLoop.quit();
                    // qDebug() << "externalLoop quit";
                    //             }
                    //         });
                    // qDebug() << "internalLoop:" << &internalLoop << "externalLoop:" << &externalLoop
                    //          << "checkTimer:" << &checkTimer << "processTimer:" << &processTimer;
                    // processTimer.start();
                    // qDebug() << "processTimer start";
                    // externalLoop.exec();
                    // qDebug() << "externalLoop exec";
                    // processQueue.dequeue();
                }
            } else {
                j += 1;
            }
            if (thinkCodeShowListLastLen < i) {
                // 嵌套代码块带缩进容器：容器代替 CodeShow 加入布局，左侧留出缩进空白
                QWidget *codeShowHost = thinkCodeShowHostList[i];
                if (codeShowHost) {
                    thinkBackVLayout->addWidget(codeShowHost);
                    codeShowHost->show();
                } else {
                    thinkBackVLayout->addWidget(thinkCodeShowList[i]);
                }
                thinkCodeShowList[i]->show();
                onSizeFinished();
                qDebug() << "thinkCodeShowList addWidget end";
            }
        }
        qDebug() << "thinkTextShowListLastLen thinkTextShowList.size j:" << thinkTextShowListLastLen
                 << thinkTextShowList.size() << j;
        qDebug() << "准备添加最后ThinkWidget";
        if (thinkTextShowListLastLen < thinkTextShowList.size() - 1
            // 尾段判断与 ThinkWidget 创建过滤条件（trimmed 非空）一致：纯空白尾段没有
            // 对应控件，继续添加会重复添加上一段控件或访问空列表崩溃
            && !thinkSplitTextList.last().trimmed().isEmpty()) {
            // QEventLoop externalLoop, internalLoop;
            // QTimer processTimer;
            // processTimer.setInterval(2);
            // processQueue.enqueue(&processTimer);
            // QMetaObject::Connection processConnection =
            //         QObject::connect(&processTimer, &QTimer::timeout, [&]() {
            //             if (!processQueue.isEmpty() && processQueue.head() == &processTimer) {
            //                 bool ok = QObject::disconnect(processConnection);
            //                 qDebug() << "disconnect1 processConnection" << ok;
            //                 processTimer.stop();
            thinkBackVLayout->addWidget(thinkTextShowList.last());
            // qDebug() << "internalLoop:" << &internalLoop
            //          << "externalLoop:" << &externalLoop
            //          << "checkTimer:" << &checkTimer
            //          << "processTimer:" << &processTimer;
            // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
            if (!loop.isRunning()) {
                QMetaObject::Connection eventLoopQuitConnect =
                        QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                            if (thinkTextShowList.last()->getIsSizeFinish()) {
                                qDebug() << "getIsSizeFinish before:"
                                         << thinkTextShowList.last()->getIsSizeFinish()
                                         << thinkTextShowList.last();
                                thinkTextShowList.last()->setIsSizeFinish(false);
                                qDebug() << "getIsSizeFinish after:"
                                         << thinkTextShowList.last()->getIsSizeFinish()
                                         << thinkTextShowList.last();
                                bool ok = QObject::disconnect(eventLoopQuitConnect);
                                qDebug() << "disconnect1" << ok;
                                checkTimer.stop();
                                // qDebug() << "internalLoop:" << &internalLoop
                                //          << "externalLoop:" << &externalLoop
                                //          << "checkTimer:" << &checkTimer
                                //          << "processTimer:" << &processTimer;
                                loop.quit();
                                qDebug() << "loop quit1";
                            }
                        });
                checkTimer.start();
                qDebug() << "checkTimer start1";
                loop.exec();
                qDebug() << "loop exec1";
                // 外部已清空会话并中止渲染（追加期间点击新建聊天/切换会话）：
                // 立即退出，不再访问随后会被销毁的成员控件
                if (renderingAborted)
                    return;
            }
            // externalLoop.quit();
            // qDebug() << "externalLoop quit1";
            //             }
            //         });
            // qDebug() << "internalLoop:" << &internalLoop << "externalLoop:" << &externalLoop
            //          << "checkTimer:" << &checkTimer << "processTimer:" << &processTimer;
            // processTimer.start();
            // qDebug() << "processTimer start1";
            // externalLoop.exec();
            // qDebug() << "externalLoop exec1";
            // processQueue.dequeue();
        }
        qDebug() << "添加完最后ThinkWidget";
        if (thinkTextIsRecvEnd && isRecvFirst) {
            thinkButton->setThinkEnd();
            isRecvFirst = false;
        }
    }

    if (!resultText.isEmpty()) {
        qDebug() << "MessageWidget setText ing2" << this;
        auto resultCodeBlocks = extractCodeBlocks(resultText);
        QStringList resultSplitTextList;
        // 按代码块在原文中的偏移切分：普通文本段（language 为空）无法用 "```\n" 反查围栏
        int resultTextPos = 0;
        qDebug() << "setText resultText:" << resultText << this;
        int resultCodeShowListLastLen = resultCodeShowList.size() - 1;
        for (int i = 0; i < resultCodeBlocks.size(); i++) {
            resultSplitTextList.append(
                    resultText.mid(resultTextPos, resultCodeBlocks[i].start - resultTextPos));
            resultTextPos = resultCodeBlocks[i].end;
            if (resultCodeShowListLastLen < i) {
                qDebug() << "MessageWidget setText ing3" << this;
                QPointer<MessageWidget> resultCodeSelf(this);
                auto *codeShow = new CodeShow(
                        appContext, resultCodeBlocks[i].code, resultCodeBlocks[i].language,
                        [resultCodeSelf]() {
                            if (resultCodeSelf)
                                resultCodeSelf->onSizeFinished();
                        },
                        maxWidth - imageLabel->width() - px(35) - px(resultCodeBlocks[i].indent * 8),
                        this);
                codeShow->hide();
                qDebug() << "MessageWidget setText ing4" << this;
                codeShow->connectCodeCopyButtonClick(copyFun);
                resultCodeShowList.append(codeShow);
                resultCodeShowHostList.append(
                        createCodeShowHost(codeShow, resultCodeBlocks[i].indent));
                qDebug() << "MessageWidget setText ing5" << this;
            } else {
                resultCodeShowList[i]->setText(resultCodeBlocks[i].code,
                                               resultCodeBlocks[i].language);
            }
        }
        resultSplitTextList.append(resultText.mid(resultTextPos));
        int i = 0;
        int resultTextShowListLastLen = resultTextShowList.size() - 1;
        for (const auto &splitText : resultSplitTextList) {
            if (!splitText.trimmed().isEmpty()) {
                if (resultTextShowListLastLen < i) {
                    qDebug() << "messageWidget splitText:" << splitText;
                    QPointer<MessageWidget> resultTextSelf(this);
                    resultTextShowList.append(new TextShow(
                            appContext, splitText,
                            [resultTextSelf]() {
                                if (resultTextSelf)
                                    resultTextSelf->onSizeFinished();
                            },
                            nullptr, maxWidth - imageLabel->width() - px(35), this));
                    // connect(resultTextShowList.last(), &ThinkWidget::setSizeFinished, this,
                    //         &MessageWidget::onSizeFinished);
                    // if (resultTextShowList.last()->getIsEmitSizeFinish()) {
                    //     resultTextShowList.last()->setIsEmitSizeFinish(false);
                    //     emit resultTextShowList.last()->setSizeFinished();
                    // }
                } else {
                    if (splitText.trimmed() != resultTextShowList[i]->getText()) {
                        // QEventLoop externalLoop, internalLoop;
                        // QTimer processTimer;
                        // processTimer.setInterval(2);
                        // processQueue.enqueue(&processTimer);
                        // QMetaObject::Connection processConnection =
                        //         QObject::connect(&processTimer, &QTimer::timeout, [&]() {
                        //             if (!processQueue.isEmpty()
                        //                 && processQueue.head() == &processTimer) {
                        //                 bool ok = QObject::disconnect(processConnection);
                        //                 qDebug() << "disconnect2 processConnection" << ok;
                        //                 processTimer.stop();
                        resultTextShowList[i]->setText(splitText);
                        // qDebug() << "internalLoop:" << &internalLoop
                        //          << "externalLoop:" << &externalLoop
                        //          << "checkTimer:" << &checkTimer
                        //          << "processTimer:" << &processTimer;
                        // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
                        if (!loop.isRunning()) {
                            QMetaObject::Connection eventLoopQuitConnect =
                                    QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                                        if (resultTextShowList[i]->getIsSizeFinish()) {
                                            resultTextShowList[i]->setIsSizeFinish(false);
                                            bool ok = QObject::disconnect(eventLoopQuitConnect);
                                            qDebug() << "disconnect2" << ok;
                                            checkTimer.stop();
                                            // qDebug()
                                            //         << "internalLoop:" << &internalLoop
                                            //         << "externalLoop:" << &externalLoop
                                            //         << "checkTimer:" << &checkTimer
                                            //         << "processTimer:" << &processTimer;
                                            loop.quit();
                                            qDebug() << "loop quit2";
                                        }
                                    });
                            checkTimer.start();
                            qDebug() << "checkTimer start2";
                            loop.exec();
                            qDebug() << "loop exec2";
                            // 外部已清空会话并中止渲染（追加期间点击新建聊天/切换会话）：
                            // 立即退出，不再访问随后会被销毁的成员控件
                            if (renderingAborted)
                                return;
                        }
                        // externalLoop.quit();
                        // qDebug() << "externalLoop quit2";
                        //             }
                        //         });
                        // qDebug() << "internalLoop:" << &internalLoop
                        //          << "externalLoop:" << &externalLoop << "checkTimer:" << &checkTimer
                        //          << "processTimer:" << &processTimer;
                        // processTimer.start();
                        // qDebug() << "processTimer start2";
                        // externalLoop.exec();
                        // qDebug() << "externalLoop exec2";
                        // processQueue.dequeue();
                    }
                }
                i += 1;
            }
        }
        int j = 0;
        for (int i = 0; i < resultCodeShowList.size(); ++i) {
            if (!resultSplitTextList[i].trimmed().isEmpty()) {
                if (resultTextShowListLastLen < i - j) {
                    // QEventLoop externalLoop, internalLoop;
                    // QTimer processTimer;
                    // processTimer.setInterval(2);
                    // processQueue.enqueue(&processTimer);
                    // QMetaObject::Connection processConnection =
                    //         QObject::connect(&processTimer, &QTimer::timeout, [&]() {
                    //             if (!processQueue.isEmpty()
                    //                 && processQueue.head() == &processTimer) {
                    //                 bool ok = QObject::disconnect(processConnection);
                    //                 qDebug() << "disconnect processConnection" << ok;
                    //                 processTimer.stop();
                    textLayout->addWidget(resultTextShowList[i - j]);
                    // qDebug() << "internalLoop:" << &internalLoop
                    //          << "externalLoop:" << &externalLoop
                    //          << "checkTimer:" << &checkTimer
                    //          << "processTimer:" << &processTimer;
                    // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
                    if (!loop.isRunning()) {
                        QMetaObject::Connection eventLoopQuitConnect =
                                QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                                    if (resultTextShowList[i - j]->getIsSizeFinish()) {
                                        resultTextShowList[i - j]->setIsSizeFinish(false);
                                        bool ok = QObject::disconnect(eventLoopQuitConnect);
                                        qDebug() << "disconnect" << ok;
                                        checkTimer.stop();
                                        // qDebug() << "internalLoop:" << &internalLoop
                                        //          << "externalLoop:" << &externalLoop
                                        //          << "checkTimer:" << &checkTimer
                                        //          << "processTimer:" << &processTimer;
                                        loop.quit();
                                        qDebug() << "loop quit";
                                    }
                                });
                        checkTimer.start();
                        qDebug() << "checkTimer start";
                        loop.exec();
                        qDebug() << "loop exec";
                        // 外部已清空会话并中止渲染（追加期间点击新建聊天/切换会话）：
                        // 立即退出，不再访问随后会被销毁的成员控件
                        if (renderingAborted)
                            return;
                    }
                    // externalLoop.quit();
                    // qDebug() << "externalLoop quit";
                    //             }
                    //         });
                    // qDebug() << "internalLoop:" << &internalLoop << "externalLoop:" << &externalLoop
                    //          << "checkTimer:" << &checkTimer << "processTimer:" << &processTimer;
                    // processTimer.start();
                    // qDebug() << "processTimer start";
                    // externalLoop.exec();
                    // qDebug() << "externalLoop exec";
                    // processQueue.dequeue();
                }
            } else {
                j += 1;
            }
            if (resultCodeShowListLastLen < i) {
                // 嵌套代码块带缩进容器：容器代替 CodeShow 加入布局，左侧留出缩进空白
                QWidget *codeShowHost = resultCodeShowHostList[i];
                if (codeShowHost) {
                    textLayout->addWidget(codeShowHost);
                    codeShowHost->show();
                } else {
                    textLayout->addWidget(resultCodeShowList[i]);
                }
                resultCodeShowList[i]->show();
                onSizeFinished();
            }
        }
        if (resultTextShowListLastLen < resultTextShowList.size() - 1
            // 尾段判断与 TextShow 创建过滤条件（trimmed 非空）一致：纯空白尾段没有
            // 对应控件，继续添加会重复添加上一段控件或访问空列表崩溃
            && !resultSplitTextList.last().trimmed().isEmpty()) {
            // QEventLoop externalLoop, internalLoop;
            // QTimer processTimer;
            // processTimer.setInterval(2);
            // processQueue.enqueue(&processTimer);
            // QMetaObject::Connection processConnection =
            //         QObject::connect(&processTimer, &QTimer::timeout, [&]() {
            //             if (!processQueue.isEmpty() && processQueue.head() == &processTimer) {
            //                 bool ok = QObject::disconnect(processConnection);
            //                 qDebug() << "disconnect1 processConnection" << ok;
            //                 processTimer.stop();
            textLayout->addWidget(resultTextShowList.last());
            // qDebug() << "internalLoop:" << &internalLoop
            //          << "externalLoop:" << &externalLoop
            //          << "checkTimer:" << &checkTimer
            //          << "processTimer:" << &processTimer;
            // 防重入：同一 QEventLoop 实例嵌套 exec() 会返回 -1 且产生悬空 lambda，重入时跳过等待
            if (!loop.isRunning()) {
                QMetaObject::Connection eventLoopQuitConnect =
                        QObject::connect(&checkTimer, &QTimer::timeout, [&]() {
                            if (resultTextShowList.last()->getIsSizeFinish()) {
                                resultTextShowList.last()->setIsSizeFinish(false);
                                bool ok = QObject::disconnect(eventLoopQuitConnect);
                                qDebug() << "disconnect1" << ok;
                                checkTimer.stop();
                                // qDebug() << "internalLoop:" << &internalLoop
                                //          << "externalLoop:" << &externalLoop
                                //          << "checkTimer:" << &checkTimer
                                //          << "processTimer:" << &processTimer;
                                loop.quit();
                                qDebug() << "loop quit1";
                            }
                        });
                checkTimer.start();
                qDebug() << "checkTimer start1";
                loop.exec();
                qDebug() << "loop exec1";
                // 外部已清空会话并中止渲染（追加期间点击新建聊天/切换会话）：
                // 立即退出，不再访问随后会被销毁的成员控件
                if (renderingAborted)
                    return;
            }
            // externalLoop.quit();
            // qDebug() << "externalLoop quit1";
            //             }
            //         });
            // qDebug() << "internalLoop:" << &internalLoop << "externalLoop:" << &externalLoop
            //          << "checkTimer:" << &checkTimer << "processTimer:" << &processTimer;
            // processTimer.start();
            // qDebug() << "processTimer start1";
            // externalLoop.exec();
            // qDebug() << "externalLoop exec1";
            // processQueue.dequeue();
        }
    }

    // syncThinkTimeLength();
    // setSize();
    // emit resizeFinished(this);
    emit setTexting(false);
    qDebug() << "MessageWidget setText end";
}

void MessageWidget::removeLoadingWidget()
{
    if (isUser || loadingWidgetIsRemove)
        return;
    textBoxLayout->removeWidget(loadingWidget);
    loadingWidget->deleteLater();
    loadingWidgetIsRemove = true;
    textBoxLayout->addWidget(funWidget);
    textBoxLayout->setSpacing(0);
    textBoxWidget->setFixedSize(qMax(textWidget->width(), funWidget->width()),
                                textWidget->height() + funWidget->height());
    setFixedSize(qMin(imageLabel->width() + textBoxWidget->width() + px(5), maxWidth),
                 qMax(imageLabel->height(), textBoxWidget->height()));
}

void MessageWidget::onSizeFinished()
{
    // 外部已中止渲染（会话已清空/控件即将销毁）：跳过尺寸/布局回调，
    // 避免子控件渲染完成回调（sizeFinishFun）在控件废弃后继续触发布局更新
    if (renderingAborted)
        return;
    static int i;
    i += 1;
    qDebug() << "onSizeFinished" << i << this;
    // ThinkWidget *thinkWidget = qobject_cast<ThinkWidget *>(sender());
    // if (thinkWidget->getIsEmitSizeFinish())
    //     thinkWidget->setIsEmitSizeFinish(false);
    // if (isUser)
    //     emit resizeFinished();

    if (!isUser) {
        // bool isContinue = false;
        // if (CodeShow *codeShow = qobject_cast<CodeShow *>(sender())) {
        //     for (auto *oneCodeShow :
        //          thinkBackWidget->findChildren<CodeShow *>(Qt::FindDirectChildrenOnly)) {
        //         if (codeShow == oneCodeShow) {
        //             isContinue = true;
        //             break;
        //         }
        //     }
        //     if (!isContinue) {
        //         for (auto *oneCodeShow :
        //              textWidget->findChildren<CodeShow *>(Qt::FindDirectChildrenOnly)) {
        //             if (codeShow == oneCodeShow) {
        //                 isContinue = true;
        //                 break;
        //             }
        //         }
        //     }
        // } else if (ThinkWidget *thinkWidget = qobject_cast<ThinkWidget *>(sender())) {
        //     for (auto *oneThinkWidget :
        //          thinkBackWidget->findChildren<ThinkWidget *>(Qt::FindDirectChildrenOnly)) {
        //         if (thinkWidget == oneThinkWidget) {
        //             isContinue = true;
        //             break;
        //         }
        //     }
        //     if (!isContinue) {
        //         for (auto *oneTextShow :
        //              textWidget->findChildren<TextShow *>(Qt::FindDirectChildrenOnly)) {
        //             if (thinkWidget == qobject_cast<ThinkWidget *>(oneTextShow)) {
        //                 isContinue = true;
        //                 break;
        //             }
        //         }
        //     }
        // }
        // if (!isContinue)
        //     return;

        syncThinkTimeLength();
    }
    qDebug() << "onSizeFinished setSize before";
    setSize();
    qDebug() << "onSizeFinished resizeFinished before";
    emit resizeFinished(this);
    qDebug() << "onSizeFinished resizeFinished after";
}

ListWidget *MessageWidget::getListWidget()
{
    return listWidget;
}

bool MessageWidget::hasSelectedText()
{
    qDebug() << "MessageWidget::hasSelectedText 1";
    if (isUser) {
        qDebug() << "textShow->hasSelectedText():" << textShow->hasSelectedText();
        return textShow ? textShow->hasSelectedText() : false;
    }
    qDebug() << "MessageWidget::hasSelectedText 2";
    for (auto *thinkWidget : thinkTextShowList)
        if (thinkWidget->hasSelectedText())
            return true;
    qDebug() << "MessageWidget::hasSelectedText 3";
    for (auto *codeShow : thinkCodeShowList)
        if (codeShow->hasSelectedText())
            return true;
    qDebug() << "MessageWidget::hasSelectedText 4";
    for (auto *textShow : resultTextShowList)
        if (textShow->hasSelectedText())
            return true;
    qDebug() << "MessageWidget::hasSelectedText 5";
    for (auto *codeShow : resultCodeShowList)
        if (codeShow->hasSelectedText())
            return true;
    qDebug() << "MessageWidget::hasSelectedText 6";
    return false;
}

QString MessageWidget::getSelectedText()
{
    qDebug() << "MessageWidget::getSelectedText 1";
    if (isUser) {
        return textShow ? textShow->getSelectedText() : "";
    }
    qDebug() << "MessageWidget::getSelectedText 2";
    for (auto *thinkWidget : thinkTextShowList)
        if (thinkWidget->hasSelectedText())
            return thinkWidget->getSelectedText();
    qDebug() << "MessageWidget::getSelectedText 3";
    for (auto *codeShow : thinkCodeShowList)
        if (codeShow->hasSelectedText())
            return codeShow->getSelectedText();
    qDebug() << "MessageWidget::getSelectedText 4";
    for (auto *textShow : resultTextShowList)
        if (textShow->hasSelectedText())
            return textShow->getSelectedText();
    qDebug() << "MessageWidget::getSelectedText 5";
    for (auto *codeShow : resultCodeShowList)
        if (codeShow->hasSelectedText())
            return codeShow->getSelectedText();
    qDebug() << "MessageWidget::getSelectedText 6";
    return "";
}
