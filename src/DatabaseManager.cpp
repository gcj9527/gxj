#include "DatabaseManager.h"
#include "getFeishuToken.h"
#include "NetworkAdapterMgr.h"
#include "HTTPAdapter.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QEventLoop>
#include <QTimer>

// 飞书API端点配置
const QString DatabaseManager::FEISHU_API_URL = "https://ae-openapi.feishu.cn/api/cloudfunction/v1/namespaces/justra_mes__c/invoke/RobotDataUpdate";

/**
 * @brief 获取DatabaseManager单例实例
 * @return DatabaseManager单例引用
 */
DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager instance; // 静态单例
    return instance;
}

/**
 * @brief 私有构造函数
 * @param parent 父对象指针
 */
DatabaseManager::DatabaseManager(QObject *parent) 
    : QObject(parent), m_eventLoop(nullptr), m_lastErrorCode(ErrorCode::Success)
{
    qDebug() << "🏗️ 初始化DatabaseManager...";
}

/**
 * @brief 批量发送数据到飞书
 * @param dataList 要发送的数据列表
 * @param deviceId 设备ID
 * @return 错误代码
 */
DatabaseManager::ErrorCode DatabaseManager::sendBatchToFeishu(const QList<OnlineData> &dataList, const QString &deviceId)
{
    qDebug() << "📤 开始批量发送数据到飞书，数据条数:" << dataList.size() << "设备ID:" << deviceId;
    
    // 1. 参数验证
    if(dataList.isEmpty() || deviceId.isEmpty()) {
        qWarning() << "❌ 无效输入：数据列表为空或设备ID为空";
        return ErrorCode::InvalidInput;
    }

    // 2. 转换为飞书API格式
    QJsonArray feishuData = convertToFeishuFormat(dataList, deviceId);
    qDebug() << "📋 转换后的飞书数据格式:" << feishuData;

    // 3. 获取飞书认证Token
    getFeishuToken tokenService;
    QString token = tokenService.getToken();
    if(token.isEmpty()) {
        qCritical() << "❌ 获取飞书Token失败";
        return ErrorCode::AuthError;
    }
    qDebug() << "🔑 成功获取飞书Token，长度:" << token.length();

    // 4. 构建请求JSON
    QJsonObject requestData;
    QJsonObject params;
    params["datas"] = feishuData;
    requestData["params"] = params;
    
    qDebug() << "📝 构建的请求数据:" << requestData;

    // 5. 通过NetworkAdapterMgr发送HTTP请求
    ErrorCode result = sendHttpRequest(requestData, token);
    
    qDebug() << "📊 发送结果:" << static_cast<int>(result);
    return result;
}

/**
 * @brief 转换为飞书API格式
 * @param dataList 数据列表
 * @param deviceId 设备ID
 * @return JSON数组
 */
QJsonArray DatabaseManager::convertToFeishuFormat(const QList<OnlineData> &dataList, const QString &deviceId)
{
    QJsonArray resultArray;

    for (const auto &data : dataList) {
        QJsonObject item;
        item["classItem"] = QString::number(data.classItem);
        item["num"] = QString::number(data.num);
        item["device_id"] = deviceId; // 使用传入的设备ID
        item["type"] = data.type;

        resultArray.append(item);
    }

    return resultArray;
}

/**
 * @brief 通过NetworkAdapterMgr发送HTTP请求
 * @param requestData 请求数据
 * @param token 认证令牌
 * @return 错误代码
 */
DatabaseManager::ErrorCode DatabaseManager::sendHttpRequest(const QJsonObject &requestData, const QString &token)
{
    qDebug() << "🌐 开始发送HTTP请求...";
    
    // 获取NetworkAdapterMgr实例
    NetworkAdapterMgr* networkMgr = NetworkAdapterMgr::getInstance();
    if (!networkMgr) {
        qCritical() << "❌ 无法获取NetworkAdapterMgr实例";
        return ErrorCode::NetworkError;
    }
    
    // 设置HTTP适配器类型
    if (!networkMgr->setAdapterType("HTTP")) {
        qCritical() << "❌ 设置HTTP适配器类型失败";
        return ErrorCode::NetworkError;
    }
    
    // 设置服务器地址
    networkMgr->setServerAddress(FEISHU_API_URL);
    qDebug() << "🌐 设置服务器地址:" << FEISHU_API_URL;
    
    // 获取HTTP适配器实例
    INetworkAdapter* currentAdapter = networkMgr->getCurrentAdapter();
    if (!currentAdapter) {
        qCritical() << "❌ 无法获取当前适配器实例";
        return ErrorCode::NetworkError;
    }
    
    HttpAdapter* httpAdapter = qobject_cast<HttpAdapter*>(currentAdapter);
    if (!httpAdapter) {
        qCritical() << "❌ 当前适配器不是HTTP适配器";
        return ErrorCode::NetworkError;
    }
    
    // 设置请求头
    httpAdapter->setHeader("Authorization", token);
    httpAdapter->setHeader("Content-Type", "application/json");
    qDebug() << "📋 设置请求头 - Authorization和Content-Type";
    
    // 设置请求体
    httpAdapter->setJsonBody(requestData);
    
    // 连接信号槽处理响应
    connect(networkMgr, &NetworkAdapterMgr::dataReceived, 
            this, &DatabaseManager::onDataReceived);
    connect(networkMgr, &NetworkAdapterMgr::errorOccurred, 
            this, &DatabaseManager::onNetworkError);
    
    // 重置状态
    m_lastErrorCode = ErrorCode::NetworkError; // 默认为网络错误
    m_lastResponse.clear();
    
    // 创建事件循环等待响应
    QEventLoop loop;
    m_eventLoop = &loop;
    
    // 设置超时定时器（30秒）
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    connect(&timeoutTimer, &QTimer::timeout, [&loop]() {
        qWarning() << "⏰ 请求超时";
        loop.quit();
    });
    timeoutTimer.start(30000); // 30秒超时
    
    // 发送请求
    if (networkMgr->connect()) {
        qDebug() << "✅ 成功连接到服务器，发送POST请求...";
        if (httpAdapter->post()) {
            qDebug() << "📤 POST请求发送成功，等待响应...";
            // 执行事件循环等待响应
            loop.exec();
        } else {
            qCritical() << "❌ POST请求发送失败";
            m_lastErrorCode = ErrorCode::NetworkError;
        }
    } else {
        qCritical() << "❌ 无法连接到服务器";
        m_lastErrorCode = ErrorCode::NetworkError;
    }
    
    // 清理
    timeoutTimer.stop();
    m_eventLoop = nullptr;
    
    // 断开信号连接
    disconnect(networkMgr, &NetworkAdapterMgr::dataReceived, 
               this, &DatabaseManager::onDataReceived);
    disconnect(networkMgr, &NetworkAdapterMgr::errorOccurred, 
               this, &DatabaseManager::onNetworkError);
    
    // 断开网络连接
    networkMgr->disconnect();
    
    return m_lastErrorCode;
}

/**
 * @brief 处理网络数据接收
 * @param data 接收到的数据
 */
void DatabaseManager::onDataReceived(const QString& data)
{
    qDebug() << "📥 收到API响应数据:" << data;
    
    m_lastResponse = data;
    
    // 解析JSON响应
    QJsonParseError parseError;
    QJsonDocument responseDoc = QJsonDocument::fromJson(data.toUtf8(), &parseError);
    if(parseError.error != QJsonParseError::NoError) {
        qCritical() << "❌ JSON解析错误:" << parseError.errorString();
        m_lastErrorCode = ErrorCode::ApiError;
        if (m_eventLoop) {
            m_eventLoop->quit();
        }
        return;
    }

    QJsonObject responseObj = responseDoc.object();
    qDebug().noquote() << "📋 解析后的API响应:" << responseObj;

    // 检查基础响应状态
    QString code = responseObj["code"].toString();
    if(code != "0") {
        qWarning() << "❌ API返回错误代码:" << code << "错误信息:" << responseObj["msg"].toString();
        m_lastErrorCode = ErrorCode::ApiError;
        if (m_eventLoop) {
            m_eventLoop->quit();
        }
        return;
    }

    // 提取操作结果数据
    const QJsonObject result = responseObj["data"].toObject()["result"].toObject();
    const QJsonObject resultData = result["data"].toObject();

    const int created = resultData["created"].toInt();
    const int updated = resultData["updated"].toInt();
    const int failed = resultData["failed"].toInt();

    qDebug() << "📊 API操作结果 - 创建:" << created 
             << "更新:" << updated 
             << "失败:" << failed;

    // 根据业务逻辑返回对应状态码
    if (failed > 0) {
        m_lastErrorCode = ErrorCode::ApiError;
    } else if (created > 0 || updated > 0) {
        m_lastErrorCode = ErrorCode::Success;
    } else {
        m_lastErrorCode = ErrorCode::InvalidInput;
    }
    
    // 退出事件循环
    if (m_eventLoop) {
        m_eventLoop->quit();
    }
}

/**
 * @brief 处理网络错误
 * @param error 错误信息
 */
void DatabaseManager::onNetworkError(const QString& error)
{
    qCritical() << "❌ 网络错误:" << error;
    m_lastErrorCode = ErrorCode::NetworkError;
    
    // 退出事件循环
    if (m_eventLoop) {
        m_eventLoop->quit();
    }
}