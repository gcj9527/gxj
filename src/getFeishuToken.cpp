#include "getFeishuToken.h"
#include "HTTPAdapter.h"

// ==================== 飞书API配置常量 ====================
// 注意：在生产环境中，这些敏感信息应该从配置文件或环境变量中读取，
// 而不是硬编码在源代码中，以提高安全性。

/**
 * @brief 飞书开放平台获取应用访问令牌的API端点
 * 
 * 该端点用于通过应用的clientId和clientSecret获取访问令牌。
 * 访问令牌用于后续调用飞书开放平台的其他API接口。
 */
const QString getFeishuToken::API_ENDPOINT = "https://ae-openapi.feishu.cn/auth/v1/appToken";

/**
 * @brief 飞书应用的客户端ID
 * 
 * 这是在飞书开放平台创建应用时分配的唯一标识符。
 * 用于标识具体的应用实例。
 * 
 * @warning 敏感信息，生产环境中应从安全配置中读取
 */
const QString getFeishuToken::CLIENT_ID = "c_c1e28f54362b4311adbd";

/**
 * @brief 飞书应用的客户端密钥
 * 
 * 这是应用的私密凭证，用于验证应用的身份。
 * 与CLIENT_ID配合使用来获取访问令牌。
 * 
 * @warning 高度敏感信息，绝不应暴露在日志或公开代码中
 */
const QString getFeishuToken::CLIENT_SECRET = "ed052c4c52c84efb846bb709a8820fc6";

/**
 * @brief 飞书令牌获取服务构造函数
 * @param parent 父对象指针，用于Qt对象树管理
 * 
 * 初始化飞书令牌获取服务，通过NetworkAdapterMgr使用HTTP网络适配器并建立信号槽连接。
 * 该服务封装了与飞书API交互的复杂性，提供简单易用的令牌获取接口。
 * 
 * 初始化流程：
 * 1. 调用父类QObject构造函数
 * 2. 初始化事件循环指针为nullptr
 * 3. 获取NetworkAdapterMgr单例并设置HTTP适配器类型
 * 4. 建立信号槽连接处理网络响应和错误
 */
getFeishuToken::getFeishuToken(QObject *parent) : QObject(parent), eventLoop(nullptr)
{
    qDebug() << "🏗️ 初始化飞书令牌获取服务...";
    
    // 初始化令牌过期时间为无效时间
    tokenExpireTime = QDateTime();
    
    // 获取网络适配器管理器单例实例
    networkMgr = NetworkAdapterMgr::getInstance();
    
    // 设置使用HTTP适配器类型
    if (!networkMgr->setAdapterType("HTTP")) {
        qCritical() << "❌ 设置HTTP适配器类型失败";
    }
    
    // 建立信号槽连接，处理网络适配器管理器的响应
    // 当接收到数据时，调用onDataReceived方法解析响应
    connect(networkMgr, &NetworkAdapterMgr::dataReceived, 
            this, &getFeishuToken::onDataReceived);
    
    // 当发生网络错误时，调用onNetworkError方法处理错误
    connect(networkMgr, &NetworkAdapterMgr::errorOccurred, 
            this, &getFeishuToken::onNetworkError);
}

/**
 * @brief 获取访问令牌（同步方法）
 * @return 返回有效的访问令牌，如果获取失败则返回空字符串
 * 
 * 该方法提供同步接口获取飞书访问令牌。如果当前没有有效令牌，
 * 会自动发起网络请求获取新令牌，并通过事件循环等待异步操作完成。
 * 
 * 工作流程：
 * 1. 检查当前是否已有有效令牌
 * 2. 如果没有，调用refreshToken()发起网络请求
 * 3. 创建本地事件循环等待异步网络操作完成
 * 4. 返回获取到的令牌或空字符串（失败时）
 */
QString getFeishuToken::getToken()
{
    // 检查当前令牌是否为空或已过期
    QDateTime currentTime = QDateTime::currentDateTime();
    bool tokenExpired = tokenExpireTime.isValid() && currentTime >= tokenExpireTime;
    
    if (currentToken.isEmpty() || tokenExpired) {
        if (currentToken.isEmpty()) {
            qDebug() << " 当前令牌为空，开始获取新令牌...";
        } else {
            qDebug() << " 当前令牌已过期，开始刷新令牌...";
            qDebug() << " 过期时间:" << tokenExpireTime.toString("yyyy-MM-dd hh:mm:ss");
            qDebug() << " 当前时间:" << currentTime.toString("yyyy-MM-dd hh:mm:ss");
        }
        
        // 发起令牌刷新请求
        refreshToken();
        
        // 创建本地事件循环等待异步网络操作完成
        // 这样可以将异步操作转换为同步接口
        QEventLoop loop;
        eventLoop = &loop;
        
        // 连接信号槽，当令牌更新或发生错误时退出事件循环
        connect(this, &getFeishuToken::tokenUpdated, &loop, &QEventLoop::quit);
        connect(this, &getFeishuToken::tokenError, &loop, &QEventLoop::quit);
        
        // 执行事件循环，阻塞当前线程直到网络操作完成
        loop.exec();
        
        // 清理事件循环指针
        eventLoop = nullptr;
    }
    
    // 返回当前令牌（成功时返回有效令牌，失败时返回空字符串）
    qDebug() << "📋 当前令牌状态 - 长度:" << currentToken.length() << "是否为空:" << currentToken.isEmpty();
    if (tokenExpireTime.isValid()) {
        qDebug() << "📅 令牌过期时间:" << tokenExpireTime.toString("yyyy-MM-dd hh:mm:ss");
    }
    return currentToken;
}

/**
 * @brief 刷新访问令牌（异步方法）
 * 
 * 向飞书API发送POST请求获取新的访问令牌。
 * 该方法是异步的，结果通过信号tokenUpdated或tokenError返回。
 * 
 * 请求流程：
 * 1. 配置NetworkAdapterMgr的服务器地址
 * 2. 获取当前HTTP适配器实例
 * 3. 设置请求头为application/json
 * 4. 构建包含clientId和clientSecret的JSON请求体
 * 5. 通过NetworkAdapterMgr发送POST请求到飞书API
 * 6. 通过信号槽机制处理响应结果
 * 
 * @note 该方法不会阻塞调用线程，结果通过信号异步返回
 */
void getFeishuToken::refreshToken()
{
    qDebug() << " 开始刷新访问令牌...";
    
    // 清空当前令牌，确保重新获取
    currentToken.clear();
    
    // 配置网络适配器管理器的目标服务器地址
    networkMgr->setServerAddress(API_ENDPOINT);
    qDebug() << "🌐 设置服务器地址:" << API_ENDPOINT;
    
    // 获取当前的HTTP适配器实例
    INetworkAdapter* currentAdapter = networkMgr->getCurrentAdapter();
    if (!currentAdapter) {
        qCritical() << "❌ 无法获取当前适配器实例";
        emit tokenError("Failed to get current adapter");
        return;
    }
    
    // 将适配器转换为HttpAdapter以访问HTTP特定功能
    HttpAdapter* httpAdapter = qobject_cast<HttpAdapter*>(currentAdapter);
    if (!httpAdapter) {
        qCritical() << "❌ 当前适配器不是HTTP适配器";
        emit tokenError("Current adapter is not HTTP adapter");
        return;
    }
    
    // 设置HTTP请求头，指定内容类型为JSON
    httpAdapter->setHeader("Content-Type", "application/json");
    
    // 构建请求体，包含飞书应用的客户端ID和密钥
    QJsonObject body;
    body["clientId"] = CLIENT_ID;
    body["clientSecret"] = CLIENT_SECRET;
    qDebug() << "📝 构建请求体 - ClientID:" << CLIENT_ID;
    
    // 将JSON对象设置为HTTP请求体
    httpAdapter->setJsonBody(body);
    
    // 尝试连接到服务器并发送POST请求
    if (networkMgr->connect()) {
        qDebug() << "✅ 成功连接到服务器，发送POST请求...";
        if (!httpAdapter->post()) {
            qDebug() << "❌ POST请求发送失败";
            emit tokenError("Failed to send POST request");
        }
    } else {
        qDebug() << "❌ 无法连接到服务器";
        emit tokenError("Failed to connect to server");
    }
}

/**
 * @brief 处理网络适配器接收到的数据
 * @param data 从飞书API服务器接收到的JSON格式响应数据
 * 
 * 该方法负责解析飞书API的响应，提取访问令牌或处理错误信息。
 * 飞书API响应格式：
 * 成功: {"code": "0", "data": {"accessToken": "token_value", ...}}
 * 失败: {"code": "error_code", "msg": "error_message"}
 */
void getFeishuToken::onDataReceived(const QString& data)
{
    qDebug() << "📥 收到响应数据:" << data;
    
    // 解析JSON响应数据
    QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8());
    if (doc.isNull()) {
        QString errorMsg = "Failed to parse JSON response";
        qDebug() << "❌" << errorMsg;
        emit tokenError(errorMsg);
        return;
    }
    
    // 获取JSON根对象
    QJsonObject response = doc.object();
    qDebug() << "解析后的JSON对象:" << response;
    
    // 检查API返回码，"0"表示成功
    QString code = response["code"].toString();
    qDebug() << "API返回码:" << code;
    
    if (code == "0") {
        // API调用成功，提取访问令牌
        QJsonObject dataObj = response["data"].toObject();
        currentToken = dataObj["accessToken"].toString();
        
        // 设置令牌过期时间为当前时间 + 10分钟
        tokenExpireTime = QDateTime::currentDateTime().addSecs(10 * 60);
        
        qDebug() << "成功提取token，长度:" << currentToken.length();
        qDebug() << "📅 设置令牌过期时间:" << tokenExpireTime.toString("yyyy-MM-dd hh:mm:ss");
        emit tokenUpdated(currentToken); // 发送令牌更新成功信号
    } else {
        // API返回错误，构造错误信息并发送错误信号
        QString errorMsg = QString("API Error [%1]: %2").arg(code).arg(response["msg"].toString());
        qDebug() << "API错误:" << errorMsg;
        emit tokenError(errorMsg); // 发送API错误信号
    }
}

/**
 * @brief 处理网络错误
 * @param error 网络错误描述信息
 * 
 * 当HTTP适配器发生网络错误时调用此方法。
 * 目前采用简单的错误处理策略，不进行重试。
 * 在生产环境中可以考虑添加重试机制和指数退避算法。
 */
void getFeishuToken::onNetworkError(const QString& error)
{
    // 网络请求失败，构造详细的错误信息
    QString errorMsg = QString("Network Error: %1").arg(error);
    qDebug() << "网络错误:" << errorMsg;
    
    // 发送网络错误信号，通知调用者请求失败
    emit tokenError(errorMsg);
}
