#ifndef LOG_SERVICE_H
#define LOG_SERVICE_H

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

// 前向声明
class getFeishuToken;

// 配置文件路径常量
#define CONFIG_PATH "TypeCfg.xml"

/**
 * @brief 日志服务类
 * 
 * 负责将设备日志上传到飞书API的服务类。
 * 该类封装了日志上传的完整流程，包括：
 * 1. 从配置文件读取设备ID
 * 2. 构建符合飞书API格式的JSON请求体
 * 3. 获取飞书访问令牌
 * 4. 发送HTTP POST请求到飞书API
 * 5. 处理API响应结果
 */
class Log_service : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父对象指针，用于Qt对象树管理
     */
    explicit Log_service(QObject *parent = nullptr);

    /**
     * @brief 上传日志到飞书API
     * @param logText 要上传的日志内容文本
     * @param timestamp 时间戳（当前版本未使用，预留参数）
     * 
     * 该方法执行完整的日志上传流程：
     * 1. 从XML配置文件中读取设备ID
     * 2. 构建包含日志内容和设备信息的JSON对象
     * 3. 调用sendRequest方法发送到飞书API
     */
    void uploadLog(const QString &logText, qint64 timestamp = 0);

private:
    /**
     * @brief 发送HTTP请求到飞书API
     * @param requestBody 要发送的JSON请求体
     * 
     * 该方法负责：
     * 1. 创建网络请求管理器
     * 2. 获取飞书访问令牌
     * 3. 设置请求头和URL
     * 4. 发送POST请求
     * 5. 同步等待响应并处理结果
     */
    void sendRequest(const QJsonObject &requestBody);
    
    getFeishuToken *authService;  // 飞书认证服务实例

signals:
    /**
     * @brief 日志上传成功信号
     * @param recordId 飞书API返回的记录ID
     */
    void logUploadSuccess(const QString &recordId);

    /**
     * @brief 日志上传失败信号
     * @param errorMessage 错误信息描述
     */
    void logUploadError(const QString &errorMessage);
};

#endif // LOG_SERVICE_H
