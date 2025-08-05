#include "HTTPAdapter.h"
#include <QDebug>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QHttpMultiPart>

HttpAdapter::HttpAdapter(QObject *parent)
    : INetworkAdapter(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_currentReply(nullptr)
    , m_timeoutTimer(new QTimer(this))
    , m_timeout(30000)  // 默认30秒超时
    , m_connected(false)
    , m_lastStatusCode(0)
{
    // 设置超时定时器
    m_timeoutTimer->setSingleShot(true);
    QObject::connect(m_timeoutTimer, &QTimer::timeout,
            this, &HttpAdapter::onRequestTimeout);
}

HttpAdapter::~HttpAdapter()
{
    cancelRequest();
}

void HttpAdapter::setServerAddress(const QString& address)
{
    m_serverAddress = address;
    
    // 确保地址以http://或https://开头
    if (!m_serverAddress.startsWith("http://") && !m_serverAddress.startsWith("https://")) {
        m_serverAddress = "http://" + m_serverAddress;
    }
    
    // 移除末尾的斜杠
    if (m_serverAddress.endsWith("/")) {
        m_serverAddress.chop(1);
    }
    
    qDebug() << "HTTP服务器地址已设置:" << m_serverAddress;
}

bool HttpAdapter::connect()
{
    if (m_serverAddress.isEmpty()) {
        qWarning() << "HTTP服务器地址未设置";
        emit errorOccurred("HTTP服务器地址未设置");
        return false;
    }
    
    // HTTP是无连接协议，这里只是标记为已连接状态
    m_connected = true;
    qDebug() << "HTTP适配器已连接到:" << m_serverAddress;
    emit connectionStateChanged(true);
    return true;
}

void HttpAdapter::disconnect()
{
    cancelRequest();
    m_connected = false;
    qDebug() << "HTTP适配器已断开连接";
    emit connectionStateChanged(false);
}

bool HttpAdapter::sendData(const QString& data)
{
    // 将数据作为JSON发送POST请求
    setJsonBody(data);
    return post();
}

bool HttpAdapter::isConnected() const
{
    return m_connected;
}

QString HttpAdapter::getAdapterType() const
{
    return "HTTP";
}

void HttpAdapter::setTimeout(int timeout)
{
    m_timeout = timeout;
    qDebug() << "HTTP请求超时时间设置为:" << timeout << "毫秒";
}

void HttpAdapter::setHeader(const QString& name, const QString& value)
{
    m_headers[name] = value;
    qDebug() << "HTTP请求头已设置:" << name << "=" << value;
}

void HttpAdapter::setHeaders(const QMap<QString, QString>& headers)
{
    m_headers = headers;
    qDebug() << "HTTP请求头已批量设置，共" << headers.size() << "个";
}

void HttpAdapter::setParam(const QString& name, const QVariant& value)
{
    m_params[name] = value;
    qDebug() << "HTTP请求参数已设置:" << name << "=" << value.toString();
}

void HttpAdapter::setParams(const QMap<QString, QVariant>& params)
{
    m_params = params;
    qDebug() << "HTTP请求参数已批量设置，共" << params.size() << "个";
}

void HttpAdapter::setJsonBody(const QString& json)
{
    m_jsonBody = json;
    qDebug() << "HTTP JSON请求体已设置，长度:" << json.length();
}

void HttpAdapter::setJsonBody(const QJsonObject& jsonObject)
{
    QJsonDocument doc(jsonObject);
    m_jsonBody = doc.toJson(QJsonDocument::Compact);
    qDebug() << "HTTP JSON请求体已设置（从QJsonObject），长度:" << m_jsonBody.length();
}

bool HttpAdapter::get(const QString& path)
{
    return executeRequest("GET", path);
}

bool HttpAdapter::post(const QString& path)
{
    return executeRequest("POST", path);
}

bool HttpAdapter::put(const QString& path)
{
    return executeRequest("PUT", path);
}

bool HttpAdapter::deleteRequest(const QString& path)
{
    return executeRequest("DELETE", path);
}

bool HttpAdapter::patch(const QString& path)
{
    return executeRequest("PATCH", path);
}

void HttpAdapter::cancelRequest()
{
    if (m_currentReply) {
        qDebug() << "取消HTTP请求";
        m_timeoutTimer->stop();
        m_currentReply->abort();
        cleanupRequest();
    }
}

int HttpAdapter::getLastStatusCode() const
{
    return m_lastStatusCode;
}

QString HttpAdapter::getLastContentType() const
{
    return m_lastContentType;
}

QString HttpAdapter::buildUrl(const QString& path) const
{
    QString url = m_serverAddress;
    
    if (!path.isEmpty()) {
        if (!path.startsWith("/")) {
            url += "/";
        }
        url += path;
    }
    
    return url;
}

QString HttpAdapter::buildQueryString() const
{
    if (m_params.isEmpty()) {
        return QString();
    }
    
    QUrlQuery query;
    for (auto it = m_params.begin(); it != m_params.end(); ++it) {
        query.addQueryItem(it.key(), it.value().toString());
    }
    
    return query.toString();
}

QByteArray HttpAdapter::buildFormData() const
{
    if (m_params.isEmpty()) {
        return QByteArray();
    }
    
    QUrlQuery query;
    for (auto it = m_params.begin(); it != m_params.end(); ++it) {
        query.addQueryItem(it.key(), it.value().toString());
    }
    
    return query.toString(QUrl::FullyEncoded).toUtf8();
}

QNetworkRequest HttpAdapter::createRequest(const QString& url) const
{
    QNetworkRequest request;
    request.setUrl(QUrl(url));
    
    // 设置默认请求头
    request.setHeader(QNetworkRequest::UserAgentHeader, "HttpAdapter/1.0");
    
    // 设置自定义请求头
    for (auto it = m_headers.begin(); it != m_headers.end(); ++it) {
        request.setRawHeader(it.key().toUtf8(), it.value().toUtf8());
    }
    
    return request;
}

bool HttpAdapter::executeRequest(const QString& method, const QString& path)
{
    if (!isConnected()) {
        qWarning() << "HTTP适配器未连接";
        emit errorOccurred("HTTP适配器未连接");
        return false;
    }
    
    // 取消之前的请求
    cancelRequest();
    
    QString url = buildUrl(path);
    
    // 对于GET请求，将参数添加到URL中
    if (method == "GET" && !m_params.isEmpty()) {
        QString queryString = buildQueryString();
        if (!queryString.isEmpty()) {
            url += "?" + queryString;
        }
    }
    
    QNetworkRequest request = createRequest(url);
    
    qDebug() << "执行HTTP" << method << "请求:" << url;
    
    // 根据请求方法执行相应的操作
    if (method == "GET") {
        m_currentReply = m_networkManager->get(request);
    }
    else if (method == "POST") {
        QByteArray data;
        if (!m_jsonBody.isEmpty()) {
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
            data = m_jsonBody.toUtf8();
        } else {
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
            data = buildFormData();
        }
        m_currentReply = m_networkManager->post(request, data);
    }
    else if (method == "PUT") {
        QByteArray data;
        if (!m_jsonBody.isEmpty()) {
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
            data = m_jsonBody.toUtf8();
        } else {
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
            data = buildFormData();
        }
        m_currentReply = m_networkManager->put(request, data);
    }
    else if (method == "DELETE") {
        m_currentReply = m_networkManager->deleteResource(request);
    }
    else if (method == "PATCH") {
        QByteArray data;
        if (!m_jsonBody.isEmpty()) {
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
            data = m_jsonBody.toUtf8();
        } else {
            request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
            data = buildFormData();
        }
        m_currentReply = m_networkManager->sendCustomRequest(request, "PATCH", data);
    }
    else {
        qWarning() << "不支持的HTTP方法:" << method;
        emit errorOccurred(QString("不支持的HTTP方法: %1").arg(method));
        return false;
    }
    
    if (!m_currentReply) {
        qWarning() << "创建HTTP请求失败";
        emit errorOccurred("创建HTTP请求失败");
        return false;
    }
    
    // 连接信号
    QObject::connect(m_currentReply, &QNetworkReply::finished,
            this, &HttpAdapter::onRequestFinished);
    QObject::connect(m_currentReply, QOverload<QNetworkReply::NetworkError>::of(&QNetworkReply::error),
            this, &HttpAdapter::onRequestError);
    
    // 启动超时定时器
    m_timeoutTimer->start(m_timeout);
    
    return true;
}

void HttpAdapter::onRequestFinished()
{
    if (!m_currentReply) {
        return;
    }
    
    m_timeoutTimer->stop();
    
    // 获取响应信息
    m_lastStatusCode = m_currentReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    m_lastContentType = m_currentReply->header(QNetworkRequest::ContentTypeHeader).toString();
    
    QByteArray responseData = m_currentReply->readAll();
    QString responseString = QString::fromUtf8(responseData);
    
    qDebug() << "HTTP请求完成，状态码:" << m_lastStatusCode << "，数据长度:" << responseData.size();
    
    // 检查是否有错误
    if (m_currentReply->error() == QNetworkReply::NoError) {
        emit dataReceived(responseString);
    } else {
        QString errorString = getNetworkErrorString(m_currentReply->error());
        qWarning() << "HTTP请求错误:" << errorString;
        emit errorOccurred(QString("HTTP请求错误: %1 (状态码: %2)").arg(errorString).arg(m_lastStatusCode));
    }
    
    cleanupRequest();
}

void HttpAdapter::onRequestError(QNetworkReply::NetworkError error)
{
    if (!m_currentReply) {
        return;
    }
    
    m_timeoutTimer->stop();
    
    QString errorString = getNetworkErrorString(error);
    QString detailError = m_currentReply->errorString();
    
    qWarning() << "HTTP网络错误:" << errorString << "，详细信息:" << detailError;
    emit errorOccurred(QString("HTTP网络错误: %1 (%2)").arg(errorString, detailError));
    
    cleanupRequest();
}

void HttpAdapter::onRequestTimeout()
{
    qWarning() << "HTTP请求超时";
    
    if (m_currentReply) {
        m_currentReply->abort();
    }
    
    emit errorOccurred("HTTP请求超时");
    cleanupRequest();
}

QString HttpAdapter::getNetworkErrorString(QNetworkReply::NetworkError error) const
{
    switch (error) {
    case QNetworkReply::NoError:
        return "无错误";
    case QNetworkReply::ConnectionRefusedError:
        return "连接被拒绝";
    case QNetworkReply::RemoteHostClosedError:
        return "远程主机关闭连接";
    case QNetworkReply::HostNotFoundError:
        return "主机未找到";
    case QNetworkReply::TimeoutError:
        return "请求超时";
    case QNetworkReply::OperationCanceledError:
        return "操作被取消";
    case QNetworkReply::SslHandshakeFailedError:
        return "SSL握手失败";
    case QNetworkReply::TemporaryNetworkFailureError:
        return "临时网络故障";
    case QNetworkReply::NetworkSessionFailedError:
        return "网络会话失败";
    case QNetworkReply::BackgroundRequestNotAllowedError:
        return "后台请求不被允许";
    case QNetworkReply::TooManyRedirectsError:
        return "重定向次数过多";
    case QNetworkReply::InsecureRedirectError:
        return "不安全的重定向";
    case QNetworkReply::ProxyConnectionRefusedError:
        return "代理连接被拒绝";
    case QNetworkReply::ProxyConnectionClosedError:
        return "代理连接关闭";
    case QNetworkReply::ProxyNotFoundError:
        return "代理未找到";
    case QNetworkReply::ProxyTimeoutError:
        return "代理超时";
    case QNetworkReply::ProxyAuthenticationRequiredError:
        return "代理需要身份验证";
    case QNetworkReply::ContentAccessDenied:
        return "内容访问被拒绝";
    case QNetworkReply::ContentOperationNotPermittedError:
        return "内容操作不被允许";
    case QNetworkReply::ContentNotFoundError:
        return "内容未找到";
    case QNetworkReply::AuthenticationRequiredError:
        return "需要身份验证";
    case QNetworkReply::ContentReSendError:
        return "内容重发错误";
    case QNetworkReply::ContentConflictError:
        return "内容冲突";
    case QNetworkReply::ContentGoneError:
        return "内容已消失";
    case QNetworkReply::InternalServerError:
        return "内部服务器错误";
    case QNetworkReply::OperationNotImplementedError:
        return "操作未实现";
    case QNetworkReply::ServiceUnavailableError:
        return "服务不可用";
    case QNetworkReply::ProtocolUnknownError:
        return "未知协议";
    case QNetworkReply::ProtocolInvalidOperationError:
        return "协议无效操作";
    case QNetworkReply::UnknownNetworkError:
        return "未知网络错误";
    case QNetworkReply::UnknownProxyError:
        return "未知代理错误";
    case QNetworkReply::UnknownContentError:
        return "未知内容错误";
    case QNetworkReply::ProtocolFailure:
        return "协议失败";
    case QNetworkReply::UnknownServerError:
        return "未知服务器错误";
    default:
        return "未知错误";
    }
}

void HttpAdapter::cleanupRequest()
{
    if (m_currentReply) {
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    }
    
    // 清理请求数据
    m_params.clear();
    m_jsonBody.clear();
    // 注意：不清理headers，因为它们可能需要在多个请求中重用
}