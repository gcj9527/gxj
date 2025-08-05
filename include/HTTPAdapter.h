#ifndef HTTPADAPTER_H
#define HTTPADAPTER_H

#include "INetworkAdapter.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QMap>
#include <QVariant>
#include <QJsonObject>
#include <functional>

/**
 * @brief HTTP网络适配器
 * 
 * 实现基于HTTP协议的网络通信
 * 遵循单一职责原则：只负责HTTP协议的网络通信
 * 遵循开闭原则：可以扩展但不需要修改基类接口
 */
class HttpAdapter : public INetworkAdapter
{
    Q_OBJECT
    
public:
    explicit HttpAdapter(QObject *parent = nullptr);
    ~HttpAdapter() override;
    
    // 实现INetworkAdapter接口
    void setServerAddress(const QString& address) override;
    bool connect() override;
    void disconnect() override;
    bool sendData(const QString& data) override;
    bool isConnected() const override;
    QString getAdapterType() const override;
    
    /**
     * @brief 设置请求超时时间
     * @param timeout 超时时间（毫秒）
     */
    void setTimeout(int timeout);
    
    /**
     * @brief 添加请求头
     * @param name 请求头名称
     * @param value 请求头值
     */
    void setHeader(const QString& name, const QString& value);
    
    /**
     * @brief 添加多个请求头
     * @param headers 请求头映射
     */
    void setHeaders(const QMap<QString, QString>& headers);
    
    /**
     * @brief 设置请求参数
     * @param name 参数名
     * @param value 参数值
     */
    void setParam(const QString& name, const QVariant& value);
    
    /**
     * @brief 设置多个请求参数
     * @param params 参数映射
     */
    void setParams(const QMap<QString, QVariant>& params);
    
    /**
     * @brief 设置JSON请求体
     * @param json JSON字符串
     */
    void setJsonBody(const QString& json);
    
    /**
     * @brief 设置JSON请求体
     * @param jsonObject JSON对象
     */
    void setJsonBody(const QJsonObject& jsonObject);
    
    /**
     * @brief 执行GET请求
     * @param path 请求路径（相对于服务器地址）
     * @return 请求是否成功发起
     */
    bool get(const QString& path = "");
    
    /**
     * @brief 执行POST请求
     * @param path 请求路径（相对于服务器地址）
     * @return 请求是否成功发起
     */
    bool post(const QString& path = "");
    
    /**
     * @brief 执行PUT请求
     * @param path 请求路径（相对于服务器地址）
     * @return 请求是否成功发起
     */
    bool put(const QString& path = "");
    
    /**
     * @brief 执行DELETE请求
     * @param path 请求路径（相对于服务器地址）
     * @return 请求是否成功发起
     */
    bool deleteRequest(const QString& path = "");
    
    /**
     * @brief 执行PATCH请求
     * @param path 请求路径（相对于服务器地址）
     * @return 请求是否成功发起
     */
    bool patch(const QString& path = "");
    
    /**
     * @brief 取消当前请求
     */
    void cancelRequest();
    
    /**
     * @brief 获取最后一次响应的状态码
     * @return HTTP状态码
     */
    int getLastStatusCode() const;
    
    /**
     * @brief 获取最后一次响应的内容类型
     * @return 内容类型
     */
    QString getLastContentType() const;
    
private slots:
    /**
     * @brief 处理请求完成
     */
    void onRequestFinished();
    
    /**
     * @brief 处理请求错误
     * @param error 网络错误
     */
    void onRequestError(QNetworkReply::NetworkError error);
    
    /**
     * @brief 处理请求超时
     */
    void onRequestTimeout();
    
private:
    /**
     * @brief 构建完整的URL
     * @param path 请求路径
     * @return 完整URL
     */
    QString buildUrl(const QString& path) const;
    
    /**
     * @brief 构建查询字符串
     * @return 查询字符串
     */
    QString buildQueryString() const;
    
    /**
     * @brief 构建表单数据
     * @return 表单数据
     */
    QByteArray buildFormData() const;
    
    /**
     * @brief 创建网络请求对象
     * @param url 请求URL
     * @return 网络请求对象
     */
    QNetworkRequest createRequest(const QString& url) const;
    
    /**
     * @brief 执行HTTP请求
     * @param method HTTP方法
     * @param path 请求路径
     * @return 请求是否成功发起
     */
    bool executeRequest(const QString& method, const QString& path);
    
    /**
     * @brief 获取网络错误描述
     * @param error 网络错误
     * @return 错误描述
     */
    QString getNetworkErrorString(QNetworkReply::NetworkError error) const;
    
    /**
     * @brief 清理当前请求
     */
    void cleanupRequest();
    
    QNetworkAccessManager* m_networkManager;  // 网络访问管理器
    QNetworkReply* m_currentReply;  // 当前请求回复
    QTimer* m_timeoutTimer;  // 超时定时器
    
    QString m_serverAddress;  // 服务器地址
    int m_timeout;  // 请求超时时间
    bool m_connected;  // 连接状态
    
    QMap<QString, QString> m_headers;  // 请求头
    QMap<QString, QVariant> m_params;  // 请求参数
    QString m_jsonBody;  // JSON请求体
    
    int m_lastStatusCode;  // 最后一次响应状态码
    QString m_lastContentType;  // 最后一次响应内容类型
};

#endif // HTTPADAPTER_H