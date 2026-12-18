#include "custommenu.h"

#include <QtCore/QEvent>
#include <QtWidgets/QGraphicsEffect>

CustomMenu::CustomMenu(QWidget *parent) : QMenu(parent)
{
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
}

CustomMenu::~CustomMenu() { }

bool CustomMenu::event(QEvent *e)
{
    const bool handled = QMenu::event(e);
    // Windows11 样式 polish 时会自动给 QMenu 挂 QGraphicsDropShadowEffect（偏移
    // (3,3) 的默认阴影），在圆角样式表的圆角外露出黑影；polish 发生在构造之后，
    // 重新 polish 也会再次挂上，因此在 Polish / StyleChange 之后移除
    if ((e->type() == QEvent::Polish || e->type() == QEvent::StyleChange) && graphicsEffect())
        setGraphicsEffect(nullptr);
    return handled;
}
