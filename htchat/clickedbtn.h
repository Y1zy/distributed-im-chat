#ifndef CLICKEDBTN_H
#define CLICKEDBTN_H
#include <QMouseEvent>
#include <QPushButton>
#include <QEvent>
#include <QWidget>

class ClickedBtn : public QPushButton
{
    Q_OBJECT  // 👉 必须有此宏，才能使用信号槽机制（即使本例未显式用信号）
public:
    // 构造函数：可指定父控件（默认为 nullptr）
    ClickedBtn(QWidget *parent = nullptr);

    // 析构函数（注意：此处写法有误！见下方说明）
    ~ClickedBtn();  // ❗ 错误：不应加 `override`，且应为 `virtual` 或默认析构

    // 设置按钮三种状态的文本（normal/hover/press）
    void SetState(QString normal, QString hover, QString press);

protected:
    // 重写鼠标进入事件（当鼠标移入按钮区域时触发）
    virtual void enterEvent(QEnterEvent* event) override;
    // 重写鼠标离开事件（当鼠标移出按钮区域时触发）
    virtual void leaveEvent(QEvent *event) override;
    virtual void mousePressEvent(QMouseEvent*event) override;
    virtual void mouseReleaseEvent(QMouseEvent*event) override;
private:
    // 可能用于存储三态文本（需在 .cpp 中实现）
    QString _normal;
    QString _hover;
    QString _press;
};

#endif // CLICKEDBTN_H
