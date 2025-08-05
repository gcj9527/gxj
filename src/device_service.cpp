/**
 * @file device_service.cpp
 * @brief 设备服务类实现文件
 * @details 负责与飞书API进行交互，管理设备信息的增删改查操作
 * @author Robot Team
 * @date 2024
 */

#include "device_service.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QEventLoop>
#include "getFeishuToken.h"
#include <QCoreApplication>
#include <QDomDocument>
#include <QFile>
#include <QSaveFile>
#include "HTTPAdapter.h"
#include <QTimer>
#include <QUrl>

// 常量定义 - 使用匿名命名空间确保常量仅在当前文件内可见
namespace {
    // 飞书API基础URL，用于设备记录的增删改查操作
    const QString FEISHU_API_BASE_URL = "https://ae-openapi.feishu.cn/v1/data/namespaces/justra_mes__c/objects/obj_device/records";
    
    // HTTP请求头常量
    const QString CONTENT_TYPE_JSON = "application/json";  // JSON格式的Content-Type
    
    // 默认值常量
    const QString DEFAULT_VERSION_ID = "1";                // 默认版本ID
    const QString DEFAULT_DEVICE_ENABLED = "option_f54c72b0236";  // 设备启用状态的默认选项值
    
    // 网络请求配置
    const int REQUEST_TIMEOUT_MS = 30000;                  // HTTP请求超时时间（毫秒）
    
    // 错误消息常量 - 统一管理错误信息，便于国际化和维护
    const QString TOKEN_FAILED_MSG = "Failed to get Feishu token";      // Token获取失败
    const QString INVALID_INPUT_MSG = "Invalid device information";      // 输入数据无效
    const QString NETWORK_ERROR_MSG = "Network request failed";          // 网络请求失败
    const QString INVALID_JSON_MSG = "Invalid JSON response";            // JSON响应无效
    const QString API_ERROR_MSG = "Invalid response from Feishu API";    // API响应错误
}

/**
 * @brief DeviceService构造函数
 * @param parent 父对象指针
 * @details 初始化设备服务对象，继承自QObject以支持信号槽机制
 */
DeviceService::DeviceService(QObject *parent)
    : QObject(parent)
    , m_eventLoop(nullptr)
    , m_requestSuccess(false)
{
    initializeServices();
    setupNetworkConnections();
}

/**
 * @brief 初始化服务组件
 * @details 创建并配置DeviceService所需的各种服务组件：
 *          1. 飞书Token服务 - 负责获取和管理认证令牌
 *          2. 网络适配器管理器 - 负责HTTP网络通信
 *          3. 设置适配器类型为HTTP并建立连接
 */
void DeviceService::initializeServices()
{
    // 创建飞书Token服务实例，设置当前对象为父对象以管理生命周期
    m_feishuTokenService = new getFeishuToken(this);
    
    // 获取网络适配器管理器的单例实例
    m_networkMgr = NetworkAdapterMgr::getInstance();
    
    // 设置网络适配器类型为HTTP，用于REST API通信
    m_networkMgr->setAdapterType("HTTP");
    
    // 建立网络连接
    m_networkMgr->connect();
}

/**
 * @brief 设置网络连接信号槽
 * @details 建立网络适配器管理器与DeviceService之间的信号槽连接：
 *          1. 数据接收信号 - 当网络请求成功返回数据时触发
 *          2. 错误信号 - 当网络请求发生错误时触发
 *          这种异步通信机制确保了网络操作不会阻塞主线程
 */
void DeviceService::setupNetworkConnections()
{
    // 连接数据接收信号：当网络管理器接收到数据时，调用本类的数据处理槽函数
    connect(m_networkMgr, &NetworkAdapterMgr::dataReceived,
            this, &DeviceService::onNetworkDataReceived);
    
    // 连接错误信号：当网络管理器发生错误时，调用本类的错误处理槽函数
    connect(m_networkMgr, &NetworkAdapterMgr::errorOccurred,
            this, &DeviceService::onNetworkError);
}

/**
 * @brief 获取有效的飞书Token
 * @return 有效的Token字符串，失败时返回空字符串
 * @details 通过飞书Token服务获取认证令牌，用于后续API调用的身份验证。
 *          如果Token获取失败，会触发统一的错误处理机制。
 */
QString DeviceService::getValidToken()
{
    // 通过飞书Token服务获取认证令牌
    QString token = m_feishuTokenService->getToken();
    
    // 检查Token是否有效，如果为空则表示获取失败
    if (token.isEmpty()) {
        // 调用统一错误处理函数，记录日志并发出错误信号
        handleError(TOKEN_FAILED_MSG, ErrorCode::NetworkError);
    }
    
    return token;
}

/**
 * @brief 创建标准请求头
 * @param token 认证Token
 * @return 包含标准请求头的映射
 * @details 构建HTTP请求所需的标准头部信息：
 *          1. Content-Type: 指定请求体为JSON格式
 *          2. Authorization: 包含飞书API认证令牌
 *          这种统一的头部创建方式确保了所有API请求的一致性
 */
QMap<QString, QString> DeviceService::createStandardHeaders(const QString &token)
{
    QMap<QString, QString> headers;
    
    // 设置内容类型为JSON，告知服务器请求体的数据格式
    headers["Content-Type"] = CONTENT_TYPE_JSON;
    
    // 设置认证头，包含飞书API访问令牌
    headers["Authorization"] = token;
    
    return headers;
}

/**
 * @brief 创建查询字段请求体
 * @return 包含查询字段的JSON对象
 * @details 构建用于查询设备信息的请求体，指定需要返回的字段列表。
 *          通过select字段限制返回的数据，可以减少网络传输量并提高查询效率。
 *          包含的字段涵盖了设备的核心信息：令牌、型号、状态、时间等。
 */
QJsonObject DeviceService::createSelectFieldsRequest()
{
    QJsonObject requestBody;
    QJsonArray selectFields;
    
    // 添加需要查询的设备字段
    selectFields.append("Token");           // 设备令牌
    selectFields.append("Model");           // 设备型号
    selectFields.append("deviceEnabled");   // 设备启用状态
    selectFields.append("powerOnTime");     // 开机时间
    selectFields.append("workingHours");    // 工作时长
    selectFields.append("lastPowerOnTime"); // 最后开机时间
    selectFields.append("status");          // 设备状态
    
    // 将字段列表添加到请求体的select字段中
    requestBody["select"] = selectFields;
    
    return requestBody;
}

/**
 * @brief 创建设备记录对象
 * @param info 设备信息结构体
 * @param isNewDevice 是否为新设备（true=添加新设备，false=更新现有设备）
 * @return 设备记录JSON对象
 * @details 根据设备信息和操作类型构建符合飞书API要求的设备记录对象：
 *          1. 对于新设备：包含完整信息和默认配置
 *          2. 对于更新操作：仅包含需要更新的字段
 *          3. 自动添加必要的关联对象（版本信息等）
 */
QJsonObject DeviceService::createDeviceRecord(const DeviceInfo &info, bool isNewDevice)
{
    QJsonObject recordObject;
    
    // 设置设备的基本信息字段
    recordObject["status"] = info.status;                    // 设备运行状态
    recordObject["Model"] = info.model;                      // 设备型号
    recordObject["powerOnTime"] = info.powerOnTime;          // 开机时间
    recordObject["BeltSpeed"] = info.beltSpeed;              // 传送带速度
    recordObject["workingHours"] = info.workingHours;        // 累计工作时长
    recordObject["lastPowerOnTime"] = info.lastPowerOnTime;  // 最后一次开机时间
    
    // 如果是新设备，需要设置额外的初始化字段
    if (isNewDevice) {
        // 设置设备启用状态为默认值
        recordObject["deviceEnabled"] = DEFAULT_DEVICE_ENABLED;
        // 设置设备唯一标识令牌
        recordObject["Token"] = info.token;
    }
    
    // 添加默认的关联对象 - 这些是飞书系统中的必需字段
    QJsonObject defaultVersion;
    defaultVersion["_id"] = DEFAULT_VERSION_ID;  // 使用默认版本ID
    
    // 设置各种版本关联字段
    recordObject["programVersion"] = defaultVersion;   // 程序版本
    recordObject["recipeVersion"] = defaultVersion;    // 配方版本
    recordObject["recipeCategory"] = defaultVersion;   // 配方类别
    
    return recordObject;
}

/**
 * @brief 统一错误处理
 * @param errorMsg 错误消息
 * @param errorCode 错误代码
 * @details 提供统一的错误处理机制，确保所有错误都能被正确记录和通知：
 *          1. 将错误信息上传到日志服务
 *          2. 在控制台输出调试信息
 *          3. 发出错误信号通知其他组件
 *          这种集中式错误处理提高了系统的可维护性和可观测性
 */
void DeviceService::handleError(const QString &errorMsg, ErrorCode errorCode)
{
    // 将错误信息上传到日志服务，包含时间戳用于追踪
    logService.uploadLog(errorMsg, QDateTime::currentDateTime().toSecsSinceEpoch());
    
    // 在控制台输出错误信息，便于开发调试
    qDebug() << errorMsg;
    
    // 发出错误信号，通知其他组件有错误发生
    // 这允许UI层或其他业务逻辑对错误做出响应
    emit errorOccurred(errorMsg);
}

/**
 * @brief 解析和验证API响应
 * @param response 响应字符串
 * @param parseError 解析错误输出参数
 * @return 解析后的JSON对象，失败时返回空对象
 * @details 对飞书API返回的响应进行多层验证：
 *          1. JSON格式验证 - 确保响应是有效的JSON
 *          2. 内容验证 - 确保JSON对象不为空
 *          3. 结构验证 - 确保包含必需的data字段
 *          任何验证失败都会触发错误处理并返回空对象
 */
QJsonObject DeviceService::parseAndValidateResponse(const QString &response, QJsonParseError &parseError)
{
    // 第一步：将响应字符串解析为JSON文档
    QJsonDocument responseDoc = QJsonDocument::fromJson(response.toUtf8(), &parseError);
    
    // 检查JSON解析是否成功
    if (parseError.error != QJsonParseError::NoError) {
        // JSON格式错误，记录详细的解析错误信息
        handleError(QString("Failed to parse response: %1").arg(parseError.errorString()), ErrorCode::ApiError);
        return QJsonObject();
    }
    
    // 第二步：获取JSON对象并验证其有效性
    QJsonObject responseObj = responseDoc.object();
    if (responseObj.isEmpty()) {
        // JSON对象为空，可能是数组或null值
        handleError(INVALID_JSON_MSG, ErrorCode::ApiError);
        return QJsonObject();
    }
    
    // 第三步：验证响应结构是否符合飞书API规范
    if (!responseObj.contains("data")) {
        // 缺少必需的data字段，响应结构不符合预期
        handleError(API_ERROR_MSG, ErrorCode::ApiError);
        return QJsonObject();
    }
    
    // 所有验证通过，返回有效的JSON对象
    return responseObj;
}

/**
 * @brief 根据设备ID获取设备信息
 * @param deviceId 设备唯一标识符
 * @return QString 返回设备信息的JSON字符串，失败时返回空字符串
 * @details 这是获取单个设备信息的核心接口函数：
 *          1. 身份认证：获取有效的飞书访问令牌
 *          2. 构建请求：创建飞书API查询请求URL和请求体
 *          3. 网络通信：发送HTTP POST请求到飞书服务器
 *          4. 响应处理：返回原始JSON响应数据
 *          5. 错误处理：统一处理网络异常情况
 *          通过飞书API查询指定设备的详细信息，包括Token、Model、状态等字段
 */
QString DeviceService::getDevice(const QString& deviceId)
{
    // 第一步：身份认证 - 获取有效的飞书访问令牌
    QString token = getValidToken();
    if (token.isEmpty()) {
        return QString();  // token获取失败，错误已在getValidToken中处理
    }

    // 第二步：构建请求URL - 拼接设备ID到基础API地址
    QString url = QString("%1/%2").arg(FEISHU_API_BASE_URL, deviceId);
    
    // 第三步：准备请求数据
    QJsonObject requestBody = createSelectFieldsRequest();  // 创建查询字段请求体
    QMap<QString, QString> headers = createStandardHeaders(token);  // 创建标准请求头
    
    // 第四步：转换请求体为JSON字符串
    QString jsonBody = QJsonDocument(requestBody).toJson(QJsonDocument::Compact);
    
    // 第五步：发送HTTP POST请求到飞书服务器
    QString response = executeHttpRequest("POST", url, jsonBody, headers);

    // 第六步：检查响应结果
    if (response.isEmpty()) {
        handleError(NETWORK_ERROR_MSG, ErrorCode::NetworkError);
        return QString();
    }

    // 返回原始JSON响应数据
    return response;
}

/**
 * @brief 更新设备信息
 * @param info 设备信息结构体，包含需要更新的设备数据
 * @param id 设备在飞书系统中的唯一ID
 * @return int 返回错误码，Success表示成功，其他值表示不同类型的错误
 * @details 这是更新设备信息的核心接口函数：
 *          1. 参数验证：检查设备信息的有效性
 *          2. 身份认证：获取有效的飞书访问令牌
 *          3. 构建请求：创建飞书API更新请求
 *          4. 数据转换：将DeviceInfo转换为飞书API格式
 *          5. 网络通信：发送HTTP PATCH请求到飞书服务器
 *          6. 响应处理：解析JSON响应并验证操作结果
 *          使用PATCH方法更新飞书系统中的设备记录
 */
int DeviceService::updateDevice(const DeviceInfo &info, const QString &id)
{
    // 输出调试信息，显示关键的设备状态数据
    qDebug() << info.powerOnTime << "+" << "info.workingHours:" << info.workingHours;
    
    // 第一步：参数验证 - 检查设备信息的有效性
    if (!info.isValid()) {
        handleError(INVALID_INPUT_MSG, ErrorCode::InvalidInput);
        return static_cast<int>(ErrorCode::InvalidInput);
    }

    // 第二步：身份认证 - 获取有效的飞书访问令牌
    QString token = getValidToken();
    if (token.isEmpty()) {
        return static_cast<int>(ErrorCode::NetworkError);  // token获取失败
    }

    // 第三步：构建请求数据 - 将设备信息转换为飞书API格式
    QJsonObject recordObject = createDeviceRecord(info, false);  // false表示更新操作
    QJsonObject requestBody;
    requestBody["record"] = recordObject;  // 飞书API要求将记录包装在record字段中

    // 第四步：构建请求URL - 拼接设备ID到基础API地址
    QString url = QString("%1/%2").arg(FEISHU_API_BASE_URL, id);
    QMap<QString, QString> headers = createStandardHeaders(token);

    // 第五步：发送HTTP PATCH请求进行更新
    QString jsonBody = QJsonDocument(requestBody).toJson(QJsonDocument::Compact);
    QString response = executeHttpRequest("PATCH", url, jsonBody, headers);

    // 第六步：检查网络请求结果
    if (response.isEmpty()) {
        handleError(NETWORK_ERROR_MSG, ErrorCode::NetworkError);
        return static_cast<int>(ErrorCode::NetworkError);
    }

    // 第七步：解析和验证API响应
    QJsonParseError parseError;
    QJsonObject responseObj = parseAndValidateResponse(response, parseError);
    if (responseObj.isEmpty()) {
        return static_cast<int>(ErrorCode::ApiError);  // 响应解析失败
    }

    // 第八步：确认更新操作成功
    qDebug() << "Device update successful";
    return static_cast<int>(ErrorCode::Success);
}

/**
 * @brief 网络数据接收槽函数
 * @param data 接收到的数据
 * @details 当网络适配器成功接收到HTTP响应数据时触发此槽函数：
 *          1. 保存响应数据到成员变量
 *          2. 标记请求成功状态
 *          3. 退出事件循环，使同步请求继续执行
 *          这是异步网络操作与同步API接口之间的桥梁
 */
void DeviceService::onNetworkDataReceived(const QString &data)
{
    // 保存接收到的响应数据
    m_lastResponse = data;
    
    // 标记请求成功完成
    m_requestSuccess = true;
    
    // 如果有事件循环在等待，则退出循环继续执行
    if (m_eventLoop && m_eventLoop->isRunning()) {
        m_eventLoop->quit();
    }
}

/**
 * @brief 网络错误槽函数
 * @param error 错误信息
 * @details 当网络适配器发生错误时触发此槽函数：
 *          1. 输出错误信息到控制台
 *          2. 清空响应数据并标记请求失败
 *          3. 退出事件循环，使同步请求能够处理错误
 *          确保网络错误能够被正确捕获和处理
 */
void DeviceService::onNetworkError(const QString &error)
{
    // 输出网络错误信息到控制台，便于调试
    qWarning() << "Network error:" << error;
    
    // 清空响应数据，确保不会使用无效数据
    m_lastResponse.clear();
    
    // 标记请求失败
    m_requestSuccess = false;
    
    // 如果有事件循环在等待，则退出循环处理错误
    if (m_eventLoop && m_eventLoop->isRunning()) {
        m_eventLoop->quit();
    }
}

/**
 * @brief 执行同步HTTP请求
 * @param method HTTP方法（GET、POST、PATCH等）
 * @param url 请求URL
 * @param jsonBody JSON请求体（可选）
 * @param headers 请求头（可选）
 * @return 响应数据，失败时返回空字符串
 * @details 这是一个通用的HTTP请求执行函数，支持多种HTTP方法：
 *          1. 配置HTTP适配器（请求头、请求体、服务器地址）
 *          2. 根据方法类型执行相应的HTTP请求
 *          3. 使用事件循环实现同步等待，避免阻塞主线程
 *          4. 设置超时机制防止请求无限等待
 *          5. 返回响应数据或空字符串（失败时）
 */
QString DeviceService::executeHttpRequest(const QString &method, const QString &url,
                                         const QString &jsonBody,
                                         const QMap<QString, QString> &headers)
{
    // 第一步：获取HTTP适配器实例
    HttpAdapter* httpAdapter = qobject_cast<HttpAdapter*>(m_networkMgr->getCurrentAdapter());
    if (!httpAdapter) {
        qWarning() << "HTTP adapter not available";
        return QString();
    }

    // 第二步：重置请求状态，准备新的请求
    m_lastResponse.clear();    // 清空上次的响应数据
    m_requestSuccess = false;  // 重置成功标志

    // 第三步：配置HTTP请求头
    for (auto it = headers.begin(); it != headers.end(); ++it) {
        httpAdapter->setHeader(it.key(), it.value());
    }

    // 第四步：设置JSON请求体（如果提供）
    if (!jsonBody.isEmpty()) {
        httpAdapter->setJsonBody(jsonBody);
    }

    // 第五步：解析URL并设置服务器地址
    QUrl qurl(url);
    // 构建基础URL（协议 + 主机名 + 端口）
    QString baseUrl = QString("%1://%2").arg(qurl.scheme()).arg(qurl.host());
    if (qurl.port() != -1) {
        baseUrl += ":" + QString::number(qurl.port());
    }
    httpAdapter->setServerAddress(baseUrl);

    // 第六步：提取请求路径和查询参数
    QString path = qurl.path();
    if (!qurl.query().isEmpty()) {
        path += "?" + qurl.query();
    }

    // 第七步：根据HTTP方法执行相应的请求
    bool requestStarted = false;
    if (method.toUpper() == "GET") {
        requestStarted = httpAdapter->get(path);
    } else if (method.toUpper() == "POST") {
        requestStarted = httpAdapter->post(path);
    } else if (method.toUpper() == "PATCH") {
        requestStarted = httpAdapter->patch(path);
    } else if (method.toUpper() == "PUT") {
        requestStarted = httpAdapter->put(path);
    } else if (method.toUpper() == "DELETE") {
        requestStarted = httpAdapter->deleteRequest(path);
    } else {
        qWarning() << "Unsupported HTTP method:" << method;
        return QString();
    }

    // 检查请求是否成功启动
    if (!requestStarted) {
        qWarning() << "Failed to start HTTP request";
        return QString();
    }

    // 第八步：使用事件循环实现同步等待
    QEventLoop eventLoop;
    m_eventLoop = &eventLoop;  // 保存事件循环指针，供槽函数使用
    
    // 第九步：设置超时定时器，防止请求无限等待
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);  // 单次触发
    QObject::connect(&timeoutTimer, &QTimer::timeout, [&eventLoop]() {
        eventLoop.quit();  // 超时时退出事件循环
    });
    timeoutTimer.start(REQUEST_TIMEOUT_MS);  // 启动超时定时器

    // 开始事件循环，等待网络响应或超时
    eventLoop.exec();
    
    // 第十步：清理资源
    m_eventLoop = nullptr;  // 清空事件循环指针
    timeoutTimer.stop();    // 停止定时器

    // 第十一步：返回结果
    if (m_requestSuccess) {
        return m_lastResponse;  // 请求成功，返回响应数据
    } else {
        return QString();       // 请求失败或超时，返回空字符串
    }
}

/**
 * @brief 添加新设备到飞书系统
 * @param info 设备信息结构体，包含新设备的所有必要信息
 * @return int 返回错误码，Success表示成功，其他值表示不同类型的错误
 * @details 这是添加新设备的核心接口函数：
 *          1. 参数验证：检查设备信息的完整性和有效性
 *          2. 身份认证：获取有效的飞书访问令牌
 *          3. 构建请求：创建飞书API添加请求
 *          4. 数据转换：将DeviceInfo转换为飞书API格式
 *          5. 网络通信：发送HTTP POST请求到飞书服务器
 *          6. 响应处理：解析响应并提取新设备ID
 *          7. 配置更新：可选的本地配置文件更新
 *          创建新的设备记录并在成功后更新本地XML配置文件
 */
int DeviceService::addDevice(const DeviceInfo &info)
{
    // 第一步：参数验证 - 检查设备信息的有效性
    if (!info.isValid()) {
        handleError(INVALID_INPUT_MSG, ErrorCode::InvalidInput);
        return static_cast<int>(ErrorCode::InvalidInput);
    }

    // 第二步：身份认证 - 获取有效的飞书访问令牌
    QString token = getValidToken();
    if (token.isEmpty()) {
        return static_cast<int>(ErrorCode::NetworkError);  // token获取失败
    }

    // 第三步：构建请求数据 - 将设备信息转换为飞书API格式
    QJsonObject recordObject = createDeviceRecord(info, true);  // true表示新设备添加操作
    QJsonObject requestBody;
    requestBody["record"] = recordObject;  // 飞书API要求将记录包装在record字段中

    // 第四步：准备HTTP请求
    QMap<QString, QString> headers = createStandardHeaders(token);
    QString jsonBody = QJsonDocument(requestBody).toJson(QJsonDocument::Compact);
    
    // 第五步：发送HTTP POST请求创建新设备记录
    QString responseStr = executeHttpRequest("POST", FEISHU_API_BASE_URL, jsonBody, headers);

    // 第六步：检查网络请求结果
    if (responseStr.isEmpty()) {
        handleError(NETWORK_ERROR_MSG, ErrorCode::NetworkError);
        return static_cast<int>(ErrorCode::NetworkError);
    }

    // 第七步：输出原始响应用于调试
    qDebug().noquote() << "Raw API Response:" << responseStr;
    
    // 第八步：解析和验证API响应
    QJsonParseError parseError;
    QJsonObject response = parseAndValidateResponse(responseStr, parseError);
    if (response.isEmpty()) {
        return static_cast<int>(ErrorCode::ApiError);  // 响应解析失败
    }

    // 第九步：提取新创建设备的ID
    QString id;
    if (response["code"].toString() == "0") {
        QJsonObject data = response["data"].toObject();
        id = data["id"].toString();
    }

    // 第十步：检查API操作结果并处理成功情况
    if (response.contains("code")) {
        qDebug() << "API Message:" << response["msg"].toString();
        if (response["msg"].toString() == "success") {
            // 更新本地XML配置文件，保存设备Token和ID
            // 注释掉的代码：write_Qtconfig_xml(CONFIG_PATH, info.token, id);
            // 可以在需要时启用本地配置文件同步功能
        }
    }

    return static_cast<int>(ErrorCode::Success);
}


