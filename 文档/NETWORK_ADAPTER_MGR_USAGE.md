# NetworkAdapterMgr.cpp 使用说明文档

## 概述

`NetworkAdapterMgr.cpp` 是网络适配器管理器的核心实现文件，采用单例模式设计，负责管理和协调不同类型的网络适配器。该类提供了统一的网络通信接口，支持动态切换适配器类型，并实现了完整的信号槽机制。

## 设计模式

### 🏗️ 单例模式 (Singleton Pattern)
```cpp
static NetworkAdapterMgr* getInstance();
```
- 确保全局只有一个NetworkAdapterMgr实例
- 提供全局访问点
- 线程安全的实例创建

### 🔧 工厂模式 (Factory Pattern)
- 通过NetworkAdapterFactory创建具体的适配器实例
- 支持运行时动态注册新的适配器类型
- 解耦适配器创建和使用逻辑

## 文件结构

### 📁 依赖文件
```cpp
#include "NetworkAdapterMgr.h"     // 管理器头文件
#include "NetworkAdapterFactory.h"  // 适配器工厂
#include "HttpAdapter.h"            // HTTP适配器
#include <QDebug>                   // Qt调试输出
```

### 🔗 核心成员变量
```cpp
static NetworkAdapterMgr* s_instance;           // 单例实例
QScopedPointer<INetworkAdapter> m_currentAdapter; // 当前适配器
QString m_currentType;                          // 当前适配器类型
```

## 核心功能实现

### 🏗️ 构造与析构

#### 构造函数
```cpp
NetworkAdapterMgr::NetworkAdapterMgr(QObject *parent)
    : QObject(parent)
    , m_currentAdapter(nullptr)
    , m_currentType("")
```

**功能说明**:
- 初始化成员变量
- 调用 `initializeAdapters()` 注册适配器类型
- 设置父对象关系

#### 析构函数
```cpp
NetworkAdapterMgr::~NetworkAdapterMgr()
```

**功能说明**:
- 检查当前适配器连接状态
- 自动断开活动连接
- 清理资源

### 🔧 适配器管理

#### 初始化适配器
```cpp
void NetworkAdapterMgr::initializeAdapters()
```

**功能说明**:
- 获取NetworkAdapterFactory实例
- 注册HTTP适配器类型
- 输出已注册的适配器类型列表

**注册过程**:
```cpp
factory->registerAdapter("HTTP", []() -> INetworkAdapter* {
    return new HttpAdapter();
});
```

#### 设置适配器类型
```cpp
bool NetworkAdapterMgr::setAdapterType(const QString& type)
```

**参数说明**:
- `type`: 适配器类型名称（如"HTTP"）

**执行流程**:
1. **类型检查**: 验证是否为已注册的适配器类型
2. **重复检查**: 如果类型未改变，直接返回成功
3. **断开连接**: 断开当前适配器的连接和信号
4. **创建适配器**: 通过工厂创建新的适配器实例
5. **信号连接**: 连接新适配器的信号槽
6. **状态更新**: 更新当前类型并发出切换信号

**返回值**:
- `true`: 设置成功
- `false`: 设置失败（未知类型或创建失败）

### 🌐 网络连接管理

#### 设置服务器地址
```cpp
void NetworkAdapterMgr::setServerAddress(const QString& address)
```

**功能说明**:
- 设置目标服务器地址
- 委托给当前适配器处理
- 输出调试信息

#### 建立连接
```cpp
bool NetworkAdapterMgr::connect()
```

**功能说明**:
- 检查适配器是否已设置
- 调用当前适配器的连接方法
- 输出连接尝试信息

**返回值**:
- `true`: 连接成功
- `false`: 连接失败或无适配器

#### 断开连接
```cpp
void NetworkAdapterMgr::disconnect()
```

**功能说明**:
- 断开当前适配器的连接
- 输出断开信息
- 安全检查适配器存在性

### 📡 数据传输

#### 发送数据
```cpp
bool NetworkAdapterMgr::sendData(const QString& data)
```

**参数说明**:
- `data`: 要发送的数据字符串

**功能说明**:
- 委托给当前适配器发送数据
- 输出数据摘要（前100字符）
- 错误检查和处理

**返回值**:
- `true`: 发送成功
- `false`: 发送失败或无适配器

### 📊 状态查询

#### 获取连接状态
```cpp
bool NetworkAdapterMgr::isConnected() const
```

**返回值**:
- `true`: 已连接
- `false`: 未连接或无适配器

#### 获取当前适配器类型
```cpp
QString NetworkAdapterMgr::getCurrentAdapterType() const
```

**返回值**: 当前适配器类型字符串

#### 获取可用适配器类型
```cpp
QStringList NetworkAdapterMgr::getAvailableAdapterTypes() const
```

**返回值**: 所有已注册的适配器类型列表

#### 获取当前适配器实例
```cpp
INetworkAdapter* NetworkAdapterMgr::getCurrentAdapter() const
```

**返回值**: 当前适配器指针（可能为nullptr）

## 信号槽机制

### 📡 发出的信号

#### 数据接收信号
```cpp
void dataReceived(const QString& data)
```
- 当适配器接收到数据时发出
- 转发适配器的数据接收信号

#### 连接状态改变信号
```cpp
void connectionStateChanged(bool connected)
```
- 当连接状态发生变化时发出
- 参数表示新的连接状态

#### 错误发生信号
```cpp
void errorOccurred(const QString& error)
```
- 当发生错误时发出
- 包含详细的错误描述信息

#### 适配器类型改变信号
```cpp
void adapterTypeChanged(const QString& oldType, const QString& newType)
```
- 当适配器类型切换时发出
- 包含旧类型和新类型信息

### 🔗 信号连接管理

#### 连接适配器信号
```cpp
void NetworkAdapterMgr::connectAdapterSignals()
```

**连接的信号**:
- `dataReceived` → `onDataReceived`
- `connectionStateChanged` → `onConnectionStateChanged`
- `errorOccurred` → `onErrorOccurred`

#### 断开适配器信号
```cpp
void NetworkAdapterMgr::disconnectAdapterSignals()
```

**功能说明**:
- 断开当前适配器的所有信号连接
- 防止信号泄漏和重复连接

### 📥 信号处理槽函数

#### 数据接收处理
```cpp
void NetworkAdapterMgr::onDataReceived(const QString& data)
```
- 输出接收到的数据摘要
- 转发数据接收信号

#### 连接状态处理
```cpp
void NetworkAdapterMgr::onConnectionStateChanged(bool connected)
```
- 输出连接状态变化信息
- 转发连接状态信号

#### 错误处理
```cpp
void NetworkAdapterMgr::onErrorOccurred(const QString& error)
```
- 输出错误警告信息
- 转发错误信号

## 使用示例

### 基本使用流程

```cpp
#include "NetworkAdapterMgr.h"

// 1. 获取管理器实例
NetworkAdapterMgr* manager = NetworkAdapterMgr::getInstance();

// 2. 连接信号槽
connect(manager, &NetworkAdapterMgr::dataReceived, 
        [](const QString& data) {
    qDebug() << "收到数据:" << data;
});

connect(manager, &NetworkAdapterMgr::connectionStateChanged,
        [](bool connected) {
    qDebug() << "连接状态:" << (connected ? "已连接" : "已断开");
});

connect(manager, &NetworkAdapterMgr::errorOccurred,
        [](const QString& error) {
    qWarning() << "网络错误:" << error;
});

// 3. 设置适配器类型
if (!manager->setAdapterType("HTTP")) {
    qCritical() << "设置HTTP适配器失败";
    return;
}

// 4. 设置服务器地址
manager->setServerAddress("https://api.example.com");

// 5. 建立连接
if (manager->connect()) {
    qDebug() << "连接成功";
} else {
    qWarning() << "连接失败";
}

// 6. 发送数据
if (manager->sendData("Hello, Server!")) {
    qDebug() << "数据发送成功";
} else {
    qWarning() << "数据发送失败";
}

// 7. 断开连接
manager->disconnect();
```

### HTTP适配器专用功能

```cpp
// 获取HTTP适配器实例
INetworkAdapter* adapter = manager->getCurrentAdapter();
HttpAdapter* httpAdapter = qobject_cast<HttpAdapter*>(adapter);

if (httpAdapter) {
    // 设置HTTP请求头
    httpAdapter->setHeader("Content-Type", "application/json");
    httpAdapter->setHeader("Authorization", "Bearer token");
    
    // 设置JSON请求体
    QJsonObject jsonBody;
    jsonBody["key"] = "value";
    httpAdapter->setJsonBody(jsonBody);
    
    // 发送POST请求
    if (httpAdapter->post()) {
        qDebug() << "POST请求发送成功";
    }
}
```

### 动态切换适配器

```cpp
// 检查可用的适配器类型
QStringList availableTypes = manager->getAvailableAdapterTypes();
qDebug() << "可用适配器类型:" << availableTypes;

// 切换到不同的适配器类型
if (manager->setAdapterType("TCP")) {
    qDebug() << "已切换到TCP适配器";
    // 重新配置连接参数
    manager->setServerAddress("192.168.1.100:8080");
}
```

### 错误处理最佳实践

```cpp
class NetworkHandler : public QObject
{
    Q_OBJECT
    
public:
    NetworkHandler() {
        manager = NetworkAdapterMgr::getInstance();
        setupConnections();
    }
    
private slots:
    void handleError(const QString& error) {
        qWarning() << "网络错误:" << error;
        
        // 实现重连逻辑
        if (error.contains("连接超时")) {
            QTimer::singleShot(5000, this, &NetworkHandler::reconnect);
        }
    }
    
    void reconnect() {
        if (!manager->isConnected()) {
            qDebug() << "尝试重新连接...";
            manager->connect();
        }
    }
    
private:
    void setupConnections() {
        connect(manager, &NetworkAdapterMgr::errorOccurred,
                this, &NetworkHandler::handleError);
    }
    
    NetworkAdapterMgr* manager;
};
```

## 调试信息

### 🔍 调试输出格式

#### 适配器管理
```
网络适配器类型注册完成: ("HTTP")
适配器类型未改变: HTTP
适配器类型已切换: "" -> HTTP
```

#### 连接管理
```
服务器地址已设置: https://api.example.com
尝试连接服务器，使用适配器: HTTP
断开服务器连接
```

#### 数据传输
```
发送数据: Hello, Server!
管理器收到数据: {"status":"success","data":"response"}
```

#### 状态变化
```
连接状态改变: 已连接
连接状态改变: 已断开
```

### ⚠️ 警告和错误信息

#### 适配器错误
```
未知的适配器类型: UNKNOWN
创建适配器失败: HTTP
没有设置适配器类型
```

#### 网络错误
```
适配器错误: 连接超时
适配器错误: 服务器不可达
```

## 性能优化

### 🚀 内存管理
- 使用 `QScopedPointer` 自动管理适配器生命周期
- 及时断开信号连接防止内存泄漏
- 单例模式减少对象创建开销

### ⚡ 连接优化
- 避免频繁的适配器类型切换
- 复用现有连接
- 实现连接池机制（扩展功能）

### 📊 信号优化
- 使用Lambda表达式简化信号连接
- 避免不必要的信号转发
- 实现信号过滤机制

## 扩展开发

### 添加新适配器类型

```cpp
// 1. 创建新的适配器类
class TcpAdapter : public INetworkAdapter {
    // 实现接口方法
};

// 2. 在initializeAdapters中注册
factory->registerAdapter("TCP", []() -> INetworkAdapter* {
    return new TcpAdapter();
});

// 3. 使用新适配器
manager->setAdapterType("TCP");
```

### 实现连接池

```cpp
class ConnectionPool {
public:
    INetworkAdapter* getConnection(const QString& type);
    void returnConnection(INetworkAdapter* adapter);
    
private:
    QMap<QString, QQueue<INetworkAdapter*>> m_pools;
};
```

### 添加配置管理

```cpp
class NetworkConfig {
public:
    void loadFromFile(const QString& configFile);
    QString getDefaultAdapterType() const;
    QMap<QString, QString> getAdapterSettings(const QString& type) const;
};
```

## 注意事项

### ⚠️ 线程安全
- 单例实例创建是线程安全的
- 适配器操作应在主线程中进行
- 信号槽连接自动处理线程间通信

### 🔒 资源管理
- 析构函数自动清理连接
- 使用智能指针管理适配器生命周期
- 及时断开不需要的信号连接

### 🛡️ 错误处理
- 所有公共方法都有错误检查
- 通过信号机制报告错误
- 提供详细的错误描述信息

### 📋 最佳实践
1. **初始化检查**: 确保适配器类型设置成功
2. **连接验证**: 发送数据前检查连接状态
3. **错误监听**: 始终连接错误信号进行处理
4. **资源清理**: 应用退出前断开所有连接
5. **日志记录**: 利用调试输出进行问题诊断

## 相关文件

- `NetworkAdapterMgr.h`: 类声明头文件
- `NetworkAdapterFactory.h/cpp`: 适配器工厂
- `INetworkAdapter.h`: 适配器接口定义
- `HttpAdapter.h/cpp`: HTTP适配器实现
- `HTTP_ADAPTER_README.md`: HTTP适配器详细文档

## 版本历史

- **v1.0.0**: 初始版本
  - 单例模式实现
  - HTTP适配器支持
  - 完整的信号槽机制
  - 动态适配器切换
  - 错误处理和调试支持