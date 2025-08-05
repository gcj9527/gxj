#ifndef NETWORKADAPTERMGR_H
#define NETWORKADAPTERMGR_H

#include <QObject>
#include <QString>
#include <QScopedPointer>
#include "INetworkAdapter.h"

/**
 * @brief 网络适配器管理器
 * 
 * 作为外部调用的统一入口，管理当前使用的网络适配器
 * 遵循单一职责原则：只负责适配器的管理和调度
 * 支持动态切换不同的网络协议适配器
 */
class NetworkAdapterMgr : public QObject
{
    Q_OBJECT
    
public:
    /**
     * @brief 获取管理器单例实例
     * @return 管理器实例指针
     */
    static NetworkAdapterMgr* getInstance();
    
    /**
     * @brief 设置当前使用的适配器类型
     * @param type 适配器类型（如"HTTP"等）
     * @return 设置是否成功
     */
    bool setAdapterType(const QString& type);
    
    /**
     * @brief 获取当前适配器类型
     * @return 当前适配器类型，如果没有设置则返回空字符串
     */
    QString getCurrentAdapterType() const;
    
    /**
     * @brief 设置服务器地址
     * @param address 服务器地址
     */
    void setServerAddress(const QString& address);
    
    /**
     * @brief 连接到服务器
     * @return 连接是否成功
     */
    bool connect();
    
    /**
     * @brief 断开连接
     */
    void disconnect();
    
    /**
     * @brief 发送数据
     * @param data 要发送的数据
     * @return 发送是否成功
     */
    bool sendData(const QString& data);
    
    /**
     * @brief 获取连接状态
     * @return 是否已连接
     */
    bool isConnected() const;
    
    /**
     * @brief 获取所有可用的适配器类型
     * @return 适配器类型列表
     */
    QStringList getAvailableAdapterTypes() const;
    
    /**
     * @brief 获取当前适配器实例
     * @return 当前适配器指针，如果没有设置则返回nullptr
     */
    INetworkAdapter* getCurrentAdapter() const;
    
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
    
    /**
     * @brief 适配器类型改变时发出的信号
     * @param oldType 旧的适配器类型
     * @param newType 新的适配器类型
     */
    void adapterTypeChanged(const QString& oldType, const QString& newType);
    
private slots:
    /**
     * @brief 处理适配器的数据接收信号
     * @param data 接收到的数据
     */
    void onDataReceived(const QString& data);
    
    /**
     * @brief 处理适配器的连接状态改变信号
     * @param connected 是否已连接
     */
    void onConnectionStateChanged(bool connected);
    
    /**
     * @brief 处理适配器的错误信号
     * @param error 错误信息
     */
    void onErrorOccurred(const QString& error);
    
private:
    explicit NetworkAdapterMgr(QObject *parent = nullptr);
    ~NetworkAdapterMgr();
    
    // 禁用拷贝构造和赋值操作
    NetworkAdapterMgr(const NetworkAdapterMgr&) = delete;
    NetworkAdapterMgr& operator=(const NetworkAdapterMgr&) = delete;
    
    /**
     * @brief 初始化所有适配器类型
     */
    void initializeAdapters();
    
    /**
     * @brief 连接当前适配器的信号
     */
    void connectAdapterSignals();
    
    /**
     * @brief 断开当前适配器的信号连接
     */
    void disconnectAdapterSignals();
    
    static NetworkAdapterMgr* s_instance;
    QScopedPointer<INetworkAdapter> m_currentAdapter;  // 当前使用的适配器
    QString m_currentType;  // 当前适配器类型
};

#endif // NETWORKADAPTERMGR_H