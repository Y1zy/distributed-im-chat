#include "httpmgr.h"
HttpMgr::~HttpMgr()
{

}

HttpMgr::HttpMgr()
{
    //连接http请求和完成信号，信号槽机制保证队列消费
    connect(this, &HttpMgr::sig_http_finish, this, &HttpMgr::slot_http_finish);
}

void HttpMgr::PostHttpReq(QUrl url, QJsonObject json, ReqId req_id, Modules mod)
{

    QByteArray data = QJsonDocument(json).toJson();

    // 2. 构建网络请求
    // 使用传入的 URL 初始化 QNetworkRequest 对象
    QNetworkRequest request(url);

    // 设置请求头：Content-Type 为 application/json 告诉服务器我们发送的是 JSON 格式的数据
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // 设置请求头：Content-Length 显式告知服务器请求体的数据长度（虽然 Qt 内部通常会自动处理，但显式设置是个好习惯）
    request.setHeader(QNetworkRequest::ContentLengthHeader, QByteArray::number(data.length()));

    // 3. 生命周期管理 (关键点)
    // 获取当前对象的智能指针 (shared_ptr)。
    // 作用：增加当前 HttpMgr 对象的引用计数。    目的：防止在 HTTP 请求发送后、响应返回前，HttpMgr 对象被外部销毁，导致 Lambda 捕获 this 指针时出现野指针崩溃。
    auto self = shared_from_this();

    // 4. 发送请求
    // 调用 QNetworkAccessManager 的 post 方法发送请求   返回值 reply 是一个 QNetworkReply 指针，代表这次具体的网络操作
    QNetworkReply * reply = _manager.post(request, data);

    // 5. 连接信号与槽 (使用 Lambda 作为回调)
    // 监听 reply 的 finished 信号，当请求完成（成功或失败）时触发
    // 捕获列表说明：
    // [reply]  : 捕获 reply 指针，用于在回调中读取数据或删除对象
    // [self]   : 捕获智能指针，保持 HttpMgr 对象存活
    // [req_id, mod] : 按值捕获请求ID和模块标识，用于在回调中识别业务逻辑
    QObject::connect(reply, &QNetworkReply::finished, [reply, self, req_id, mod](){

        // --- 错误处理 ---  检查网络请求是否发生错误 (如 404, 500, 连接超时等)
        if(reply->error() != QNetworkReply::NoError){
            // 打印错误信息到调试控制台
            qDebug() << reply->errorString();

            // 发送自定义信号，通知上层业务逻辑请求失败  参数：请求ID, 空结果字符串, 错误码(网络错误), 模块标识
            emit self->sig_http_finish(req_id, "", ErrorCodes::ERR_NETWORK, mod);

            // 清理资源：异步操作完成后，必须手动删除 reply 对象
            reply->deleteLater();
            return; // 结束回调
        }

        // --- 成功处理 ---
        // 如果没有错误，读取服务器返回的所有数据   readAll() 返回 QByteArray，这里隐式转换为 QString
        QString res = reply->readAll();

        // 发送自定义信号，通知上层业务逻辑请求成功   参数：请求ID, 服务器返回的JSON字符串, 成功状态码, 模块标识
        emit self->sig_http_finish(req_id, res, ErrorCodes::SUCCESS, mod);

        // 清理资源
        reply->deleteLater();
        return;
    });
}


void HttpMgr::slot_http_finish(ReqId id, QString res, ErrorCodes err, Modules mod)
{
    if(mod == Modules::REGISTERMOD){
        //发送信号通知指定模块http响应结束
        emit sig_reg_mod_finish(id, res, err);
    }
    if(mod == Modules::RESETMOD){
        //发送信号通知指定模块http响应结束
        emit sig_reset_mod_finish(id, res, err);
    }
    if(mod == Modules::LOGINMOD){
        emit sig_login_mod_finish(id, res, err);
    }
}
