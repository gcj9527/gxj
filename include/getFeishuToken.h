#ifndef GETFEISHUTOKEN_H
#define GETFEISHUTOKEN_H

#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QDebug>
#include <QString>
#include <QDateTime>
#include "NetworkAdapterMgr.h"

/**
 * @brief 飞书令牌获取服务类
 * 
 * 负责获取和管理飞书API访问令牌
 * 遵循单一职责原则：只负责飞书认证相关功能
 * 遵循开闭原则：可以扩展认证功能但不修改现有接口
 */
class getFeishuToken : public QObject
{
    Q_OBJECT
    
public:
    /**
     * @brief 飞书令牌获取服务构造函数
     * @param parent 父对象指针
     */
    explicit getFeishuToken(QObject *parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~getFeishuToken() = default;
    
    /**
     * @brief 获取访问令牌
     * @return 返回有效的访问令牌，如果获取失败则返回空字符串
     */
    QString getToken();
    
    /**
     * @brief 刷新访问令牌
     * 向飞书API发送请求获取新的访问令牌
     */
    void refreshToken();
    
    /**
     * @brief 获取当前令牌
     * @return 当前存储的令牌
     */
    QString getCurrentToken() const { return currentToken; }
    
    /**
     * @brief 检查令牌是否有效
     * @return 令牌是否为空
     */
    bool isTokenValid() const { return !currentToken.isEmpty(); }
    
signals:
    /**
     * @brief 令牌更新成功信号
     * @param token 新的访问令牌
     */
    void tokenUpdated(const QString& token);
    
    /**
     * @brief 令牌获取错误信号
     * @param errorMessage 错误信息
     */
    void tokenError(const QString& errorMessage);
    
private slots:
    /**
     * @brief 处理网络适配器接收到的数据
     * @param data 接收到的响应数据
     */
    void onDataReceived(const QString& data);
    
    /**
     * @brief 处理网络适配器错误
     * @param error 错误信息
     */
    void onNetworkError(const QString& error);
    
private:
    NetworkAdapterMgr* networkMgr;   // 网络适配器管理器
    QString currentToken;            // 当前访问令牌
    QDateTime tokenExpireTime;       // 令牌过期时间
    QEventLoop* eventLoop;           // 事件循环指针
    
    // 飞书API配置
    static const QString API_ENDPOINT;     // API端点
    static const QString CLIENT_ID;        // 客户端ID
    static const QString CLIENT_SECRET;    // 客户端密钥
};

#endif // GETFEISHUTOKEN_H