#include "chatuserlist.h"
#include <QTimer>
#include <QCoreApplication>
#include "usermgr.h"
ChatUserList::ChatUserList(QWidget *parent):QListWidget(parent),_load_pending(false)
{
    Q_UNUSED(parent);
    this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 安装事件过滤器
    this->viewport()->installEventFilter(this);
}

bool ChatUserList::eventFilter(QObject *watched, QEvent *event)
{
    // 检查事件是否是鼠标悬浮进入或离开
    if (watched == this->viewport()) {
        if (event->type() == QEvent::Enter) {
            // 鼠标悬浮，显示滚动条
            this->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        } else if (event->type() == QEvent::Leave) {
            // 鼠标离开，隐藏滚动条
            this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        }
    }

    // 检查事件是否是鼠标滚轮事件
    if (watched == this->viewport() && event->type() == QEvent::Wheel) {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
        int numDegrees = wheelEvent->angleDelta().y() / 8;
        int numSteps = numDegrees / 15; // 计算滚动步数

        // 设置滚动幅度
        this->verticalScrollBar()->setValue(this->verticalScrollBar()->value() - numSteps);

        // 检查是否滚动到底部
        QScrollBar *scrollBar = this->verticalScrollBar();
        int maxScrollValue = scrollBar->maximum();
        int currentValue = scrollBar->value();
        //int pageSize = 10; // 每页加载的联系人数量

        if (maxScrollValue - currentValue <= 0) { // 判断是否已滚到底部
            auto b_loaded = UserMgr::GetInstance()->IsLoadChatFin(); // 检查是否已加载完所有聊天数据

            if (b_loaded) {
                return true; // 如果已加载完，直接返回，不再加载
            }

            if (_load_pending) {
                return true; // 如果正在加载中，避免重复触发
            }

            // 滚动到底部，准备加载新的联系人
            qDebug() << "load more chat user";
            _load_pending = true; // 标记为“加载中”，防止重复触发

            QTimer::singleShot(100, [this]() { // 延迟100ms执行异步任务
                _load_pending = false; // 加载完成后清除标记
                QCoreApplication::quit(); // ❗ 注意：这里可能是调试代码或错误！

                // 发送信号通知界面开始加载更多聊天内容
                emit sig_loading_chat_user();
            });
        }

        return true; // 停止事件传递
    }

    return QListWidget::eventFilter(watched, event);
}