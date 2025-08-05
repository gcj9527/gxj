#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include "robot_shm.h"
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QVariant>
#include <QJsonArray>
#include <QJsonObject>
#include <QEventLoop>

/**
 * @brief 数据库管理器类
 * 
 * 负责数据库操作和与飞书API的数据同步
 * 遵循单一职责原则：专注于数据管理和同步功能
 * 遵循开闭原则：可扩展新的数据源而不修改现有代码
 */
class DatabaseManager : public QObject
{
    Q_OBJECT
    
public:
    /**
     * @brief 类型数据结构
     */
    struct TypeData {
        QString id;
        int classItem;
        QString type;
        int num;
        int lastNum;
        QDateTime time;
    };

    /**
     * @brief 在线数据结构
     */
    struct OnlineData {
        int id;
        int classItem;
        int num;
        QString type;
    };

    /**
     * @brief 错误代码枚举
     */
    enum class ErrorCode {
        Success,        // 成功
        InvalidInput,   // 无效输入
        AuthError,      // 认证错误
        NetworkError,   // 网络错误
        ApiError        // API错误
    };

public:
    /**
     * @brief 获取单例实例
     * @return DatabaseManager单例引用
     */
    static DatabaseManager& instance();
    
    /**
     * @brief 批量发送数据到飞书
     * @param dataList 要发送的数据列表
     * @param deviceId 设备ID
     * @return 错误代码
     */
    ErrorCode sendBatchToFeishu(const QList<OnlineData> &dataList, const QString &deviceId);

private:
    /**
     * @brief 私有构造函数（单例模式）
     */
    explicit DatabaseManager(QObject *parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~DatabaseManager() = default;
    
    // 禁用拷贝构造和赋值操作
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    
    /**
     * @brief 转换为飞书API格式
     * @param dataList 数据列表
     * @param deviceId 设备ID
     * @return JSON数组
     */
    QJsonArray convertToFeishuFormat(const QList<OnlineData> &dataList, const QString &deviceId);
    
    /**
     * @brief 通过NetworkAdapterMgr发送HTTP请求
     * @param requestData 请求数据
     * @param token 认证令牌
     * @return 错误代码
     */
    ErrorCode sendHttpRequest(const QJsonObject &requestData, const QString &token);
    
private slots:
    /**
     * @brief 处理网络数据接收
     * @param data 接收到的数据
     */
    void onDataReceived(const QString& data);
    
    /**
     * @brief 处理网络错误
     * @param error 错误信息
     */
    void onNetworkError(const QString& error);
    
private:
    QEventLoop* m_eventLoop;        // 事件循环指针
    ErrorCode m_lastErrorCode;      // 最后的错误代码
    QString m_lastResponse;         // 最后的响应数据
    
    // 飞书API配置
    static const QString FEISHU_API_URL;
};

#endif // DATABASEMANAGER_H