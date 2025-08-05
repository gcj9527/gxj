#ifndef NETWORKADAPTERFACTORY_H
#define NETWORKADAPTERFACTORY_H

#include <QString>
#include <QHash>
#include <functional>
#include "INetworkAdapter.h"

/**
 * @brief 网络适配器工厂类
 * 
 * 使用工厂模式创建不同类型的网络适配器
 * 遵循开闭原则：新增适配器类型时无需修改现有代码
 * 遵循单一职责原则：只负责适配器的创建和管理
 */
class NetworkAdapterFactory
{
public:
    // 适配器创建函数类型定义
    using AdapterCreator = std::function<INetworkAdapter*()>;
    
    /**
     * @brief 获取工厂单例实例
     * @return 工厂实例指针
     */
    static NetworkAdapterFactory* getInstance();
    
    /**
     * @brief 注册适配器创建函数
     * @param type 适配器类型名称
     * @param creator 创建函数
     */
    void registerAdapter(const QString& type, AdapterCreator creator);
    
    /**
     * @brief 创建指定类型的适配器
     * @param type 适配器类型名称
     * @return 适配器实例指针，如果类型不存在则返回nullptr
     */
    INetworkAdapter* createAdapter(const QString& type);
    
    /**
     * @brief 获取所有已注册的适配器类型
     * @return 适配器类型列表
     */
    QStringList getAvailableTypes() const;
    
    /**
     * @brief 检查指定类型是否已注册
     * @param type 适配器类型名称
     * @return 是否已注册
     */
    bool isTypeRegistered(const QString& type) const;
    
private:
    NetworkAdapterFactory() = default;
    ~NetworkAdapterFactory() = default;
    
    // 禁用拷贝构造和赋值操作
    NetworkAdapterFactory(const NetworkAdapterFactory&) = delete;
    NetworkAdapterFactory& operator=(const NetworkAdapterFactory&) = delete;
    
    // 存储适配器类型和对应的创建函数
    QHash<QString, AdapterCreator> m_creators;
    
    static NetworkAdapterFactory* s_instance;
};

#endif // NETWORKADAPTERFACTORY_H