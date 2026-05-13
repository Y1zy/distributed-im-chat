#include "clickedoncelabel.h"


ClickedOnceLabel::ClickedOnceLabel(QWidget *parent) : QLabel(parent)
{
    setCursor(Qt::PointingHandCursor);
}

void ClickedOnceLabel::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit clicked(this->text());
        return;
    }
    // 调用基类的mousePressEvent以保证正常的事件处理 (注意：注释写的是Press，但代码逻辑在Release中)
    QLabel::mousePressEvent(event);
}