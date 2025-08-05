#include "NetworkAdapterFactory.h"
#include <QDebug>

/**
 * @file NetworkAdapterFactory.cpp
 * @brief 网络适配器工厂类实现文件
 * 
 * 该文件实现了NetworkAdapterFactory类，采用单例模式和工厂模式
 * 提供网络适配器的注册、创建和管理功能
 * 
 * @author gxj
 * @date 2024
 */

// 静态成员初始化 - 单例模式的实例指针
NetworkAdapterFactory* NetworkAdapterFactory::s_instance = nullptr;

/**
 * @brief 获取NetworkAdapterFactory的单例实例
 * 
 * 使用懒汉式单例模式，在首次调用时创建实例
 * 注意：此实现不是线程安全的，如需线程安全请添加互斥锁
 * 
 * @return NetworkAdapterFactory* 工厂类的单例实例指针
 */
NetworkAdapterFactory* NetworkAdapterFactory::getInstance()
{
    if (!s_instance) {
        s_instance = new NetworkAdapterFactory();
    }
    return s_instance;
}

/**
 * @brief 注册网络适配器创建函数
 * 
 * 将指定类型的适配器创建函数注册到工厂中
 * 支持运行时动态注册，如果类型已存在则会覆盖原有注册
 * 
 * @param type 适配器类型名称，不能为空
 * @param creator 适配器创建函数，返回INetworkAdapter*指针
 * 
 * @note 如果类型已存在，会输出警告信息并覆盖原有注册
 * @note 创建函数通常是Lambda表达式或函数指针
 */
void NetworkAdapterFactory::registerAdapter(const QString& type, AdapterCreator creator)
{
    // 参数验证：检查类型名称是否为空
    if (type.isEmpty()) {
        qWarning() << "适配器类型不能为空";
        return;
    }
    
    // 参数验证：检查创建函数是否有效
    if (!creator) {
        qWarning() << "适配器创建函数不能为空";
        return;
    }
    
    // 检查是否已存在相同类型的注册
    if (m_creators.contains(type)) {
        qWarning() << "适配器类型已存在，将被覆盖:" << type;
    }
    
    // 注册适配器创建函数
    m_creators[type] = creator;
    qDebug() << "适配器类型注册成功:" << type;
}

/**
 * @brief 创建指定类型的网络适配器实例
 * 
 * 根据注册的类型名称创建对应的网络适配器实例
 * 包含完整的异常处理机制，确保创建过程的安全性
 * 
 * @param type 要创建的适配器类型名称
 * @return INetworkAdapter* 创建成功返回适配器指针，失败返回nullptr
 * 
 * @note 调用者负责管理返回的适配器实例的生命周期
 * @note 如果创建过程中发生异常，会记录错误日志并返回nullptr
 */
INetworkAdapter* NetworkAdapterFactory::createAdapter(const QString& type)
{
    // 检查适配器类型是否已注册
    if (!m_creators.contains(type)) {
        qWarning() << "未注册的适配器类型:" << type;
        return nullptr;
    }
    
    try {
        // 调用注册的创建函数创建适配器实例
        INetworkAdapter* adapter = m_creators[type]();
        
        // 验证创建结果并记录日志
        if (adapter) {
            qDebug() << "适配器创建成功:" << type;
        } else {
            qWarning() << "适配器创建失败:" << type;
        }
        return adapter;
    } catch (const std::exception& e) {
        // 捕获标准异常并记录详细信息
        qCritical() << "创建适配器时发生异常:" << type << ", 异常信息:" << e.what();
        return nullptr;
    } catch (...) {
        // 捕获所有其他异常
        qCritical() << "创建适配器时发生未知异常:" << type;
        return nullptr;
    }
}

/**
 * @brief 获取所有已注册的适配器类型列表
 * 
 * 返回当前工厂中所有已注册的适配器类型名称
 * 可用于动态查询可用的适配器类型
 * 
 * @return QStringList 包含所有已注册类型名称的字符串列表
 */
QStringList NetworkAdapterFactory::getAvailableTypes() const
{
    return m_creators.keys();
}

/**
 * @brief 检查指定类型的适配器是否已注册
 * 
 * 用于验证某个适配器类型是否可用
 * 在创建适配器之前可以先调用此方法进行检查
 * 
 * @param type 要检查的适配器类型名称
 * @return bool true表示已注册，false表示未注册
 */
bool NetworkAdapterFactory::isTypeRegistered(const QString& type) const
{
    return m_creators.contains(type);
}