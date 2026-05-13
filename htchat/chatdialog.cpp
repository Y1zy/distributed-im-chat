#include "chatdialog.h"
#include "contactuserlist.h"
#include "ui_chatdialog.h"
#include "clickedbtn.h"
#include <QAction>
#include <QRandomGenerator>
#include <QObject>
#include <chatuserwid.h>
#include <loadingdlg.h>
#include <QMouseEvent>
#include "tcpmgr.h"
#include "usermgr.h"
#include "conuseritem.h"
ChatDialog::ChatDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ChatDialog),_mode(ChatUIMode::ChatMode), _state(ChatUIMode::ChatMode)
    ,_b_loading(false),_cur_chat_uid(0),_last_widget(nullptr)
{



    ui->setupUi(this);
    ui->add_btn->SetState("normal","hover","press");
    ui->search_edit->SetMaxLength(15);

    QAction *searchAction = new QAction(ui->search_edit);
    searchAction->setIcon(QIcon(":/res/search.png"));
    ui->search_edit->addAction(searchAction, QLineEdit::LeadingPosition);
    ui->search_edit->setPlaceholderText(QStringLiteral("搜索"));

    // 创建一个清除动作并设置图标
    QAction *clearAction = new QAction(ui->search_edit);
    clearAction->setIcon(QIcon(":/res/close_transparent.png"));
    // 初始时不显示清除图标
    // 将清除动作添加到LineEdit的末尾位置
    ui->search_edit->addAction(clearAction, QLineEdit::TrailingPosition);

    // 当需要显示清除图标时，更改为实际的清除图标
    connect(ui->search_edit, &QLineEdit::textChanged, [clearAction](const QString &text) {
        if (!text.isEmpty()) {
            clearAction->setIcon(QIcon(":/res/close_search.png"));
        } else {
            clearAction->setIcon(QIcon(":/res/close_transparent.png"));
        }
    });
    ui->search_edit->setStyleSheet("QLineEdit { color: black; }");
    // 连接清除动作的触发信号到槽函数，用于清除文本
    connect(clearAction, &QAction::triggered, [this, clearAction]() {
        ui->search_edit->clear();
        clearAction->setIcon(QIcon(":/res/close_transparent.png")); // 清除文本后，切换回透明图标
        ui->search_edit->clearFocus();
        //清除按钮被按下则不显示搜索框
        ShowSearch(false);
    });

    ui->search_edit->SetMaxLength(15);


    //连接加载信号和槽
    connect(ui->chat_user_list, &ChatUserList::sig_loading_chat_user, this,
            &ChatDialog::slot_loading_chat_user);
    //刷新头像信号和槽函数
    //connect(ui->user_info_page, &UserInfoPage::sig_reset_head, this, &ChatDialog::slot_reset_head);

    ShowSearch(false);
    addChatUserList();

    QPixmap pixmap(":/res/head_1.jpg");
    ui->side_head_lb->setPixmap(pixmap); // 将图片设置到QLabel上
    QPixmap scaledPixmap = pixmap.scaled( ui->side_head_lb->size(), Qt::KeepAspectRatio); // 将图片缩放到label的大小
    ui->side_head_lb->setPixmap(scaledPixmap); // 将缩放后的图片设置到QLabel上
    ui->side_head_lb->setScaledContents(true); // 设置QLabel自动缩放图片内容以适应大小

    ui->side_chat_lb->setProperty("state","normal");

    ui->side_chat_lb->SetState("normal","hover","pressed","selected_normal","selected_hover","selected_pressed");

    ui->side_contact_lb->SetState("normal","hover","pressed","selected_normal","selected_hover","selected_pressed");

    AddLBGroup(ui->side_chat_lb);
    AddLBGroup(ui->side_contact_lb);

    connect(ui->side_chat_lb, &StateWidget::clicked, this, &ChatDialog::slot_side_chat);
    connect(ui->side_contact_lb, &StateWidget::clicked, this, &ChatDialog::slot_side_contact);

    //链接搜索框输入变化
    connect(ui->search_edit, &QLineEdit::textChanged, this, &ChatDialog::slot_text_changed);
    this->installEventFilter(this);

    ui->side_chat_lb->SetSelected(true);

    ui->search_list->SetSearchEdit(ui->search_edit);

    //设置选中条目
    SetSelectChatItem();
    //更新聊天界面信息
    SetSelectChatPage();

    //连接申请添加好友信号
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_friend_apply, this, &ChatDialog::slot_apply_friend);


    //连接认证添加好友信号
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_add_auth_friend, this, &ChatDialog::slot_add_auth_friend);

    //链接自己认证回复信号
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_auth_rsp, this,
            &ChatDialog::slot_auth_rsp);

    //连接searchlist跳转聊天信号
    connect(ui->search_list, &SearchList::sig_jump_chat_item, this, &ChatDialog::slot_jump_chat_item);

    // 连接加载联系人的信号和槽函数
    connect(ui->con_user_list, &ContactUserList::sig_loading_contact_user,
            this, &ChatDialog::slot_loading_contact_user);
    //点击联系人item发出的信号
    connect(ui->con_user_list, &ContactUserList::sig_switch_friend_info_page,
            this, &ChatDialog::slot_friend_info_page);

    //连接联系人页面点击好友申请条目的信号
    connect(ui->con_user_list, &ContactUserList::sig_switch_apply_friend_page,
            this, &ChatDialog::slot_switch_apply_friend_page);

    //连接好友信息界面发送的点击事件
    connect(ui->friend_info_page, &FriendInfoPage::sig_jump_chat_item, this,
            &ChatDialog::slot_jump_chat_item_from_infopage);

    //设置中心部件为chatpage
    ui->stackedWidget->setCurrentWidget(ui->chat_page);

    //连接聊天列表点击信号
    connect(ui->chat_user_list, &QListWidget::itemClicked, this, &ChatDialog::slot_item_clicked);

   connect(ui->chat_page, &ChatPage::sig_append_send_chat_msg, this, &ChatDialog::slot_append_send_chat_msg);
   //链接对端消息通知
   connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_text_chat_msg, this, &ChatDialog::slot_text_chat_msg);



}

void ChatDialog::slot_friend_info_page(std::shared_ptr<UserInfo> user_info)
{
    qDebug() << "receive switch friend info page sig";
    _last_widget = ui->friend_info_page;
    ui->stackedWidget->setCurrentWidget(ui->friend_info_page);
    ui->friend_info_page->SetInfo(user_info);
}

void ChatDialog::slot_switch_apply_friend_page()
{
    qDebug() << "receive switch apply friend page sig";
    _last_widget = ui->friend_apply_page;
    ui->stackedWidget->setCurrentWidget(ui->friend_apply_page);
}

void ChatDialog::slot_jump_chat_item_from_infopage(std::shared_ptr<UserInfo> user_info)
{
    qDebug() << "slot jump chat item ";
    auto find_iter = _chat_items_added.find(user_info->_uid);
    if(find_iter != _chat_items_added.end()){
        qDebug() << "jump to chat item , uid is " << user_info->_uid;
        ui->chat_user_list->scrollToItem(find_iter.value());
        ui->side_chat_lb->SetSelected(true);
        SetSelectChatItem(user_info->_uid);
        //更新聊天界面信息
        SetSelectChatPage(user_info->_uid);
        slot_side_chat();
        return;
    }
    //如果没找到，则创建新的插入listwidget
    auto* chat_user_wid = new ChatUserWid();
    chat_user_wid->SetInfo(user_info);
    QListWidgetItem* item = new QListWidgetItem;

    item->setSizeHint(chat_user_wid->sizeHint());
    ui->chat_user_list->insertItem(0, item);
    ui->chat_user_list->setItemWidget(item, chat_user_wid);

    _chat_items_added.insert(user_info->_uid, item);

    ui->side_chat_lb->SetSelected(true);
    SetSelectChatItem(user_info->_uid);
    //更新聊天界面信息
    SetSelectChatPage(user_info->_uid);
    slot_side_chat();
}

void ChatDialog::slot_item_clicked(QListWidgetItem *item)
{
    QWidget *widget = ui->chat_user_list->itemWidget(item); // 获取自定义widget对象
    if(!widget){
        qDebug() << "slot item clicked widget is nullptr";
        return;
    }

    // 对自定义widget进行操作，将item转化为基类ListItemBase
    ListItemBase *customItem = qobject_cast<ListItemBase*>(widget);
    if(!customItem){
        qDebug() << "slot item clicked widget is nullptr";
        return;
    }

    auto itemType = customItem->GetItemType();
    if(itemType == ListItemType::INVALID_ITEM
        || itemType == ListItemType::GROUP_TIP_ITEM){
        qDebug() << "slot invalid item clicked ";
        return;
    }

    if(itemType == ListItemType::CHAT_USER_ITEM){
        // 创建对话框，提示用户
        qDebug() << "contact user item clicked ";

        auto chat_wid = qobject_cast<ChatUserWid*>(customItem);
        auto user_info = chat_wid->GetUserInfo();

        // 跳转到聊天界面
        ui->chat_page->SetUserInfo(user_info);
        _cur_chat_uid = user_info->_uid;

        return;
    }
}

void ChatDialog::slot_append_send_chat_msg(std::shared_ptr<TextChatData> msgdata)
{
    if (_cur_chat_uid == 0) {
        return;
    }

    auto find_iter = _chat_items_added.find(_cur_chat_uid);
    if (find_iter == _chat_items_added.end()) {
        return;
    }

    //转为widget
    QWidget* widget = ui->chat_user_list->itemWidget(find_iter.value());
    if (!widget) {
        return;
    }

    //判断转化为自定义的widget
    // 对自定义widget进行操作，将item 转化为基类ListItemBase
    ListItemBase* customItem = qobject_cast<ListItemBase*>(widget);

    if (!customItem) {
        qDebug() << "qobject_cast<ListItemBase*>(widget) is nullptr";
        return;
    }

    auto itemType = customItem->GetItemType();
    if (itemType == CHAT_USER_ITEM) {
        auto con_item = qobject_cast<ChatUserWid*>(customItem);
        if (!con_item) {
            return;
        }

        //设置信息
        auto user_info = con_item->GetUserInfo();
        user_info->_chat_msgs.push_back(msgdata);
        std::vector<std::shared_ptr<TextChatData>> msg_vec;
        msg_vec.push_back(msgdata);
        UserMgr::GetInstance()->AppendFriendChatMsg(_cur_chat_uid, msg_vec);
        return;
    }
}

void ChatDialog::slot_text_chat_msg(std::shared_ptr<TextChatMsg> msg)
{
    auto find_iter = _chat_items_added.find(msg->_from_uid);
    if (find_iter != _chat_items_added.end()) {
        qDebug() << "set chat item msg, uid is " << msg->_from_uid;
        QWidget *widget = ui->chat_user_list->itemWidget(find_iter.value());
        auto chat_wid = qobject_cast<ChatUserWid*>(widget);
        if (!chat_wid) {
            return;
        }
        chat_wid->updateLastMsg(msg->_chat_msgs);
        // 更新当前聊天页记录
        UpdateChatMsg(msg->_chat_msgs);
        UserMgr::GetInstance()->AppendFriendChatMsg(msg->_from_uid, msg->_chat_msgs);
        return;
    }

    // 如果没找到，则创建新的插入到 listwidget
    auto chat_user_wid = new ChatUserWid();  // 创建自定义 widget

    // 查询好友信息
    auto fi_ptr = UserMgr::GetInstance()->GetFriendById(msg->_from_uid);
    chat_user_wid->SetInfo(fi_ptr);

    QListWidgetItem* item = new QListWidgetItem(ui->chat_user_list);
    item->setSizeHint(chat_user_wid->sizeHint());

    // 更新最新消息（调用 widget 成员函数）
    chat_user_wid->updateLastMsg(msg->_chat_msgs);

    // 调用全局管理器记录消息
    UserMgr::GetInstance()->AppendFriendChatMsg(msg->_from_uid, msg->_chat_msgs);

    // 插入到列表
    ui->chat_user_list->setItemWidget(item, chat_user_wid);
    _chat_items_added.insert(msg->_from_uid, item);  // 缓存映射
}

ChatDialog::~ChatDialog()
{
    delete ui;
}


void ChatDialog::addChatUserList()
{
    // 先按照好友列表去加载聊天记录，等以后客户端实现聊天记录数据库之后再按照最后信息排序
    auto friend_list = UserMgr::GetInstance()->GetChatListPerPage(); // 获取当前页好友列表
    qDebug() << "addChatUserList friend_list size:" << friend_list.size();
    if (friend_list.empty() == false) { // 如果好友列表不为空
        for (auto& friend_ele : friend_list) { // 遍历每个好友元素
            auto find_iter = _chat_items_added.find(friend_ele->_uid); // 查找该好友是否已添加过聊天项
            if (find_iter != _chat_items_added.end()) { // 如果已存在（避免重复添加）
                continue;
            }

            // 创建 ChatUserWid 对象（自定义控件，用于显示单个好友的聊天条目）
            auto* chat_user_wid = new ChatUserWid();
            auto user_info = std::make_shared<UserInfo>(friend_ele); // 将好友数据转为 UserInfo 共享指针
            chat_user_wid->SetInfo(user_info); // 设置控件信息

            // 创建 QListWidgetItem（Qt 列表项）
            QListWidgetItem* item = new QListWidgetItem();

            // 设置高度：优先使用控件提示尺寸，否则固定值（可能需优化）
            // qDebug() << "chat_user_wid sizeHint is" << chat_user_wid->sizeHint();
            item->setSizeHint(chat_user_wid->sizeHint());

            // 将控件添加到列表项中
            ui->chat_user_list->insertItem(0, item);

            //ui->chat_user_list->addItem(0,item);
            ui->chat_user_list->setItemWidget(item, chat_user_wid); // 关键：把自定义控件绑定到列表项

            // 将该好友的 UID 和对应 widget 存入 map，便于快速查找和去重
            _chat_items_added.insert(friend_ele->_uid, item);

        }
    }

    // 更新已加载项目数（供分页使用）
    UserMgr::GetInstance()->UpdateChatLoadedCount();

    // 创建QListWidgetItem，并设置自定义的widget
    for(int i = 0; i < 5; i++){
        int randomValue = QRandomGenerator::global()->bounded(100); // 生成0到99之间的随机整数
        int str_i = randomValue%strs.size();
        int head_i = randomValue%heads.size();
        int name_i = randomValue%names.size();

        auto *chat_user_wid = new ChatUserWid();

        auto user_info = std::make_shared<UserInfo>(0,names[name_i], names[name_i],heads[head_i],0, strs[str_i]);


        chat_user_wid->SetInfo(user_info);
        QListWidgetItem *item = new QListWidgetItem;
        //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
        item->setSizeHint(chat_user_wid->sizeHint());
        ui->chat_user_list->addItem(item);
        ui->chat_user_list->setItemWidget(item, chat_user_wid);
    }
}

void ChatDialog::AddLBGroup(StateWidget *lb)
{
    _lb_list.push_back(lb);
}

void ChatDialog::ClearLabelState(StateWidget *lb)
{
    for(auto & ele: _lb_list){
        if(ele == lb){
            continue;
        }

        ele->ClearState();
    }
}

void ChatDialog::handleGlobalMousePress(QMouseEvent *event)
{
    // 实现点击位置的判断和处理逻辑
    // 先判断是否处于搜索模式，如果不处于搜索模式则直接返回
    if( _mode != ChatUIMode::SearchMode){
        return;
    }

    // 将鼠标点击位置转换为搜索列表坐标系中的位置
    QPoint posInSearchList = ui->search_list->mapFromGlobal(event->globalPos());
    // 判断点击位置是否在聊天列表的范围内
    if (!ui->search_list->rect().contains(posInSearchList)) {
        // 如果不在聊天列表内，清空输入框
        ui->search_edit->clear();
        ShowSearch(false);
    }
}

bool ChatDialog::eventFilter(QObject *watched, QEvent *event)
{
    if(event->type() == QEvent::MouseButtonPress){
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        handleGlobalMousePress(mouseEvent);
    }

    return QDialog::eventFilter(watched, event);
}

void ChatDialog::ShowSearch(bool bsearch)
{
    if(bsearch){
        ui->chat_user_list->hide();
        ui->con_user_list->hide();
        ui->search_list->show();
        _mode = ChatUIMode::SearchMode;
    }else if(_state == ChatUIMode::ChatMode){
        ui->chat_user_list->show();
        ui->con_user_list->hide();
        ui->search_list->hide();
        _mode = ChatUIMode::ChatMode;
    }else if(_state == ChatUIMode::ContactMode){
        ui->chat_user_list->hide();
        ui->search_list->hide();
        ui->con_user_list->show();
        _mode = ChatUIMode::ContactMode;
    }
}


void ChatDialog::slot_loading_chat_user()
{
    if(_b_loading){
        return;
    }

    _b_loading = true;
    LoadingDlg *loadingDialog = new LoadingDlg(this);
    loadingDialog->setModal(true);
    loadingDialog->show();
    qDebug() << "add new data to list.....";
    //addChatUserList();
    loadMoreChatUser();
    // 加载完成后关闭对话框
    loadingDialog->deleteLater();

    _b_loading = false;
}


void ChatDialog::slot_side_chat()
{
    qDebug() << "receive side chat clicked";
    ClearLabelState(ui->side_chat_lb);
    ui->stackedWidget->setCurrentWidget(ui->chat_page);
    _state = ChatUIMode::ChatMode;
    ShowSearch(false);
}

void ChatDialog::slot_side_contact()
{
    qDebug() << "receive side contact clicked";
    ClearLabelState(ui->side_contact_lb);
    // 设置
    ui->stackedWidget->setCurrentWidget(ui->friend_apply_page);
    _state = ChatUIMode::ContactMode;
    ShowSearch(false);
}



void ChatDialog::slot_text_changed(const QString &str)
{
    //qDebug() << "receive slot text changed str is " << str;
    if (!str.isEmpty()) {
        ShowSearch(true);
    }
}

void ChatDialog::slot_loading_contact_user()
{
    qDebug() << "Slot loading contact user"; // 打印日志，便于调试

    if (_b_loading) { // 如果当前正在加载中，直接返回，避免重复触发
        return;
    }

    _b_loading = true; // 标记为“加载中”，防止并发请求

    LoadingDlg* loadingDialog = new LoadingDlg(this); // 创建加载对话框（设置父级为当前窗口）
    loadingDialog->setModal(true); // 设置为模态对话框（阻塞其他操作）
    loadingDialog->show(); // 显示对话框

    qDebug() << "add new data to list....."; // 提示即将添加新数据

    loadMoreConUser(); // 调用实际加载更多联系人的函数

    // 加载完成后关闭对话框（延迟删除，避免崩溃）
    loadingDialog->deleteLater();

    _b_loading = false; // 清除加载标志，允许下次触发
}

void ChatDialog::slot_apply_friend(std::shared_ptr<AddFriendApply> apply)
{
    qDebug() << "receive apply friend slot, applyuid is " << apply->_from_uid << " name is "
             << apply->_name << " desc is " << apply->_desc;

    bool b_already = UserMgr::GetInstance()->AlreadyApply(apply->_from_uid);
    if (b_already) {
        return;
    }

    UserMgr::GetInstance()->AddApplyList(std::make_shared<ApplyInfo>(apply));
    ui->side_contact_lb->ShowRedPoint(true);
    ui->con_user_list->ShowRedPoint(true);
    ui->friend_apply_page->AddNewApply(apply);
}


void ChatDialog::slot_add_auth_friend(std::shared_ptr<AuthInfo> auth_info) {
    qDebug() << "receive slot_add_auth__friend uid is " << auth_info->_uid
             << " name is " << auth_info->_name << " nick is " << auth_info->_nick;

    //判断如果已经是好友则跳过
    auto bfriend = UserMgr::GetInstance()->CheckFriendById(auth_info->_uid);
    if(bfriend){
        qDebug() << "已经是好友，跳过添加";
        return;
    }

    UserMgr::GetInstance()->AddFriend(auth_info);

    int randomValue = QRandomGenerator::global()->bounded(100); // 生成0到99之间的随机整数
    int str_i = randomValue % strs.size();
    int head_i = randomValue % heads.size();
    int name_i = randomValue % names.size();

    auto* chat_user_wid = new ChatUserWid();
    auto user_info = std::make_shared<UserInfo>(auth_info);
    chat_user_wid->SetInfo(user_info);
    QListWidgetItem* item = new QListWidgetItem;
    //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
    item->setSizeHint(chat_user_wid->sizeHint());
    ui->chat_user_list->insertItem(0, item);
    ui->chat_user_list->setItemWidget(item, chat_user_wid);
    _chat_items_added.insert(auth_info->_uid, item);

    qDebug() << "✅ 已添加到聊天列表";
    qDebug() << "========================================";
}

void ChatDialog::slot_auth_rsp(std::shared_ptr<AuthRsp> auth_rsp)
{
    qDebug() << "========== slot_auth_rsp 被调用 ==========";
    qDebug() << "好友 UID:" << auth_rsp->_uid;
    qDebug() << "receive slot_auth_rsp uid is " << auth_rsp->_uid
             << " name is " << auth_rsp->_name << " nick is " << auth_rsp->_nick;

    //判断如果已经是好友则跳过
    auto bfriend = UserMgr::GetInstance()->CheckFriendById(auth_rsp->_uid);
    if(bfriend){
        return;
    }

    UserMgr::GetInstance()->AddFriend(auth_rsp);
    int randomValue = QRandomGenerator::global()->bounded(100); // 生成0到99之间的随机整数
    int str_i = randomValue % strs.size();
    int head_i = randomValue % heads.size();
    int name_i = randomValue % names.size();

    auto* chat_user_wid = new ChatUserWid();
    auto user_info = std::make_shared<UserInfo>(auth_rsp);
    chat_user_wid->SetInfo(user_info);
    QListWidgetItem* item = new QListWidgetItem;
    //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
    item->setSizeHint(chat_user_wid->sizeHint());
    ui->chat_user_list->insertItem(0, item);
    ui->chat_user_list->setItemWidget(item, chat_user_wid);
    _chat_items_added.insert(auth_rsp->_uid, item);
}

void ChatDialog::slot_jump_chat_item(std::shared_ptr<SearchInfo> si)
{
    qDebug() << "slot jump chat item";

    // 查找目标 UID 对应的聊天项（chat_items_added 应为 QMap<qint64, QListWidgetItem*> 或类似结构）
    auto find_iter = _chat_items_added.find(si->_uid);  // si 为当前目标会话指针（如 SessionInfo*）
    if (find_iter != _chat_items_added.end()) {
        qDebug() << "jump to chat item, uid is " << si->_uid;
        // 滚动侧边联系人列表到对应项
        ui->chat_user_list->scrollToItem(find_iter.value());
        ui->side_chat_lb->SetSelected(true);

        // 更新内部选中状态
        SetSelectChatItem(si->_uid);
        SetSelectChatPage(si->_uid);
        slot_side_chat();
        return;
    }
    // 若未找到对应项，可补充日志或错误处理（当前未实现）
    qDebug() << "Warning: chat item with uid" << si->_uid << "not found in chat_items_added.";

    // 【注释】如果没找到对应 UID，则创建新的聊天项插入列表
    auto* chat_user_wid = new ChatUserWid();  // 创建自定义聊天项控件对象
    auto user_info = std::make_shared<UserInfo>(si);  // 从 si 构造共享的用户信息指针
    chat_user_wid->SetInfo(user_info);  // 设置控件显示的用户信息

    // 创建 QListWidgetItem 作为容器
    QListWidgetItem* item = new QListWidgetItem();
    item->setSizeHint(chat_user_wid->sizeHint());  // 设置 item 高度为控件偏好大小

    // 将自定义控件嵌入到 listWidget 的该项中
    ui->chat_user_list->insertItem(0, item);           // 插入到列表顶部（或指定位置）
    ui->chat_user_list->setItemWidget(item, chat_user_wid);  // 绑定自定义控件到 item

    // 记录已添加的聊天项（key: uid, value: QListWidgetItem*）
    _chat_items_added.insert(si->_uid, item);

    // 高亮当前选中的聊天标签（侧边栏）
    ui->side_chat_lb->SetSelected(true);

    // 更新内部选中状态（业务逻辑层）
    SetSelectChatItem(si->_uid);


    SetSelectChatPage(si->_uid);
    slot_side_chat();

}


void ChatDialog::SetSelectChatPage(int uid )
{
    if (ui->chat_user_list->count() <= 0) {
        return;
    }

    if (uid == 0) {
        auto item = ui->chat_user_list->item(0);
        //转为widget
        QWidget* widget = ui->chat_user_list->itemWidget(item);
        if (!widget) {
            return;
        }

        auto con_item = qobject_cast<ChatUserWid*>(widget);
        if (!con_item) {
            return;
        }

        //设置信息
        auto chat_data = con_item->GetUserInfo();
        ui->chat_page->SetUserInfo(chat_data);
        return;
    }

    auto find_iter = _chat_items_added.find(uid);
    if (find_iter == _chat_items_added.end()) {
        return;
    }

    //转为widget
    QWidget* widget = ui->chat_user_list->itemWidget(find_iter.value());
    if (!widget) {
        return;
    }

    //判断转化为自定义的widget
    // 对自定义widget进行操作， 将item 转化为基类ListItemBase
    ListItemBase* customItem = qobject_cast<ListItemBase*>(widget);
    if (!customItem) {
        qDebug() << "qobject_cast<ListItemBase*>(widget) is nullptr";
        return;
    }

    auto itemType = customItem->GetItemType();
    if (itemType == CHAT_USER_ITEM) {
        auto con_item = qobject_cast<ChatUserWid*>(customItem);
        if (!con_item) {
            return;
        }

        //设置信息
        auto user_info = con_item->GetUserInfo();
        ui->chat_page->SetUserInfo(user_info);

        return;
    }

}

void ChatDialog::loadMoreChatUser()
{
    auto friend_list = UserMgr::GetInstance()->GetChatListPerPage(); // 获取当前页好友列表
    if (friend_list.empty() == false) { // 如果列表不为空
        for (auto& friend_ele : friend_list) { // 遍历每个好友元素
            auto find_iter = _chat_items_added.find(friend_ele->_uid); // 查找该好友是否已添加过
            if (find_iter != _chat_items_added.end()) { // 如果已存在 → 跳过
                continue;
            }

            // 创建自定义控件：显示单个好友的聊天条目
            auto* chat_user_wid = new ChatUserWid();
            auto user_info = std::make_shared<UserInfo>(friend_ele); // 封装用户信息
            chat_user_wid->SetInfo(user_info); // 设置控件内容

            // 创建 QListWidgetItem（Qt 列表项容器）
            QListWidgetItem* item = new QListWidgetItem();

            // 设置高度：使用控件的 sizeHint（自动适配内容）
            // qDebug() << "chat_user_wid sizeHint is" << chat_user_wid->sizeHint();
            item->setSizeHint(chat_user_wid->sizeHint());

            // 将 item 加入列表
            ui->chat_user_list->addItem(item);
            // 将自定义控件绑定到 item 上（关键！）
            ui->chat_user_list->setItemWidget(item, chat_user_wid);

            // 记录已添加的好友 UID 和对应 widget，防止重复
            _chat_items_added.insert(friend_ele->_uid, item);
        }
    }

    // 更新已加载计数（供分页使用）
    UserMgr::GetInstance()->UpdateChatLoadedCount();
}

void ChatDialog::loadMoreConUser()
{
    auto friend_list = UserMgr::GetInstance()->GetConListPerPage(); // 获取当前页联系人列表
    if (friend_list.empty() == false) { // 如果列表不为空
        for (auto& friend_ele : friend_list) { // 遍历每个联系人元素
            // 创建自定义控件：显示单个联系人的信息
            auto* chat_user_wid = new ConUserItem();
            chat_user_wid->SetInfo(friend_ele->_uid, friend_ele->_name, friend_ele->_icon); // 设置 UID、名称、头像

            // 创建 QListWidgetItem（Qt 列表项容器）
            QListWidgetItem* item = new QListWidgetItem();

            // 设置高度：使用控件的 sizeHint（自动适配内容）
            // qDebug() << "chat_user_wid sizeHint is" << chat_user_wid->sizeHint();
            item->setSizeHint(chat_user_wid->sizeHint());

            // 将 item 加入列表
            ui->con_user_list->addItem(item);
            // 将自定义控件绑定到 item 上（关键！）
            ui->con_user_list->setItemWidget(item, chat_user_wid);
        }
    }

    // 更新已加载计数（供分页使用）
    UserMgr::GetInstance()->UpdateContactLoadedCount();
}


void ChatDialog::SetSelectChatItem(int uid)
{
    // 【前提】如果列表为空，直接返回（避免后续操作崩溃）
    if (ui->chat_user_list->count() < 0) {  // ⚠️ 注意：这里逻辑有误！见下方分析
        return;
    }

    // 【情况1】如果 uid == 0，表示未指定目标，则默认选中第一个聊天项
    if (uid == 0) {
        ui->chat_user_list->setCurrentRow(0);  // 设置当前行为第0行（即第一项）

        QListWidgetItem* firstItem = ui->chat_user_list->item(0);  // 获取第一个 item
        if (!firstItem) {  // 如果第一个 item 不存在（比如列表刚被清空），提前退出
            return;
        }

        // 【关键步骤】从 QListWidgetItem 中提取其绑定的自定义控件 ChatUserWid
        QWidget* widget = ui->chat_user_list->itemWidget(firstItem);
        if (!widget) {  // 如果没有绑定控件（异常状态），退出
            return;
        }

        // 【类型转换】将 QWidget* 安全转换为 ChatUserWid*（需确保运行时类型正确）
        auto con_item = qobject_cast<ChatUserWid*>(widget);
        if (!con_item) {  // 如果转换失败（不是 ChatUserWid 类型），退出
            return;
        }

        // 【最终目的】获取该聊天项关联的用户信息中的 UID
        _cur_chat_uid = con_item->GetUserInfo()->_uid;  // 假设 GetUserInfo() 返回 std::shared_ptr<UserInfo>
        return;
    }

    // 【步骤1】在 chat_items_added 映射表中查找指定 uid 对应的 QListWidgetItem*
    auto find_iter = _chat_items_added.find(uid);  // 使用 QMap::find() 或 QHash::find()

    // 【步骤2】如果没找到该 uid（即新用户未初始化过），则执行降级处理
    if (find_iter == _chat_items_added.end()) {
        qDebug() << "uid" << uid << "not found, set current row 0";  // 输出调试日志
        ui->chat_user_list->setCurrentRow(0);  // 默认选中列表第一行（避免崩溃）
        return;  // 提前退出，不再执行后续操作
    }

    // 【步骤3】如果找到了，则根据找到的迭代器获取对应的 QListWidgetItem*
    ui->chat_user_list->setCurrentItem(find_iter.value());  // 设置当前选中的 item

    // 【步骤4】更新全局变量 _cur_chat_uid，记录当前正在聊天的用户 UID
    _cur_chat_uid = uid;
}




void ChatDialog::UpdateChatMsg(std::vector<std::shared_ptr<TextChatData> > msgdata)
{
    for (auto &msg : msgdata) {
        if (msg->_from_uid != _cur_chat_uid) {
            break;
        }
        ui->chat_page->AppendChatMsg(msg);
    }
}

