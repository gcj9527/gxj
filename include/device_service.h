#ifndef DEVICE_SERVICE_H
#define DEVICE_SERVICE_H

#include <QObject>
#include <QJsonObject>
#include "robot_shm.h"
#include "log_service.h"
#include "getFeishuToken.h"
#include "NetworkAdapterMgr.h"

// 设备信息结构体（移出类定义以便复用）
struct DeviceInfo {
    QString token;
    QString model;
    QString status;
    double beltSpeed;
    double workingHours;
    double powerOnTime;
    double lastPowerOnTime;

    // 添加校验方法
    bool isValid() const {
        return !token.isEmpty();
    }
};
enum class ErrorCode {
    InvalidInput,  // 确保包含你需要的枚举值
    AuthError,
    NetworkError,
    ApiError,
    Success,
    result
};
class DeviceService : public QObject
{
    Q_OBJECT  // 必須加上這一行才能使用信號和槽（signals & slots）

public:
    explicit DeviceService(QObject *parent = nullptr);

    QString getDevice(const QString& deviceId);

    // 更新设备信息
    int updateDevice(const DeviceInfo &info,const QString &id);

    int addDevice (const DeviceInfo &info);
   
signals:
    void errorOccurred(const QString &message);  // 確保這裡有正確聲明

private slots:
    void onNetworkDataReceived(const QString &data);
    void onNetworkError(const QString &error);

private:
    // 初始化相关函数
    void initializeServices();
    void setupNetworkConnections();
    
    // 通用辅助函数
    QString getValidToken();
    QMap<QString, QString> createStandardHeaders(const QString &token);
    QJsonObject createSelectFieldsRequest();
    QJsonObject createDeviceRecord(const DeviceInfo &info, bool isNewDevice);
    void handleError(const QString &errorMsg, ErrorCode errorCode);
    QJsonObject parseAndValidateResponse(const QString &response, QJsonParseError &parseError);
    
    /**
     * @brief 执行同步HTTP请求
     * @param method HTTP方法（GET、POST、PATCH等）
     * @param url 请求URL
     * @param jsonBody JSON请求体（可选）
     * @param headers 请求头（可选）
     * @return 响应数据，失败时返回空字符串
     */
    QString executeHttpRequest(const QString &method, const QString &url, 
                              const QString &jsonBody = QString(),
                              const QMap<QString, QString> &headers = QMap<QString, QString>());
    
    Log_service logService;
    getFeishuToken *m_feishuTokenService = nullptr;
    NetworkAdapterMgr *m_networkMgr = nullptr;
    
    // 用于同步等待网络响应的变量
    QEventLoop *m_eventLoop = nullptr;
    QString m_lastResponse;
    bool m_requestSuccess = false;

};

#endif // DEVICE_SERVICE_H
