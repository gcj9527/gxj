#include "NetworkAdapterMgr.h"
#include "NetworkAdapterFactory.h"
#include "HttpAdapter.h"
#include <QDebug>

// 静态成员初始化
NetworkAdapterMgr* NetworkAdapterMgr::s_instance = nullptr;

NetworkAdapterMgr::NetworkAdapterMgr(QObject *parent)
    : QObject(parent)
    , m_currentAdapter(nullptr)
    , m_currentType("")
{
    // 初始化所有适配器类型
    initializeAdapters();
}

NetworkAdapterMgr::~NetworkAdapterMgr()
{
    if (m_currentAdapter && m_currentAdapter->isConnected()) {
        m_currentAdapter->disconnect();
    }
}

NetworkAdapterMgr* NetworkAdapterMgr::getInstance()
{
    if (!s_instance) {
        s_instance = new NetworkAdapterMgr();
    }
    return s_instance;
}

void NetworkAdapterMgr::initializeAdapters()
{
    NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
    
    // 注册HTTP适配器
    factory->registerAdapter("HTTP", []() -> INetworkAdapter* {
        return new HttpAdapter();
    });
    
    qDebug() << "网络适配器类型注册完成:" << factory->getAvailableTypes();
}

bool NetworkAdapterMgr::setAdapterType(const QString& type)
{
    if (type == m_currentType) {
        qDebug() << "适配器类型未改变:" << type;
        return true;
    }
    
    NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
    if (!factory->isTypeRegistered(type)) {
        qWarning() << "未知的适配器类型:" << type;
        emit errorOccurred(QString("未知的适配器类型: %1").arg(type));
        return false;
    }
    
    // 断开当前适配器的连接
    if (m_currentAdapter) {
        if (m_currentAdapter->isConnected()) {
            m_currentAdapter->disconnect();
        }
        disconnectAdapterSignals();
    }
    
    // 创建新的适配器
    QString oldType = m_currentType;
    INetworkAdapter* newAdapter = factory->createAdapter(type);
    if (!newAdapter) {
        qCritical() << "创建适配器失败:" << type;
        emit errorOccurred(QString("创建适配器失败: %1").arg(type));
        return false;
    }
    
    m_currentAdapter.reset(newAdapter);
    m_currentType = type;
    
    // 连接新适配器的信号
    connectAdapterSignals();
    
    qDebug() << "适配器类型已切换:" << oldType << "->" << type;
    emit adapterTypeChanged(oldType, type);
    
    return true;
}

QString NetworkAdapterMgr::getCurrentAdapterType() const
{
    return m_currentType;
}

void NetworkAdapterMgr::setServerAddress(const QString& address)
{
    if (!m_currentAdapter) {
        qWarning() << "没有设置适配器类型";
        emit errorOccurred("没有设置适配器类型");
        return;
    }
    
    m_currentAdapter->setServerAddress(address);
    qDebug() << "服务器地址已设置:" << address;
}

bool NetworkAdapterMgr::connect()
{
    if (!m_currentAdapter) {
        qWarning() << "没有设置适配器类型";
        emit errorOccurred("没有设置适配器类型");
        return false;
    }
    
    qDebug() << "尝试连接服务器，使用适配器:" << m_currentType;
    return m_currentAdapter->connect();
}

void NetworkAdapterMgr::disconnect()
{
    if (!m_currentAdapter) {
        qWarning() << "没有设置适配器类型";
        return;
    }
    
    qDebug() << "断开服务器连接";
    m_currentAdapter->disconnect();
}

bool NetworkAdapterMgr::sendData(const QString& data)
{
    if (!m_currentAdapter) {
        qWarning() << "没有设置适配器类型";
        emit errorOccurred("没有设置适配器类型");
        return false;
    }
    
    qDebug() << "发送数据:" << data.left(100) << (data.length() > 100 ? "..." : "");
    return m_currentAdapter->sendData(data);
}

bool NetworkAdapterMgr::isConnected() const
{
    if (!m_currentAdapter) {
        return false;
    }
    
    return m_currentAdapter->isConnected();
}

QStringList NetworkAdapterMgr::getAvailableAdapterTypes() const
{
    NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
    return factory->getAvailableTypes();
}

INetworkAdapter* NetworkAdapterMgr::getCurrentAdapter() const
{
    return m_currentAdapter.data();
}

void NetworkAdapterMgr::connectAdapterSignals()
{
    if (!m_currentAdapter) {
        return;
    }
    
    QObject::connect(m_currentAdapter.data(), &INetworkAdapter::dataReceived,
                     this, &NetworkAdapterMgr::onDataReceived);
    QObject::connect(m_currentAdapter.data(), &INetworkAdapter::connectionStateChanged,
                     this, &NetworkAdapterMgr::onConnectionStateChanged);
    QObject::connect(m_currentAdapter.data(), &INetworkAdapter::errorOccurred,
                     this, &NetworkAdapterMgr::onErrorOccurred);
}

void NetworkAdapterMgr::disconnectAdapterSignals()
{
    if (!m_currentAdapter) {
        return;
    }
    
    QObject::disconnect(m_currentAdapter.data(), nullptr, this, nullptr);
}

void NetworkAdapterMgr::onDataReceived(const QString& data)
{
    qDebug() << "管理器收到数据:" << data.left(100) << (data.length() > 100 ? "..." : "");
    emit dataReceived(data);
}

void NetworkAdapterMgr::onConnectionStateChanged(bool connected)
{
    qDebug() << "连接状态改变:" << (connected ? "已连接" : "已断开");
    emit connectionStateChanged(connected);
}

void NetworkAdapterMgr::onErrorOccurred(const QString& error)
{
    qWarning() << "适配器错误:" << error;
    emit errorOccurred(error);
}