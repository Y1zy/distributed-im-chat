#include "contactuserlist.h"
#include "global.h"
#include "grouptipitem.h"
#include "listitembase.h"
#include "grouptipitem.h"
#include "conuseritem.h"
#include <QRandomGenerator>
#include "tcpmgr.h"
#include <QWidget>
#include "userdata.h"
#include "usermgr.h"
#include <QTimer>
#include <QCoreApplication>
ContactUserList::ContactUserList(QWidget *parent):_add_friend_item(nullptr), _load_pending(false)
{
    Q_UNUSED(parent);
    this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 安装事件过滤器
    this->viewport()->installEventFilter(this);

    // 模拟从数据库或者后端传输过来的数据, 进行列表加载
    addContactUserList();
    // 连接点击的信号和槽
    connect(this, &QListWidget::itemClicked, this, &ContactUserList::slot_item_clicked);
    // 链接对端同意认证后通知的信号
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_add_auth_friend, this, &ContactUserList::slot_add_auth_firend);
    // 链接自己点击同意认证后界面刷新
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_auth_rsp, this, &ContactUserList::slot_auth_rsp);

}


void ContactUserList::ShowRedPoint(bool bshow /*= true*/){
    _add_friend_item->ShowRedPoint(bshow);
}


void ContactUserList::addContactUserList()
{
    auto * groupTip = new GroupTipItem();
    QListWidgetItem *item = new QListWidgetItem;
    item->setSizeHint(groupTip->sizeHint());
    this->addItem(item);
    this->setItemWidget(item, groupTip);
    item->setFlags(item->flags() & ~Qt::ItemIsSelectable);

    _add_friend_item = new ConUserItem();
    _add_friend_item->setObjectName("new_friend_item");
    _add_friend_item->SetInfo(0,tr("新的朋友"),":/res/add_friend.png");
    _add_friend_item->SetItemType(ListItemType::APPLY_FRIEND_ITEM);

    QListWidgetItem *add_item = new QListWidgetItem;
    //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
    add_item->setSizeHint(_add_friend_item->sizeHint());
    this->addItem(add_item);
    this->setItemWidget(add_item, _add_friend_item);

    //默认设置新的朋友申请条目被选中
    this->setCurrentItem(add_item);

    auto * groupCon = new GroupTipItem();
    groupCon->SetGroupTip(tr("联系人"));
    _groupitem = new QListWidgetItem;
    _groupitem->setSizeHint(groupCon->sizeHint());
    this->addItem(_groupitem);
    this->setItemWidget(_groupitem, groupCon);
    _groupitem->setFlags(_groupitem->flags() & ~Qt::ItemIsSelectable);

    // 加载后发送过去的好友列表
    auto con_list = UserMgr::GetInstance()->GetConListPerPage(); // 获取当前页联系人列表
    for (auto& con_ele : con_list) { // 遍历每个联系人元素
        auto* con_user_wid = new ConUserItem(); // 创建自定义控件：显示单个联系人的信息
        con_user_wid->SetInfo(con_ele->_uid, con_ele->_name, con_ele->_icon); // 设置 UID、名称、头像

        QListWidgetItem* item = new QListWidgetItem(); // 创建 QListWidgetItem（Qt 列表项容器）

        // 设置高度：使用控件的 sizeHint（自动适配内容）
        // qDebug() << "chat user wid sizeHint is" << con_user_wid->sizeHint();
        item->setSizeHint(con_user_wid->sizeHint());

        this->addItem(item); // 将 item 加入当前 QListWidget（假设 this 是 QListWidget 子类）
        this->setItemWidget(item, con_user_wid); // 将自定义控件绑定到 item 上（关键！）
    }

    // 更新已加载计数（供分页使用）
    UserMgr::GetInstance()->UpdateContactLoadedCount();

    // 创建QListWidgetItem，并设置自定义的widget
    for(int i = 0; i < 13; i++){
        int randomValue = QRandomGenerator::global()->bounded(100); // 生成0到99之间的随机整数
        int str_i = randomValue%strs.size();
        int head_i = randomValue%heads.size();
        int name_i = randomValue%names.size();

        auto *con_user_wid = new ConUserItem();
        con_user_wid->SetInfo(0,names[name_i], heads[head_i]);
        QListWidgetItem *item = new QListWidgetItem;
        //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
        item->setSizeHint(con_user_wid->sizeHint());
        this->addItem(item);
        this->setItemWidget(item, con_user_wid);
    }
}

bool ContactUserList::eventFilter(QObject *watched, QEvent *event)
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

        if (maxScrollValue - currentValue <= 0) {

            auto b_loaded = UserMgr::GetInstance()->IsLoadChatFin(); // 检查是否已全部加载
            if (b_loaded) {
                return true; // 已加载完，直接返回
            }

            if (_load_pending) { // 如果正在加载中，跳过本次
                return true;
            }

             _load_pending = true; // 标记为“加载中”，防止并发请求

            QTimer::singleShot(100, [this] { // 延迟100ms后执行回调
            _load_pending = false; // 清除加载标志
            QCoreApplication::quit(); // 退出应用（可能是测试场景？）
                 });

            // 滚动到底部，加载新的联系人
            qDebug()<<"load more contact user";
            //发送信号通知聊天界面加载更多聊天内容
            emit sig_loading_contact_user();
        }

        return true; // 停止事件传递
    }

    return QListWidget::eventFilter(watched, event);

}

void ContactUserList::slot_item_clicked(QListWidgetItem *item)
{
    QWidget *widget = this->itemWidget(item); // 获取自定义widget对象
    if(!widget){
        qDebug()<< "slot item clicked widget is nullptr";
        return;
    }

    // 对自定义widget进行操作， 将item 转化为基类ListItemBase
    ListItemBase *customItem = qobject_cast<ListItemBase*>(widget);
    if(!customItem){
        qDebug()<< "slot item clicked widget is nullptr";
        return;
    }

    auto itemType = customItem->GetItemType();
    if(itemType == ListItemType::INVALID_ITEM
        || itemType == ListItemType::GROUP_TIP_ITEM){
        qDebug()<< "slot invalid item clicked ";
        return;
    }

    if(itemType == ListItemType::APPLY_FRIEND_ITEM){

        // 创建对话框，提示用户

        qDebug() << "apply friend item clicked ";

        //跳转到好友申请界面
        emit sig_switch_apply_friend_page();
        return;
    }

    if(itemType == ListItemType::CONTACT_USER_ITEM){

           qDebug()<< "CONTACT_USER_ITEM ";
        auto con_item = qobject_cast<ConUserItem*>(customItem);
        auto user_info = con_item->GetInfo();
        //跳转到好友申请界面
        emit sig_switch_friend_info_page (user_info);
        return;
    }
}

void ContactUserList::slot_add_auth_firend(std::shared_ptr<AuthInfo> auth_info)
{
    qDebug() << "slot add auth friend";

    // 1. 检查是否已是好友（避免重复添加）
    bool isFriend = UserMgr::GetInstance()->CheckFriendById(auth_info->_uid);
    if (isFriend) {
        return;
    }

    // 2. 生成随机插入位置（0 ~ 99）
    int randomValue = QRandomGenerator::global()->bounded(100);  // [0, 99]

    // 3. 隐式类型转换警告：strs.size() 和 heads.size() 是 size_t（无符号），赋给 int 可能截断（若 > INT_MAX）
    int str_i = randomValue % strs.size();
    int head_i = randomValue % heads.size();
    // 4. 创建联系人 UI 项
    auto *con_user_wid = new ConUserItem();
    con_user_wid->SetInfo(auth_info);

    // 5. 创建标准 QListWidgetItem（可能是用于显示头像/名称的辅助项）
    QListWidgetItem* item = new QListWidgetItem();
    // item->setText("chat_user_wid sizeHint is " + QString::number(con_user_wid->sizeHint().width()));
    // 当前写法会触发编译错误（不能直接拼接 QString 和 int）
    item->setSizeHint(con_user_wid->sizeHint());
    qDebug() << "chat_user_wid sizeHint is " << con_user_wid->sizeHint();  // 调试用
    // 6. 设置项尺寸提示（影响布局）
    item->setSizeHint(con_user_wid->sizeHint());
    // 7. 获取当前 groupitem 的行数（即已有项数量）
    int index = this->row(_groupitem);
    this->insertItem(index + 1, item);
    this->setItemWidget(item, con_user_wid);
}

void ContactUserList::slot_auth_rsp(std::shared_ptr<AuthRsp> auth_rsp)
{
    qDebug() << "slot auth rsp called";
    bool isfriend = UserMgr::GetInstance()->CheckFriendById(auth_rsp->_uid);
    if(isfriend){
        return;
    }
    // 在 groupitem 之后插入新项
    int randomValue = QRandomGenerator::global()->bounded(100); // 生成0到99之间随机数
    int str_i = randomValue % strs.size();
    int head_i = randomValue % heads.size();

    auto *con_user_wid = new ConUserItem();
    con_user_wid->SetInfo(auth_rsp->_uid ,auth_rsp->_name, heads[head_i]);
    QListWidgetItem *item = new QListWidgetItem();
    //qDebug() << "chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
    item->setSizeHint(con_user_wid->sizeHint());

    // 获取 groupitem 的索引
    int index = this->row(_groupitem);
    this->insertItem(index + 1, item);
    this->setItemWidget(item, con_user_wid);
}