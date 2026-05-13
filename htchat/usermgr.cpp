#include "usermgr.h"
// usermgr.cpp 顶部应该包含
#include "global.h"
#include "usermgr.h"
#include <QDebug>
UserMgr::~UserMgr()
{

}

// void UserMgr::SetName(QString name)
// {
//     _name = name;
// }

// void UserMgr::SetUid(int uid)
// {
//     _uid = uid;
// }

void UserMgr::SetToken(QString token)
{
    _token = token;
}

int UserMgr::GetUid()
{
    //return _uid;
    return _user_info->_uid;
}

QString UserMgr::GetName()
{
   // return _name;
    return _user_info->_name;
}

std::vector<std::shared_ptr<ApplyInfo> > UserMgr::GetApplyList()
{
    return _apply_list;
}

bool UserMgr::AlreadyApply(int uid)
{
    for(auto& apply : _apply_list) {
        if(apply->_uid == uid) {
            return true;
        }
    }
    return false;
}


void UserMgr::AddApplyList(std::shared_ptr<ApplyInfo> app)
{
   // std::lock_guard<std::mutex> lock(_mtx);
    _apply_list.push_back(app);
}

void UserMgr::SetUserInfo(std::shared_ptr<UserInfo> user_info)
{
    _user_info = user_info;
}

void UserMgr::AppendFriendList(QJsonArray array) {

    qDebug() << "========== AppendFriendList ==========";
    qDebug() << "AppendFriendList array size:" << array.size();



    // 遍历 QJsonArray 并输出每个元素
    for (const QJsonValue& value : array) {
        qDebug() << "friend value:" << value;
        auto name = value["name"].toString();
        auto desc = value["desc"].toString();
        auto icon = value["icon"].toString();
        auto nick = value["nick"].toString();
        auto sex = value["sex"].toInt();
        auto uid = value["uid"].toInt();
        auto back = value["back"].toString();

        auto info = std::make_shared<FriendInfo>(uid, name,
                                               nick, icon, sex, desc, back);
        //std::lock_guard<std::mutex> lock(_mtx);
        _friend_list.push_back(info);
        _friend_map.insert(uid, info);

         qDebug() << "append friend uid:" << uid << "name:" << name;
    }
    qDebug() << "after append _friend_list size:" << _friend_list.size();
}


void UserMgr::AppendApplyList(QJsonArray array)
{
    for (const QJsonValue& value : array) {
        auto name = value["name"].toString();
        auto desc = value["desc"].toString();
        auto icon = value["icon"].toString();
        auto nick = value["nick"].toString();
        auto sex = value["sex"].toInt();
        auto uid = value["uid"].toInt();
        auto status = value["status"].toInt();

        auto info = std::make_shared<ApplyInfo>(uid, name, desc, icon, nick, sex, status);
        _apply_list.push_back(info);
    }
    qDebug() << "after AppendFriendList _friend_list size:" << _friend_list.size();
    qDebug() << "after AppendFriendList _friend_map size:" << _friend_map.size();
}

std::vector<std::shared_ptr<FriendInfo> > UserMgr::GetChatListPerPage()
{
    qDebug() << "========== GetChatListPerPage ==========";
    qDebug() << "GetChatListPerPage _chat_loaded:" << _chat_loaded;
    qDebug() << "GetChatListPerPage _friend_list size:" << _friend_list.size();
    // 1. 定义一个临时 vector，用于存放当前页的数据
    // 类型：存储 FriendInfo 智能指针的向量
    std::vector<std::shared_ptr<FriendInfo>> friend_list;
    // 2. 计算当前页的起始位置 (begin)
    // _chat_loaded: 已经加载过的记录数
    // CHAT_COUNT_PER_PAGE: 每页显示多少条
    int begin = _chat_loaded;

    // 3. 计算当前页的结束位置 (end)
    int end = begin + CHAT_COUNT_PER_PAGE;
    qDebug() << "GetChatListPerPage begin:" << begin << "end:" << end;

    // 4. 【边界检查 A】如果起始位置已经超过总长度，说明没有数据了，直接返回空列表
    if (begin >= _friend_list.size()) {
        return friend_list; // 此时 friend_list 是空的
    }

    // 5. 【边界检查 B】如果结束位置超过了总长度，说明这是最后一页（数据不足一页）
    // 这里逻辑有点小问题：它直接把剩余所有数据都取出来作为一页
    if (end > _friend_list.size()) {
        // 创建一个新 vector，包含从 [begin] 到 [_friend_list.end()] 的所有元素
        // 注意：这里重新赋值给了局部变量 friend_list
        friend_list = std::vector<std::shared_ptr<FriendInfo>>(_friend_list.begin() + begin, _friend_list.end());
        qDebug() << "GetChatListPerPage return tail size:" << friend_list.size();
        return friend_list;
    }

    // 6. 【正常情况】如果结束位置在范围内，截取标准的 [begin, end) 区间
    friend_list = std::vector<std::shared_ptr<FriendInfo>>(_friend_list.begin() + begin, _friend_list.begin() + end);
    qDebug() << "GetChatListPerPage return page size:" << friend_list.size();

    // 7. 返回截取后的结果
    return friend_list;
}

bool UserMgr::IsLoadChatFin()
{
    if (_chat_loaded >= _friend_list.size()) {
        return true;
    }
    return false;
}

void UserMgr::UpdateChatLoadedCount()
{
        int begin = _chat_loaded;
        int end = begin + CHAT_COUNT_PER_PAGE;

        if (begin >= _friend_list.size()) {
            return;
        }

        if (end > _friend_list.size()) {
            _chat_loaded = _friend_list.size();
            return ;
        }

        _chat_loaded = end;

}

std::vector<std::shared_ptr<FriendInfo> > UserMgr::GetConListPerPage()
{
    std::vector<std::shared_ptr<FriendInfo>> friend_list;
    int begin = _contact_loaded;
    int end = begin + CHAT_COUNT_PER_PAGE;

    if (begin >= _friend_list.size()) {
        return friend_list;
    }

    if (end > _friend_list.size()) {
        friend_list = std::vector<std::shared_ptr<FriendInfo>>(_friend_list.begin() + begin, _friend_list.end());
        return friend_list;
    }

    friend_list = std::vector<std::shared_ptr<FriendInfo>>(_friend_list.begin() + begin, _friend_list.begin() + end);
    return friend_list;
}

void UserMgr::UpdateContactLoadedCount()
{
    int begin = _contact_loaded;
    int end = begin + CHAT_COUNT_PER_PAGE;

    if (begin >= _friend_list.size()) {
        return;
    }

    if (end > _friend_list.size()) {
        _contact_loaded = _friend_list.size();
        return;
    }

    _contact_loaded = end;
}

bool UserMgr::IsLoadConFin()
{
    if (_contact_loaded >= _friend_list.size()) {
        return true;
    }
    return false;
}





bool UserMgr::CheckFriendById(int uid)
{
    auto iter = _friend_map.find(uid);
    if (iter == _friend_map.end()) {
        return false;  // 未找到该 uid，不是好友
    }
    return true;       // 找到，是好友
}

void UserMgr::AddFriend(std::shared_ptr<AuthRsp> auth_rsp)
{
    auto friend_info = std::make_shared<FriendInfo>(auth_rsp);
    qDebug() << "========== AddFriend AuthRsp ==========";
    qDebug() << "AddFriend uid:" << friend_info->_uid << "name:" << friend_info->_name;
    if (!_friend_map.contains(friend_info->_uid)) {
        _friend_list.push_back(friend_info);
    }
    _friend_map[friend_info->_uid] = friend_info;
    qDebug() << "after AddFriend _friend_list size:" << _friend_list.size();
    qDebug() << "after AddFriend _friend_map size:" << _friend_map.size();
}

void UserMgr::AddFriend(std::shared_ptr<AuthInfo> auth_info)
{
    auto friend_info = std::make_shared<FriendInfo>(auth_info);
    qDebug() << "========== AddFriend AuthInfo ==========";
    qDebug() << "AddFriend uid:" << friend_info->_uid << "name:" << friend_info->_name;
    if (!_friend_map.contains(friend_info->_uid)) {
        _friend_list.push_back(friend_info);
    }
    _friend_map[friend_info->_uid] = friend_info;
    qDebug() << "after AddFriend _friend_list size:" << _friend_list.size();
    qDebug() << "after AddFriend _friend_map size:" << _friend_map.size();
}

std::shared_ptr<FriendInfo> UserMgr::GetFriendById(int uid)
{
    auto find_it = _friend_map.find(uid);
    if (find_it == _friend_map.end()) {
        return nullptr;  // ✅ 正确处理未找到
    }
    return *find_it;
}

void UserMgr::AppendFriendChatMsg(int friend_id, std::vector<std::shared_ptr<TextChatData> > msgs)
{
    auto find_iter = _friend_map.find(friend_id);
    if (find_iter == _friend_map.end()) {
        qDebug() << "append friend uid " << friend_id << " not found";
        return;
    }

    find_iter.value()->AppendChatMsgs(msgs);
}

std::shared_ptr<UserInfo> UserMgr::GetUserInfo()
{
    return _user_info;
}


UserMgr::UserMgr() : _user_info(nullptr), _chat_loaded(0), _contact_loaded(0)
{

}
