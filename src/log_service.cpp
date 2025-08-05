// 日志服务类实现文件
// 负责将设备日志上传到飞书API
#include "log_service.h"
#include "getFeishuToken.h"     // 飞书认证服务
#include "NetworkAdapterMgr.h"  // 网络适配器管理器
#include "HTTPAdapter.h"        // HTTP适配器
#include <QJsonDocument>        // JSON文档处理
#include <QEventLoop>           // 事件循环
#include <QDateTime>            // 日期时间
#include <QDebug>               // 调试输出
#include <QCoreApplication>     // 核心应用
#include <QDomDocument>         // XML DOM文档
#include <QFile>                // 文件操作
#include <QTimer>               // 定时器

/**
 * @brief 日志服务构造函数
 * @param parent 父对象指针
 */
Log_service::Log_service(QObject *parent)
    : QObject(parent), authService(nullptr)
{
    qDebug() << "🏗️ 初始化日志服务...";
    
    // 初始化飞书认证服务
    authService = new getFeishuToken(this);
    
    qDebug() << "✅ 日志服务初始化完成";
}

/**
 * @brief 上传日志到飞书API
 * @param logText 日志内容文本
 * @param timestamp 时间戳（当前未使用）
 */
void Log_service::uploadLog(const QString &logText, qint64 timestamp)
{
    qDebug() << "📤 开始上传日志，内容长度:" << logText.length();
    
    QString deviceId;

    // 打开配置文件读取设备ID
    QFile file(CONFIG_PATH);
    if (!file.open(QIODevice::ReadOnly)) {
        QString errorMsg = QString("无法打开配置文件进行读取: %1").arg(CONFIG_PATH);
        qDebug() << "❌" << errorMsg;
        emit logUploadError(errorMsg);
        return;
    }

    // 读取文件内容到QDomDocument进行XML解析
    QDomDocument doc;
    QString parseError;
    if (!doc.setContent(&file, &parseError)) {
        QString errorMsg = QString("XML解析失败: %1").arg(parseError);
        qDebug() << "❌" << errorMsg;
        file.close();
        emit logUploadError(errorMsg);
        return;
    }
    file.close();

    // 从XML配置文件中提取设备ID
    QDomNodeList deviceIdNodes = doc.elementsByTagName("DeviceId");
    bool deviceIdFound = false;
    for (int i = 0; i < deviceIdNodes.size(); ++i) {
        QDomElement deviceIdElement = deviceIdNodes.at(i).toElement();
        if (deviceIdElement.isNull()) continue;
        deviceId = deviceIdElement.attribute("value");
        if (!deviceId.isEmpty()) {
            deviceIdFound = true;
            break;
        }
    }

    if (!deviceIdFound || deviceId.isEmpty()) {
        QString errorMsg = "配置文件中未找到有效的设备ID";
        qDebug() << "❌" << errorMsg;
        emit logUploadError(errorMsg);
        return;
    }

    qDebug() << "📋 读取到设备ID:" << deviceId;

    // 构建日志记录JSON对象
    QJsonObject recordObject;
    recordObject["logContent"] = logText;  // 设置日志内容
    
    // 不添加时间字段，只保留必要的字段
    
    QJsonObject device;
    device["_id"] = deviceId;              // 设置设备ID
    recordObject["device"] = device;

    // 构建完整的请求体
    QJsonObject requestBody;
    requestBody["record"] = recordObject;

    qDebug() << "📝 构建的请求体:" << QJsonDocument(requestBody).toJson(QJsonDocument::Compact);

    // 发送请求到飞书API
    sendRequest(requestBody);
}


/**
 * @brief 发送HTTP请求到飞书API
 * @param requestBody 请求体JSON对象
 * 
 * 该方法负责：
 * 1. 获取NetworkAdapterMgr实例并设置HTTP适配器类型
 * 2. 获取飞书访问令牌
 * 3. 设置请求头和URL
 * 4. 通过NetworkAdapterMgr发送POST请求
 * 5. 处理响应结果
 */
void Log_service::sendRequest(const QJsonObject &requestBody)
{
    qDebug() << "🚀 开始发送请求到飞书API...";
    
    // 获取网络适配器管理器实例
    NetworkAdapterMgr *networkMgr = NetworkAdapterMgr::getInstance();
    
    // 设置使用HTTP适配器类型
    if (!networkMgr->setAdapterType("HTTP")) {
        QString errorMsg = "设置HTTP适配器类型失败";
        qDebug() << "❌" << errorMsg;
        emit logUploadError(errorMsg);
        return;
    }
    
    // 获取当前的HTTP适配器实例
    INetworkAdapter* currentAdapter = networkMgr->getCurrentAdapter();
    if (!currentAdapter) {
        QString errorMsg = "无法获取当前适配器实例";
        qDebug() << "❌" << errorMsg;
        emit logUploadError(errorMsg);
        return;
    }
    
    // 将适配器转换为HttpAdapter以访问HTTP特定功能
    HttpAdapter* httpAdapter = qobject_cast<HttpAdapter*>(currentAdapter);
    if (!httpAdapter) {
        QString errorMsg = "当前适配器不是HTTP适配器";
        qDebug() << "❌" << errorMsg;
        emit logUploadError(errorMsg);
        return;
    }
    
    // 使用复用的飞书认证实例获取访问令牌
    QString token = authService->getToken();
    
    if (token.isEmpty()) {
        QString errorMsg = "获取飞书访问令牌失败";
        qDebug() << "❌" << errorMsg;
        emit logUploadError(errorMsg);
        return;
    }
    
    qDebug() << "🔑 成功获取访问令牌，长度:" << token.length();

    // 设置飞书API端点URL
    QString url = "https://ae-openapi.feishu.cn/v1/data/namespaces/justra_mes__c/objects/obj_deviceLog/records";
    networkMgr->setServerAddress(url);
    qDebug() << "🌐 设置API端点:" << url;

    // 设置请求头
    httpAdapter->setHeader("Content-Type", "application/json");
    httpAdapter->setHeader("Authorization", token);
    
    // 设置JSON请求体
    httpAdapter->setJsonBody(requestBody);

    // 连接信号槽处理响应
    connect(networkMgr, &NetworkAdapterMgr::dataReceived, this, [this](const QString& data) {
        qDebug() << "📥 收到API响应:" << data;
        
        // 解析JSON响应
        QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8());
        if (doc.isNull()) {
            QString errorMsg = "API响应JSON解析失败";
            qDebug() << "❌" << errorMsg;
            emit logUploadError(errorMsg);
        } else {
            QJsonObject response = doc.object();
            
            // 检查API返回码
            QString code = response["code"].toString();
            qDebug() << "🔍 API返回码:" << code;
            
            if (code == "0") {
                // 成功上传
                QJsonObject data = response["data"].toObject();
                QString recordId = data["id"].toString();
                qDebug() << "✅ 日志上传成功，记录ID:" << recordId;
                emit logUploadSuccess(recordId);
            } else {
                // API返回错误
                QString errorMsg = QString("飞书API错误 [%1]: %2")
                    .arg(code)
                    .arg(response["msg"].toString());
                qDebug() << "❌" << errorMsg;
                emit logUploadError(errorMsg);
            }
        }
    });

    connect(networkMgr, &NetworkAdapterMgr::errorOccurred, this, [this](const QString& error) {
        QString errorMsg = QString("网络请求失败: %1").arg(error);
        qDebug() << "错误" << errorMsg;
        emit logUploadError(errorMsg);
    });

    // 连接到服务器并发送POST请求
    if (networkMgr->connect()) {
        qDebug() << "成功连接到服务器，发送POST请求...";
        if (!httpAdapter->post()) {
            QString errorMsg = "POST请求发送失败";
            qDebug() << "错误" << errorMsg;
            emit logUploadError(errorMsg);
        }
    } else {
        QString errorMsg = "无法连接到飞书API服务器";
        qDebug() << "错误" << errorMsg;
        emit logUploadError(errorMsg);
    }
}