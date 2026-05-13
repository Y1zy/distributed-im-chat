#include "tcpmgr.h"
#include <QAbstractSocket>
#include <QJsonDocument>
#include "usermgr.h"
TcpMgr::TcpMgr():_host(""),_port(0),_b_recv_pending(false),_message_id(0),_message_len(0)
{
    // 连接信号槽
    QObject::connect(&_socket, &QTcpSocket::connected, [&]() {
        qDebug() << "=== [信号] QTcpSocket::connected ===";
        qDebug() << "Socket状态:" << _socket.state();
        qDebug() << "本地地址:" << _socket.localAddress() << _socket.localPort();
        qDebug() << "对端地址:" << _socket.peerAddress() << _socket.peerPort();
        emit sig_con_success(true);
    });

    QObject::connect(&_socket, &QTcpSocket::readyRead, [&]() {
        qDebug() << "=== [信号] readyRead - 收到服务器数据 ===";

        // 读取所有数据并追加到缓冲区
        QByteArray receivedData = _socket.readAll();
        qDebug() << "收到原始数据(hex):" << receivedData.toHex();
        qDebug() << "收到原始数据(str):" << receivedData;

        _buffer.append(receivedData);

        QDataStream stream(&_buffer, QIODevice::ReadOnly);
        stream.setByteOrder(QDataStream::BigEndian);

        forever {
            //先解析头部
            if(!_b_recv_pending){
                // 检查缓冲区中的数据是否足够解析出一个消息头（消息ID + 消息长度）
                if (_buffer.size() < static_cast<int>(sizeof(quint16) * 2)) {
                    return;
                }

                // 预读取消息ID和消息长度，但不从缓冲区中移除
                stream >> _message_id >> _message_len;

                qDebug() << "解析头部 - Message ID:" << _message_id << ", Length:" << _message_len;

                //将buffer 中的前四个字节移除
                _buffer = _buffer.mid(sizeof(quint16) * 2);
            }

            //buffer剩余长度是否满足消息体长度，不满足则退出继续等待接受
            if(_buffer.size() < _message_len){
                _b_recv_pending = true;
                return;
            }

            _b_recv_pending = false;
            // 读取消息体
            QByteArray messageBody = _buffer.mid(0, _message_len);
            qDebug() << "receive body msg is " << messageBody;

            _buffer = _buffer.mid(_message_len);

            // ✅ 添加消息处理调用
            handleMsg(static_cast<ReqId>(_message_id), _message_len, messageBody);
        }
    });

    QObject::connect(&_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::errorOccurred),
                     [&](QAbstractSocket::SocketError socketError) {
                         qDebug() << "!!! [信号] errorOccurred:" << socketError;
                         qDebug() << "!!! 错误描述:" << _socket.errorString();
                         Q_UNUSED(socketError);
                     });

    // 处理连接断开
    QObject::connect(&_socket, &QTcpSocket::disconnected, [&]() {
        qDebug() << "!!! [信号] QTcpSocket::disconnected !!!";
    });


    QObject::connect(this, &TcpMgr::sig_send_data, this, &TcpMgr::slot_send_data);
    initHandlers();
}

TcpMgr::~TcpMgr()
{
}

void TcpMgr::initHandlers()
{
    _handlers.insert(ID_CHAT_LOGIN_RSP, [this](ReqId id, int len, QByteArray data){
        Q_UNUSED(len);
        qDebug() << "=== 处理 ID_CHAT_LOGIN_RSP 响应 ===";
        qDebug() << "handle id is " << id << " data is " << data;

        // QByteArray转换为QJsonDocument
        QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

        // 检查转换是否成功
        if(jsonDoc.isNull()){
            qDebug() << "Failed to create QJsonDocument.";
            return;
        }

        QJsonObject jsonObj = jsonDoc.object();

        if(!jsonObj.contains("error")){
            int err = ErrorCodes::ERR_JSON;
            qDebug() << "Login Failed, err is Json Parse Err" << err ;
            emit sig_login_failed(err);
            return;
        }

        int err = jsonObj["error"].toInt();
        if(err != ErrorCodes::SUCCESS){
            qDebug() << "Login Failed, err is " << err ;
            emit sig_login_failed(err);
            return;
        }
        // UserMgr::GetInstance()->SetUid(jsonObj["uid"].toInt());
        // UserMgr::GetInstance()->SetName(jsonObj["name"].toString());
        // UserMgr::GetInstance()->SetToken(jsonObj["token"].toString());

        auto uid = jsonObj["uid"].toInt();
        auto name = jsonObj["name"].toString();
        auto nick = jsonObj["nick"].toString();
        auto icon = jsonObj["icon"].toString();
        auto sex = jsonObj["sex"].toInt();
        qDebug() << "登录成功！切换到聊天界面";
        auto user_info = std::make_shared<UserInfo>(uid, name, nick, icon, sex);
        UserMgr::GetInstance()->SetUserInfo(user_info);
        UserMgr::GetInstance()->SetToken(jsonObj["token"].toString());

        if (jsonObj.contains("apply_list")) {
            UserMgr::GetInstance()->AppendApplyList(jsonObj["apply_list"].toArray());
        }

        qDebug() << "login rsp json:" << jsonObj;

        if (jsonObj.contains("friend_list")) {
            auto arr = jsonObj["friend_list"].toArray();
            qDebug() << "friend_list size:" << arr.size();
            qDebug() << "friend_list:" << arr;
        } else {
            qDebug() << "login rsp has no friend_list";
        }

        // 【前提】检查当前 JSON 对象中是否包含 "friend_list" 键
        if (jsonObj.contains("friend_list")) {
            // 【执行】获取该键对应的数组值，并传递给 UserMgr 的单例方法 AppendFriendList()
            UserMgr::GetInstance()->AppendFriendList(jsonObj["friend_list"].toArray());
        }

        emit sig_switch_chatdlg();
    });

    _handlers.insert(ID_SEARCH_USER_RSP, [this](ReqId id, int len, QByteArray data){
        Q_UNUSED(len);
        qDebug() << "=== 处理 ID_SEARCH_USER_RSP 响应 ===";
        qDebug() << "handle id is " << id << " data is " << data;

        // QByteArray转换为QJsonDocument
        QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

        // 检查转换是否成功
        if(jsonDoc.isNull()){
            qDebug() << "Failed to create QJsonDocument.";
            return;
        }

        QJsonObject jsonObj = jsonDoc.object();

        if(!jsonObj.contains("error")){
            int err = ErrorCodes::ERR_JSON;
            qDebug() << "ID_SEARCH_USER_RSP Failed, err is Json Parse Err" << err ;
            emit sig_user_search(nullptr);
            return;
        }

        int err = jsonObj["error"].toInt();
        if(err != ErrorCodes::SUCCESS){
            qDebug() << "ID_SEARCH_USER_RSP Failed, err is " << err ;
            emit sig_user_search(nullptr);
            return;
        }
        qDebug() << "uid 类型 isString:" << jsonObj["uid"].isString();
        qDebug() << "uid 类型 isDouble:" << jsonObj["uid"].isDouble();
        qDebug() << "uid 原始值:" << jsonObj["uid"];
        auto search_info = std::make_shared<SearchInfo>(
            jsonObj["uid"].toInt(),
            jsonObj["name"].toString(),
            jsonObj["nick"].toString(),
            jsonObj["desc"].toString(),
            jsonObj["sex"].toInt()
            // jsonObj["icon"].toString()
            );
        emit sig_user_search(search_info);
    });


    _handlers.insert(ID_ADD_FRIEND_RSP, [this](ReqId id, int len, QByteArray data){
        Q_UNUSED(len);
        qDebug() << "=== 处理 ID_ADD_FRIEND_RSP 响应 ===";
        qDebug() << "handle id is " << id << " data is " << data;

        // QByteArray转换为QJsonDocument
        QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

        // 检查转换是否成功
        if(jsonDoc.isNull()){
            qDebug() << "ID_ADD_FRIEND_RSP Failed to create QJsonDocument.";
            return;
        }

        QJsonObject jsonObj = jsonDoc.object();

        if(!jsonObj.contains("error")){
            int err = ErrorCodes::ERR_JSON;
            qDebug() << "ID_ADD_FRIEND_RSP Failed, err is Json Parse Err" << err ;
            // emit sig_login_failed(err);
            return;
        }

        int err = jsonObj["error"].toInt();
        if(err != ErrorCodes::SUCCESS){
            qDebug() << "ID_ADD_FRIEND_RSP Failed, err is " << err ;
            // emit sig_login_failed(err);
            return;
        }
        qDebug() << "ADD FRIEND REQ SUCCESS" ;
    });



    _handlers.insert(ID_NOTIFY_ADD_FRIEND_REQ, [this](ReqId id, int len, QByteArray data){
        Q_UNUSED(len);
        qDebug() << "=== 处理 ID_NOTIFY_ADD_FRIEND_REQ 响应 ===";
        qDebug() << "handle id is " << id << " data is " << data;

        // QByteArray转换为QJsonDocument
        QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

        // 检查转换是否成功
        if(jsonDoc.isNull()){
            qDebug() << "Failed to create QJsonDocument.";
            return;
        }

        QJsonObject jsonObj = jsonDoc.object();

        if(!jsonObj.contains("error")){
            int err = ErrorCodes::ERR_JSON;
            qDebug() << "ID_NOTIFY_ADD_FRIEND_REQ Failed, err is Json Parse Err" << err ;
            return;
        }

        int err = jsonObj["error"].toInt();
        if(err != ErrorCodes::SUCCESS){
            qDebug() << "ID_NOTIFY_ADD_FRIEND_REQ Failed, err is " << err ;
            return;
        }

        int from_uid = jsonObj["applyuid"].toInt();
        QString name = jsonObj["name"].toString();
        QString desc = jsonObj["desc"].toString();
        QString icon = jsonObj["icon"].toString();
        QString nick = jsonObj["nick"].toString();
        int sex = jsonObj["sex"].toInt();

        auto apply_info = std::make_shared<AddFriendApply>(from_uid, name, desc, icon, nick, sex);
        emit sig_friend_apply(apply_info);
        qDebug() << "ID_NOTIFY_ADD_FRIEND_REQ Success " ;
    });


        _handlers.insert(ID_NOTIFY_AUTH_FRIEND_REQ, [this](ReqId id, int len, QByteArray data){
            Q_UNUSED(len);
            qDebug() << "=== 处理 ID_NOTIFY_AUTH_FRIEND_REQ 响应 ===";
            qDebug() << "handle id is " << id << " data is " << data;

            // QByteArray转换为QJsonDocument
            QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

            // 检查转换是否成功
            if(jsonDoc.isNull()){
                qDebug() << "Failed to create QJsonDocument.";
                return;
            }

            QJsonObject jsonObj = jsonDoc.object();

            if(!jsonObj.contains("error")){
                int err = ErrorCodes::ERR_JSON;
                qDebug() << "ID_NOTIFY_AUTH_FRIEND_REQ Failed, err is Json Parse Err" << err ;
                return;
            }

            int err = jsonObj["error"].toInt();
            if(err != ErrorCodes::SUCCESS){
                qDebug() << "ID_NOTIFY_AUTH_FRIEND_REQ Failed, err is " << err ;
                return;
            }

            int from_uid = jsonObj["fromuid"].toInt();
            QString name = jsonObj["name"].toString();
            QString desc = jsonObj["desc"].toString();
            QString icon = jsonObj["icon"].toString();
            QString nick = jsonObj["nick"].toString();
            int sex = jsonObj["sex"].toInt();

            auto auth_info = std::make_shared<AuthInfo>(from_uid, name, nick, icon, sex);
            emit sig_add_auth_friend(auth_info);
            qDebug() << "ID_NOTIFY_AUTH_FRIEND_REQ Success " ;
    });


    _handlers.insert(ID_AUTH_FRIEND_RSP, [this](ReqId id, int len, QByteArray data) {
        Q_UNUSED(len);  // 声明未使用参数，避免编译警告

        qDebug() << "handle id is" << id << "data is" << data;

        // 将原始字节数组 data 解析为 QJsonDocument
        QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

        // 检查解析是否成功
        if (jsonDoc.isNull()) {
            qDebug() << "Failed to create QJsonDocument.";
            return;
        }

        // 获取 JSON 根对象
        QJsonObject jsonObj = jsonDoc.object();

        // 检查是否存在 "error" 字段（常见于服务端统一错误格式）
        if (!jsonObj.contains("error")) {
            int err = ErrorCodes::ERR_JSON;
            qDebug() << "Auth Friend Failed, err is Json Parse Err" << err;
            return;
        }

        // 尝试提取 "error" 字段的数值（注意：此处逻辑有矛盾！见下方分析）
        int err = jsonObj["error"].toInt();
        if (err != ErrorCodes::SUCCESS) {
            qDebug() << "Auth Friend Failed, err is" << err;
            return;
        }
        auto name = jsonObj["name"].toString();
        auto nick = jsonObj["nick"].toString();
        auto icon = jsonObj["icon"].toString();
        auto sex = jsonObj["sex"].toInt();
        auto uid = jsonObj["uid"].toInt();

        auto rsp = std::make_shared<AuthRsp>(uid, name, nick, icon, sex);
        emit sig_auth_rsp(rsp);  // 发射信号，通知上层（如 UI）

        qDebug() << "Auth Friend Success";

    });

        _handlers.insert(ID_TEXT_CHAT_MSG_RSP, [this](ReqId id, int len, QByteArray data) {
            Q_UNUSED(len);
            qDebug() << "handle id is " << id << " data is " << data;
            // 将QByteArray转换为QJsonDocument
            QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

            // 检查转换是否成功
            if (jsonDoc.isNull()) {
                qDebug() << "Failed to create QJsonDocument.";
                return;
            }

            QJsonObject jsonObj = jsonDoc.object();

            if (!jsonObj.contains("error")) {
                int err = ErrorCodes::ERR_JSON;
                qDebug() << "Chat Msg Rsp Failed, err is Json Parse Err" << err;
                return;
            }

            int err = jsonObj["error"].toInt();
            if (err != ErrorCodes::SUCCESS) {
                qDebug() << "Chat Msg Rsp Failed, err is " << err;
                return;
            }

            qDebug() << "Receive Text Chat Rsp Success " ;
            // //收到消息后转发给页面
            // auto thread_id = jsonObj["thread_id"].toInt();
            // auto sender = jsonObj["fromuid"].toInt();


            // std::vector<std::shared_ptr<TextChatData>> chat_datas;
            // for (const QJsonValue& data : jsonObj["chat_datas"].toArray()) {
            //     auto msg_id = data["message_id"].toInt();
            //     auto unique_id = data["unique_id"].toString();
            //     auto msg_content = data["content"].toString();
            //     QString chat_time = data["chat_time"].toString();
            //     int status = data["status"].toInt();
            //     auto chat_data = std::make_shared<TextChatData>(msg_id,unique_id, thread_id, ChatFormType::PRIVATE,
            //                                                     ChatMsgType::TEXT, msg_content, sender, status, chat_time);
            //     chat_datas.push_back(chat_data);
            // }

            // //发送信号通知界面
            // emit sig_chat_msg_rsp(thread_id, chat_datas);

        });

        _handlers.insert(ID_NOTIFY_TEXT_CHAT_MSG_REQ, [this](ReqId id, int len, QByteArray data) {
            Q_UNUSED(len);
            qDebug() << "handle id is " << id << " data is " << data;
            // 将QByteArray转换为QJsonDocument
            QJsonDocument jsonDoc = QJsonDocument::fromJson(data);

            // 检查转换是否成功
            if (jsonDoc.isNull()) {
                qDebug() << "Failed to create QJsonDocument.";
                return;
            }

            QJsonObject jsonObj = jsonDoc.object();

            if (!jsonObj.contains("error")) {
                int err = ErrorCodes::ERR_JSON;
                qDebug() << "Notify Chat Msg Failed, err is Json Parse Err" << err;
                return;
            }

            int err = jsonObj["error"].toInt();
            if (err != ErrorCodes::SUCCESS) {
                qDebug() << "Notify Chat Msg Failed, err is " << err;
                return;
            }

            qDebug() << "Receive Text Chat Notify Success " ;

            //收到消息后转发给页面

            auto msg_ptr = std::make_shared<TextChatMsg>(
                jsonObj["fromuid"].toInt(),
                jsonObj["touid"].toInt(),
                jsonObj["text_array"].toArray()
                );
            emit sig_text_chat_msg(msg_ptr);
            // auto thread_id = jsonObj["thread_id"].toInt();
            // auto sender = jsonObj["fromuid"].toInt();


            // std::vector<std::shared_ptr<TextChatData>> chat_datas;
            // for (const QJsonValue& data : jsonObj["chat_datas"].toArray()) {
            //     auto msg_id = data["message_id"].toInt();
            //     auto unique_id = data["unique_id"].toString();
            //     auto msg_content = data["content"].toString();
            //     QString chat_time = data["chat_time"].toString();
            //     int status = data["status"].toInt();
            //     auto chat_data = std::make_shared<TextChatData>(msg_id, unique_id, thread_id, ChatFormType::PRIVATE,
            //                                                     ChatMsgType::TEXT, msg_content, sender, status, chat_time);
            //     chat_datas.push_back(chat_data);
            // }
        });


}

void TcpMgr::handleMsg(ReqId id, int len, QByteArray data)
{
    qDebug() << "=== handleMsg 被调用 ===";
    qDebug() << "查找 id:" << id;

    auto find_iter = _handlers.find(id);
    if (find_iter == _handlers.end()) {
        qDebug() << "not found id [" << id << "] to handle";
        return;
    }

    qDebug() << "找到处理器，开始处理";
    find_iter.value()(id, len, data);
}

void TcpMgr::slot_tcp_connect(ServerInfo si)
{
    qDebug() << "=== slot_tcp_connect 被调用 ===";
    qDebug() << "目标地址:" << si.Host << ":" << si.Port;

    _host = si.Host;
    _port = static_cast<uint16_t>(si.Port.toUInt());

    qDebug() << "连接前Socket状态:" << _socket.state();

    // ----------------- 【添加这 2 行，报错直接消失】 -----------------
    if (_socket.state() != QAbstractSocket::UnconnectedState) {
        _socket.abort(); // 强制关闭现有连接，清空状态
    }

    // 现在可以安全连接
    _socket.connectToHost(si.Host, _port);

    qDebug() << "connectToHost() 调用后Socket状态:" << _socket.state();
}

void TcpMgr::slot_send_data(ReqId reqId, QByteArray data)
{
    qDebug() << "========================================";
    qDebug() << "=== slot_send_data 被调用 ===";
    qDebug() << "========================================";

    // 记录请求ID和数据类型
    qDebug() << "请求ID (enum):" << static_cast<int>(reqId);
    qDebug() << "请求ID (hex): 0x" << QString::number(static_cast<int>(reqId), 16);
    qDebug() << "数据大小:" << data.size() << "bytes";
    qDebug() << "原始数据:" << data;

    // 尝试解析JSON（如果是JSON格式）
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error == QJsonParseError::NoError) {
        qDebug() << "JSON内容:" << doc.toJson(QJsonDocument::Indented);
    } else {
        qDebug() << "非JSON数据或解析失败:" << parseError.errorString();
    }

    // 检查Socket状态
    qDebug() << "--- Socket状态检查 ---";
    qDebug() << "Socket状态码:" << _socket.state();

    QString stateStr;
    switch(_socket.state()) {
    case QAbstractSocket::UnconnectedState:
        stateStr = "未连接状态 (UnconnectedState)";
        break;
    case QAbstractSocket::HostLookupState:
        stateStr = "主机查找状态 (HostLookupState)";
        break;
    case QAbstractSocket::ConnectingState:
        stateStr = "连接中状态 (ConnectingState)";
        break;
    case QAbstractSocket::ConnectedState:
        stateStr = "已连接状态 (ConnectedState) ✓";
        break;
    case QAbstractSocket::BoundState:
        stateStr = "已绑定状态 (BoundState)";
        break;
    case QAbstractSocket::ClosingState:
        stateStr = "关闭中状态 (ClosingState)";
        break;
    case QAbstractSocket::ListeningState:
        stateStr = "监听中状态 (ListeningState)";
        break;
    default:
        stateStr = "未知状态";
        break;
    }
    qDebug() << "Socket状态描述:" << stateStr;

    // 如果不处于连接状态，输出错误并返回
    if (_socket.state() != QAbstractSocket::ConnectedState) {
        qDebug() << "❌❌❌ 严重错误：Socket未连接，无法发送数据！❌❌❌";
        qDebug() << "当前状态码:" << _socket.state();
        qDebug() << "当前状态描述:" << stateStr;
        qDebug() << "错误信息:" << _socket.errorString();

        // 打印调用栈（如果可能）
        qDebug() << "调用栈提示: 请检查是否在连接建立前就尝试发送数据";

        return;
    }

    // 检查本地地址和对端地址
    qDebug() << "--- 连接详情 ---";
    qDebug() << "本地地址:" << _socket.localAddress().toString() << ":" << _socket.localPort();
    qDebug() << "对端地址:" << _socket.peerAddress().toString() << ":" << _socket.peerPort();

    // 准备发送数据包
    qDebug() << "--- 打包数据 ---";

    uint16_t id = static_cast<uint16_t>(reqId);  // 明确转换
    QByteArray dataBytes = data;
    quint16 len = static_cast<quint16>(dataBytes.size());

    qDebug() << "打包后的ID:" << id;
    qDebug() << "打包后的数据长度:" << len;

    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::BigEndian);

    out << id << len;
    block.append(dataBytes);

    qDebug() << "最终数据包大小:" << block.size() << "bytes";
    qDebug() << "数据包结构: [ID:" << id << "][Len:" << len << "][Data:" << dataBytes.size() << "bytes]";

    // 显示前32字节的十六进制内容（用于调试）
    QString hexStr;
    for (int i = 0; i < qMin(32, block.size()); ++i) {
        hexStr += QString("%1 ").arg(static_cast<unsigned char>(block[i]), 2, 16, QLatin1Char('0'));
    }
    if (block.size() > 32) {
        hexStr += "...";
    }
    qDebug() << "数据包十六进制(前32字节):" << hexStr;

    // 发送数据
    qDebug() << "--- 执行发送 ---";
    qint64 bytesWritten = _socket.write(block);

    if (bytesWritten == -1) {
        qDebug() << "❌ 发送失败！write() 返回 -1";
        qDebug() << "错误信息:" << _socket.errorString();
        qDebug() << "错误码:" << _socket.error();
    } else {
        qDebug() << "✅ 数据已写入发送缓冲区，写入字节数:" << bytesWritten;
        qDebug() << "预期发送字节数:" << block.size();

        if (bytesWritten == block.size()) {
            qDebug() << "✅ 所有数据已成功写入缓冲区";
        } else if (bytesWritten < block.size()) {
            qDebug() << "⚠️ 警告：只写入了部分数据，可能需要重试";
        }

        // 刷新缓冲区，立即发送
        bool flushResult = _socket.flush();
        qDebug() << "flush() 结果:" << (flushResult ? "成功" : "失败");
    }

    // 发送后的状态检查
    qDebug() << "--- 发送后状态 ---";
    qDebug() << "Socket状态:" << _socket.state();
    qDebug() << "bytesToWrite():" << _socket.bytesToWrite() << "bytes等待发送";
    qDebug() << "isValid():" << _socket.isValid();
    qDebug() << "isOpen():" << _socket.isOpen();
    qDebug() << "isWritable():" << _socket.isWritable();

    qDebug() << "========================================";
    qDebug() << "";
}

// void TcpMgr::slot_send_data(ReqId reqId, QByteArray data)
// {
//     qDebug() << "=== slot_send_data 被调用 ===";

//     if (_socket.state() != QAbstractSocket::ConnectedState) {
//         qDebug() << "!!! 错误：Socket未连接，无法发送数据！";
//         qDebug() << "当前状态:" << _socket.state();
//         return;
//     }

//     uint16_t id = reqId;
//     QByteArray dataBytes = data;
//     quint16 len = static_cast<quint16>(dataBytes.size());

//     qDebug() << "请求ID:" << reqId;
//     qDebug() << "要发送的数据:" << data;

//     QByteArray block;
//     QDataStream out(&block, QIODevice::WriteOnly);

//     out.setByteOrder(QDataStream::BigEndian);
//     out << id << len;
//     block.append(dataBytes);


//     _socket.write(block);

// }
