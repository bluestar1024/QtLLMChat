#include "codeshow.h"
#include "appcontext.h"
#include "dpiutil.h"

#include <QtCore/QPointer>
#include <QtGui/QIcon>
#include <QtGui/QPalette>
#include <QtGui/QTextOption>

// 代码块四周的描边内衬：布局边距与代码区宽度必须由同一常量推导。
// 布局边距固定为 1px（与 paintEvent 的 1px 描边一致）
namespace {
constexpr int kBorderWidth = 1;
} // namespace

CodeShow::CodeShow(AppContext *appContext, const QString &codeText, const QString &lexerName,
                   std::function<void()> sizeFinishFun, int maxWidth, QWidget *parent)
    : QWidget(parent),
      appContext(appContext),
      codeText(codeText),
      lexerName(lexerName),
      sizeFinishFun(sizeFinishFun),
      maxWidth(maxWidth),
      isLightThemeStyle(false),
      isWordWrap(true)
{
    resize(this->maxWidth, 40);
    connect(this, &CodeShow::setSizeFinished, this->sizeFinishFun);
    qDebug() << "connect CodeShow";
    setupUI();
}

CodeShow::~CodeShow() { }

void CodeShow::setupUI()
{
    qDebug() << "CodeShow setupUI start" << this;
    const qreal dpi = appContext->currentDpi();
    topWidget = new QWidget();
    topSubLeftWidget = new QWidget();
    topSubRightWidget = new QWidget();

    qDebug() << "CodeShow setupUI ing0" << this;
    label = new QLabel(lexerName);
    // 字体族由 AppContext 统一注册缓存（原先每个 CodeShow 都自行 addApplicationFont，
    // 会话切换/窗口重建时大量创建会使字体数据库重复累积，
    // applicationFontFamilies 返回空列表后 at(0) 越界读取引发崩溃）；
    // 返回空串表示字体不可用，跳过设置使用默认字体
    const QString &fontFamily = appContext->fontFamily();
    if (!fontFamily.isEmpty()) {
        // 像素字号（与 CodeEditor 及全局一致）：跨屏缩放由消息重建链统一处理
        QFont font(fontFamily);
        font.setPixelSize(appContext->windowFontPixelSize());
        label->setFont(font);
    }
    QPalette pal = label->palette();
    pal.setColor(QPalette::Text, Qt::white);
    label->setPalette(pal);
    label->adjustSize();

    qDebug() << "CodeShow setupUI ing1" << this;
    int topHeight = qMax(label->height(), DpiUtil::scalePx(24, dpi));
    topWidget->setFixedHeight(topHeight);
    topSubLeftWidget->setFixedHeight(topHeight);
    topSubRightWidget->setFixedHeight(topHeight);

    qDebug() << "CodeShow setupUI ing2" << this;
    const int buttonSize = qMax(topHeight - DpiUtil::scalePx(10, dpi), 1);
    toggleThemeButton = new PushButton(appContext, "日间主题");
    toggleThemeButton->setFixedSize(buttonSize, buttonSize);
    lightThemeImagesPath = appContext->imagesDir() + "/light_theme.png";
    darkThemeImagesPath = appContext->imagesDir() + "/dark_theme.png";
    toggleThemeButton->setIcon(QIcon(lightThemeImagesPath));
    toggleThemeButton->setIconSize(QSize(buttonSize, buttonSize));
    toggleThemeButton->setStyleSheet("border: none; background: transparent;");
    connect(toggleThemeButton, &QPushButton::clicked, this, &CodeShow::toggleThemeStyle);

    qDebug() << "CodeShow setupUI ing3" << this;
    wordWrapButton = new PushButton(appContext, "折叠成单行");
    wordWrapButton->setFixedSize(buttonSize, buttonSize);
    lightWordWrapImagesPath = appContext->imagesDir() + "/light_word_wrap.png";
    lightSingleLineImagesPath = appContext->imagesDir() + "/light_single_line.png";
    darkWordWrapImagesPath = appContext->imagesDir() + "/dark_word_wrap.png";
    darkSingleLineImagesPath = appContext->imagesDir() + "/dark_single_line.png";
    wordWrapButton->setIcon(QIcon(lightSingleLineImagesPath));
    wordWrapButton->setIconSize(QSize(buttonSize, buttonSize));
    wordWrapButton->setStyleSheet("border: none; background: transparent;");
    connect(wordWrapButton, &QPushButton::clicked, this, &CodeShow::setLineWordWrapMode);

    qDebug() << "CodeShow setupUI ing4" << this;
    codeCopyButton = new PushButton(appContext, "复制代码");
    codeCopyButton->setFixedSize(buttonSize, buttonSize);
    lightCodeCopyImagesPath = appContext->imagesDir() + "/light_code_copy.png";
    darkCodeCopyImagesPath = appContext->imagesDir() + "/dark_code_copy.png";
    codeCopyButton->setIcon(QIcon(lightCodeCopyImagesPath));
    codeCopyButton->setIconSize(QSize(buttonSize, buttonSize));
    codeCopyButton->setStyleSheet("border: none; background: transparent;");
    connect(codeCopyButton, &QPushButton::clicked, this, &CodeShow::copyCode);

    qDebug() << "CodeShow setupUI ing5" << this;
    QHBoxLayout *topSubLeftHLayout = new QHBoxLayout(topSubLeftWidget);
    topSubLeftHLayout->setAlignment(Qt::AlignLeft);
    topSubLeftHLayout->setContentsMargins(0, (topHeight - label->height()) / 2, 0,
                                          (topHeight - label->height()) / 2);
    topSubLeftHLayout->addWidget(label);

    QHBoxLayout *topSubRightHLayout = new QHBoxLayout(topSubRightWidget);
    topSubRightHLayout->setAlignment(Qt::AlignRight);
    topSubRightHLayout->setContentsMargins(
            DpiUtil::scaleMargins(QMargins(0, 5, 0, 5), dpi));
    topSubRightHLayout->setSpacing(DpiUtil::scalePx(5, dpi, 0));
    topSubRightHLayout->addWidget(toggleThemeButton);
    topSubRightHLayout->addWidget(wordWrapButton);
    topSubRightHLayout->addWidget(codeCopyButton);

    QHBoxLayout *topHLayout = new QHBoxLayout(topWidget);
    topHLayout->addWidget(topSubLeftWidget, 0, Qt::AlignLeft);
    topHLayout->addWidget(topSubRightWidget, 0, Qt::AlignRight);
    topHLayout->setContentsMargins(DpiUtil::scaleMargins(QMargins(10, 0, 10, 0), dpi));

    qDebug() << "CodeShow setupUI ing6" << this;
    codeEdit = new CodeEditor(appContext, qMax(maxWidth - 2 * kBorderWidth, 1));
    qDebug() << "CodeShow setupUI ing9" << this;
    // lambda 捕获 QPointer 而非裸 this：CodeEditor 析构链中可能仍触发此连接
    // （CodeShow 的 disconnectAll 尚未执行），对象已销毁时必须安全跳过，
    // 否则会回调到已销毁的 MessageWidget（sizeFinishFun 捕获裸 this）导致悬空访问
    QPointer<CodeShow> self(this);
    connect(codeEdit, &CodeEditor::setSizeFinished, [self]() {
        if (!self)
            return;
        self->setFixedSize(self->maxWidth,
                           self->codeEdit->height() + self->topWidget->height()
                                   + 2 * kBorderWidth);
        emit self->setSizeFinished();
    });
    qDebug() << "CodeShow setupUI ing91" << this;
    codeEdit->highlightCode(codeText, lexerName);

    qDebug() << "CodeShow setupUI ing7" << this;
    QVBoxLayout *mainVLayout = new QVBoxLayout(this);
    mainVLayout->addWidget(topWidget);
    mainVLayout->addWidget(codeEdit);
    mainVLayout->setContentsMargins(kBorderWidth, kBorderWidth, kBorderWidth, kBorderWidth);
    mainVLayout->setSpacing(0);

    qDebug() << "CodeShow setupUI ing8" << this;
    applyDarkStyle();
    qDebug() << "CodeShow setupUI end" << this;
}

void CodeShow::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(borderColor);
    painter.setPen(pen);
    painter.drawRoundedRect(rect(), DpiUtil::scalePx(10, appContext->currentDpi()),
                            DpiUtil::scalePx(10, appContext->currentDpi()));
}

QString CodeShow::getText() const
{
    return codeText;
}
QString CodeShow::getLexerName() const
{
    return lexerName;
}

void CodeShow::setText(const QString &codeText, const QString &lexerName)
{
    this->codeText = codeText;
    this->lexerName = lexerName;
    codeEdit->highlightCode(codeText, lexerName);
    codeEdit->setFixedWidth(qMax(maxWidth - 2 * kBorderWidth, 1));
}

bool CodeShow::hasSelectedText() const
{
    return codeEdit->textCursor().hasSelection();
}

void CodeShow::updateSize(qreal curDpi, qreal lastDpi, int newMaxWidth)
{
    if (lastDpi <= 0 || curDpi <= 0 || newMaxWidth <= 0)
        return;
    // 语言标签字体：像素字号不随屏 DPI 自动变化，必须按新像素字号显式重设
    const QString &fontFamily = appContext->fontFamily();
    if (!fontFamily.isEmpty()) {
        QFont font(fontFamily);
        font.setPixelSize(appContext->windowFontPixelSize());
        label->setFont(font);
    }
    label->adjustSize();
    // 顶栏高度与按钮尺寸按标签高度重算；顶栏最小高度与按钮内缩按当前 DPI
    // 从 144 基准换算，保证拖动中与释放后重建的结果相同
    const int topHeight = qMax(label->height(), DpiUtil::scalePx(24, curDpi));
    topWidget->setFixedHeight(topHeight);
    topSubLeftWidget->setFixedHeight(topHeight);
    topSubRightWidget->setFixedHeight(topHeight);
    const int buttonSize = qMax(topHeight - DpiUtil::scalePx(10, curDpi), 1);
    toggleThemeButton->setFixedSize(buttonSize, buttonSize);
    toggleThemeButton->setIconSize(QSize(buttonSize, buttonSize));
    wordWrapButton->setFixedSize(buttonSize, buttonSize);
    wordWrapButton->setIconSize(QSize(buttonSize, buttonSize));
    codeCopyButton->setFixedSize(buttonSize, buttonSize);
    codeCopyButton->setIconSize(QSize(buttonSize, buttonSize));
    if (QHBoxLayout *leftLayout = qobject_cast<QHBoxLayout *>(topSubLeftWidget->layout()))
        leftLayout->setContentsMargins(0, (topHeight - label->height()) / 2, 0,
                                       (topHeight - label->height()) / 2);
    // 顶栏左右内边距与右侧按钮间距同样按新 DPI 换算
    if (QHBoxLayout *rightLayout = qobject_cast<QHBoxLayout *>(topSubRightWidget->layout())) {
        rightLayout->setContentsMargins(
                DpiUtil::scaleMargins(QMargins(0, 5, 0, 5), curDpi));
        rightLayout->setSpacing(DpiUtil::scalePx(5, curDpi, 0));
    }
    if (QHBoxLayout *topLayout = qobject_cast<QHBoxLayout *>(topWidget->layout()))
        topLayout->setContentsMargins(DpiUtil::scaleMargins(QMargins(10, 0, 10, 0), curDpi));
    // 宽度与代码区宽度按新最大宽度设置（代码区宽 = 本控件宽 - 边框，与构造一致）
    maxWidth = newMaxWidth;
    codeEdit->setFixedWidth(qMax(maxWidth - 2 * kBorderWidth, 1));
    codeEdit->updateSize(curDpi, lastDpi);
    setFixedSize(maxWidth, codeEdit->height() + topWidget->height() + 2 * kBorderWidth);
    update();
}

QString CodeShow::getSelectedText() const
{
    return codeEdit->textCursor().selectedText();
}

void CodeShow::toggleThemeStyle()
{
    isLightThemeStyle = !isLightThemeStyle;
    if (isLightThemeStyle)
        applyLightStyle();
    else
        applyDarkStyle();
    codeEdit->setThemeStyle(isLightThemeStyle);
    repaint();
}

void CodeShow::applyDarkStyle()
{
    topWidget->setStyleSheet("background-color: #34343c; border-top-left-radius: 7px; "
                             "border-top-right-radius: 7px;");
    QPalette pal = label->palette();
    pal.setColor(QPalette::Text, QColor(Qt::white));
    label->setPalette(pal);
    toggleThemeButton->setIcon(QIcon(lightThemeImagesPath));
    toggleThemeButton->setTipText("日间主题");
    wordWrapButton->setIcon(
            QIcon(isWordWrap ? lightSingleLineImagesPath : lightWordWrapImagesPath));
    codeCopyButton->setIcon(QIcon(lightCodeCopyImagesPath));
    borderColor = QColor(Qt::transparent);
}

void CodeShow::applyLightStyle()
{
    topWidget->setStyleSheet("background-color: #f3f4f3; border-top-left-radius: 7px; "
                             "border-top-right-radius: 7px;");
    QPalette pal = label->palette();
    pal.setColor(QPalette::Text, QColor(Qt::black));
    label->setPalette(pal);
    toggleThemeButton->setIcon(QIcon(darkThemeImagesPath));
    toggleThemeButton->setTipText("夜间主题");
    wordWrapButton->setIcon(QIcon(isWordWrap ? darkSingleLineImagesPath : darkWordWrapImagesPath));
    codeCopyButton->setIcon(QIcon(darkCodeCopyImagesPath));
    borderColor = QColor(196, 196, 212);
}

void CodeShow::setLineWordWrapMode()
{
    isWordWrap = !isWordWrap;
    if (isWordWrap) {
        codeEdit->setWordWrapMode(QTextOption::WordWrap);
        codeEdit->setLineWrapMode(QTextEdit::WidgetWidth);
        wordWrapButton->setIcon(
                QIcon(isLightThemeStyle ? darkSingleLineImagesPath : lightSingleLineImagesPath));
        wordWrapButton->setTipText("折叠成单行");
    } else {
        codeEdit->setWordWrapMode(QTextOption::NoWrap);
        codeEdit->setLineWrapMode(QTextEdit::NoWrap);
        wordWrapButton->setIcon(
                QIcon(isLightThemeStyle ? darkWordWrapImagesPath : lightWordWrapImagesPath));
        wordWrapButton->setTipText("自动换行");
    }
    codeEdit->adjustSize();
}

void CodeShow::copyCode()
{
    QApplication::clipboard()->setText(codeText);
}

void CodeShow::connectCodeCopyButtonClick(std::function<void()> fun)
{
    connect(codeCopyButton, &QPushButton::clicked, [=](bool) {
        if (fun)
            fun();
    });
}

void CodeShow::connectCodeCopyButtonClick(std::function<void(bool)> fun)
{
    connect(codeCopyButton, &QPushButton::clicked, this, [=](bool checked) {
        if (fun)
            fun(checked);
    });
}
