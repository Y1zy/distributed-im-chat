#ifndef APPLYFRIENDITEM_H
#define APPLYFRIENDITEM_H
#include "userdata.h"
#include <memory.h>
#include <QWidget>
#include <listitembase.h>
namespace Ui {
class ApplyFriendItem;
}

class ApplyFriendItem : public ListItemBase
{
    Q_OBJECT

public:
    explicit ApplyFriendItem(QWidget *parent = nullptr);
    ~ApplyFriendItem(); // 析构函数，提示重写了基类析构
    void SetInfo(std::shared_ptr<ApplyInfo> apply_info);
    void ShowAddBtn(bool bshow);
    // 重写 sizeHint，用于在列表控件中设置该行的高度
    QSize sizeHint() const override {
        return QSize(250, 80); // 返回自定义的尺寸
    }
    int GetUid();

private:
    Ui::ApplyFriendItem *ui; // Qt Designer 生成的 UI 指针
    std::shared_ptr<ApplyInfo> _apply_info; // 存储申请信息的智能指针
    bool _added; // 标记是否已添加

signals:
    // 自定义信号，点击“同意”或类似操作时发出
    void sig_auth_friend(std::shared_ptr<ApplyInfo> apply_info);
};

#endif // APPLYFRIENDITEM_H
