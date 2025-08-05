#ifndef INETWORKADAPTER_H
#define INETWORKADAPTER_H

#include <QString>
#include <QObject>

/**
 * @brief 网络适配器抽象接口
 * 
 * 定义了所有网络适配器必须实现的基本接口
 * 遵循开闭原则：对扩展开放，对修改关闭
 * 遵循单一职责原则：只负责定义网络通信的基本契约
 */
class INetworkAdapter : public QObject
{
    Q_OBJECT
    
public:
    explicit INetworkAdapter(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~INetworkAdapter() = default;
    
    /**
     * @brief 设置服务器地址
     * @param address 服务器地址（格式根据具体协议而定）
     */
    virtual void setServerAddress(const QString& address) = 0;
    
    /**
     * @brief 连接到服务器
     * @return 连接是否成功
     */
    virtual bool connect() = 0;
    
    /**
     * @brief 断开连接
     */
    virtual void disconnect() = 0;
    
    /**
     * @brief 发送数据
     * @param data 要发送的数据
     * @return 发送是否成功
     */
    virtual bool sendData(const QString& data) = 0;
    
    /**
     * @brief 获取连接状态
     * @return 是否已连接
     */
    virtual bool isConnected() const = 0;
    
    /**
     * @brief 获取适配器类型名称
     * @return 适配器类型
     */
    virtual QString getAdapterType() const = 0;
    
signals:
    /**
     * @brief 接收到数据时发出的信号
     * @param data 接收到的数据
     */
    void dataReceived(const QString& data);
    
    /**
     * @brief 连接状态改变时发出的信号
     * @param connected 是否已连接
     */
    void connectionStateChanged(bool connected);
    
    /**
     * @brief 发生错误时发出的信号
     * @param error 错误信息
     */
    void errorOccurred(const QString& error);
};

#endif // INETWORKADAPTER_H