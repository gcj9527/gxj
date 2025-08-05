# NetworkAdapterFactory.cpp 使用说明文档

## 概述

`NetworkAdapterFactory.cpp` 是网络适配器工厂的核心实现文件，采用单例模式和工厂模式设计，负责网络适配器的注册、创建和管理。该工厂类提供了灵活的适配器扩展机制，支持运行时动态注册新的适配器类型，并确保适配器创建过程的安全性和可靠性。

## 设计模式

### 🏗️ 单例模式 (Singleton Pattern)
```cpp
static NetworkAdapterFactory* getInstance();
```
- 确保全局只有一个工厂实例
- 提供全局访问点
- 线程安全的实例创建
- 延迟初始化策略

### 🏭 工厂模式 (Factory Pattern)
- 封装对象创建逻辑
- 支持多种适配器类型
- 运行时动态注册
- 统一的创建接口

## 文件结构

### 📁 依赖文件
```cpp
#include "NetworkAdapterFactory.h"  // 工厂类头文件
#include <QDebug>                   // Qt调试输出
```

### 🔗 核心成员变量
```cpp
static NetworkAdapterFactory* s_instance;           // 单例实例
QMap<QString, AdapterCreator> m_creators;          // 适配器创建函数映射
```

### 📝 类型定义
```cpp
using AdapterCreator = std::function<INetworkAdapter*()>;
```
- 适配器创建函数类型
- 支持Lambda表达式和函数指针
- 返回INetworkAdapter指针

## 核心功能实现

### 🏗️ 单例管理

#### 获取实例
```cpp
NetworkAdapterFactory* NetworkAdapterFactory::getInstance()
```

**功能说明**:
- 实现线程安全的单例模式
- 延迟初始化，首次调用时创建实例
- 返回全局唯一的工厂实例

**实现特点**:
- **延迟创建**: 只有在首次调用时才创建实例
- **内存管理**: 实例生命周期由程序管理
- **全局访问**: 提供统一的访问入口

**使用示例**:
```cpp
// 获取工厂实例
NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
```

### 📋 适配器注册

#### 注册适配器类型
```cpp
void NetworkAdapterFactory::registerAdapter(const QString& type, AdapterCreator creator)
```

**参数说明**:
- `type`: 适配器类型名称（如"HTTP", "TCP", "UDP"）
- `creator`: 适配器创建函数

**功能说明**:
- 注册新的适配器类型
- 支持Lambda表达式和函数指针
- 提供完整的参数验证
- 支持类型覆盖（会发出警告）

**验证流程**:
1. **类型检查**: 验证适配器类型不为空
2. **创建函数检查**: 验证创建函数不为空
3. **重复检查**: 检查类型是否已存在
4. **注册存储**: 将创建函数存储到映射表
5. **日志记录**: 输出注册成功信息

**调试输出**:
```
⚠️ 适配器类型不能为空
⚠️ 适配器创建函数不能为空
⚠️ 适配器类型已存在，将被覆盖: HTTP
✅ 适配器类型注册成功: HTTP
```

**注册示例**:
```cpp
// 使用Lambda表达式注册
factory->registerAdapter("HTTP", []() -> INetworkAdapter* {
    return new HttpAdapter();
});

// 使用函数指针注册
factory->registerAdapter("TCP", createTcpAdapter);

// 使用std::bind注册
factory->registerAdapter("UDP", std::bind(&UdpAdapterFactory::create, this));
```

### 🏭 适配器创建

#### 创建适配器实例
```cpp
INetworkAdapter* NetworkAdapterFactory::createAdapter(const QString& type)
```

**参数说明**:
- `type`: 要创建的适配器类型

**功能说明**:
- 根据类型创建对应的适配器实例
- 提供完整的异常处理
- 返回INetworkAdapter接口指针
- 创建失败时返回nullptr

**创建流程**:
1. **类型验证**: 检查适配器类型是否已注册
2. **异常捕获**: 使用try-catch处理创建异常
3. **实例创建**: 调用对应的创建函数
4. **结果验证**: 检查创建结果是否有效
5. **日志记录**: 输出创建状态信息

**异常处理**:
- **std::exception**: 捕获标准异常并记录详细信息
- **未知异常**: 捕获所有其他异常类型
- **空指针检查**: 验证创建函数返回值

**返回值**:
- 成功: 有效的INetworkAdapter指针
- 失败: nullptr

**调试输出**:
```
⚠️ 未注册的适配器类型: UNKNOWN
✅ 适配器创建成功: HTTP
⚠️ 适配器创建失败: HTTP
❌ 创建适配器时发生异常: HTTP, 异常信息: Out of memory
❌ 创建适配器时发生未知异常: HTTP
```

**使用示例**:
```cpp
// 创建HTTP适配器
INetworkAdapter* httpAdapter = factory->createAdapter("HTTP");
if (httpAdapter) {
    // 使用适配器
    httpAdapter->connect();
} else {
    qWarning() << "HTTP适配器创建失败";
}
```

### 📊 查询功能

#### 获取可用适配器类型
```cpp
QStringList NetworkAdapterFactory::getAvailableTypes() const
```

**功能说明**:
- 返回所有已注册的适配器类型列表
- 用于动态发现可用的适配器
- 支持UI界面的类型选择

**返回值**: 包含所有已注册类型的QStringList

**使用示例**:
```cpp
// 获取所有可用类型
QStringList types = factory->getAvailableTypes();
qDebug() << "可用适配器类型:" << types;

// 遍历所有类型
for (const QString& type : types) {
    qDebug() << "支持的适配器:" << type;
}
```

#### 检查类型是否已注册
```cpp
bool NetworkAdapterFactory::isTypeRegistered(const QString& type) const
```

**参数说明**:
- `type`: 要检查的适配器类型

**功能说明**:
- 检查指定类型是否已注册
- 用于创建前的预检查
- 避免无效的创建尝试

**返回值**:
- `true`: 类型已注册
- `false`: 类型未注册

**使用示例**:
```cpp
// 检查类型是否支持
if (factory->isTypeRegistered("HTTP")) {
    qDebug() << "HTTP适配器已注册";
    INetworkAdapter* adapter = factory->createAdapter("HTTP");
} else {
    qWarning() << "HTTP适配器未注册";
}
```

## 使用示例

### 基本使用流程

```cpp
#include "NetworkAdapterFactory.h"
#include "HttpAdapter.h"
#include "TcpAdapter.h"

// 1. 获取工厂实例
NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();

// 2. 注册适配器类型
factory->registerAdapter("HTTP", []() -> INetworkAdapter* {
    return new HttpAdapter();
});

factory->registerAdapter("TCP", []() -> INetworkAdapter* {
    return new TcpAdapter();
});

// 3. 查看可用类型
QStringList availableTypes = factory->getAvailableTypes();
qDebug() << "可用适配器类型:" << availableTypes;

// 4. 创建适配器实例
INetworkAdapter* httpAdapter = factory->createAdapter("HTTP");
if (httpAdapter) {
    qDebug() << "HTTP适配器创建成功";
    // 使用适配器...
    delete httpAdapter; // 记得释放内存
}

// 5. 检查类型支持
if (factory->isTypeRegistered("UDP")) {
    INetworkAdapter* udpAdapter = factory->createAdapter("UDP");
} else {
    qDebug() << "UDP适配器未注册";
}
```

### 在NetworkAdapterMgr中的使用

```cpp
// NetworkAdapterMgr.cpp 中的使用示例
void NetworkAdapterMgr::initializeAdapters()
{
    // 获取工厂实例
    NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
    
    // 注册HTTP适配器
    factory->registerAdapter("HTTP", []() -> INetworkAdapter* {
        return new HttpAdapter();
    });
    
    // 输出已注册的适配器类型
    QStringList types = factory->getAvailableTypes();
    qDebug() << "网络适配器类型注册完成:" << types;
}

bool NetworkAdapterMgr::setAdapterType(const QString& type)
{
    NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
    
    // 检查类型是否已注册
    if (!factory->isTypeRegistered(type)) {
        qWarning() << "未知的适配器类型:" << type;
        return false;
    }
    
    // 创建新的适配器实例
    INetworkAdapter* newAdapter = factory->createAdapter(type);
    if (!newAdapter) {
        qWarning() << "创建适配器失败:" << type;
        return false;
    }
    
    // 设置新适配器
    m_currentAdapter.reset(newAdapter);
    m_currentType = type;
    
    return true;
}
```

### 动态适配器注册

```cpp
class AdapterRegistry
{
public:
    static void registerAllAdapters() {
        NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
        
        // 注册HTTP适配器
        factory->registerAdapter("HTTP", createHttpAdapter);
        
        // 注册TCP适配器
        factory->registerAdapter("TCP", createTcpAdapter);
        
        // 注册UDP适配器
        factory->registerAdapter("UDP", createUdpAdapter);
        
        // 注册WebSocket适配器
        factory->registerAdapter("WebSocket", []() -> INetworkAdapter* {
            return new WebSocketAdapter();
        });
        
        qDebug() << "所有适配器注册完成";
    }
    
private:
    static INetworkAdapter* createHttpAdapter() {
        return new HttpAdapter();
    }
    
    static INetworkAdapter* createTcpAdapter() {
        return new TcpAdapter();
    }
    
    static INetworkAdapter* createUdpAdapter() {
        return new UdpAdapter();
    }
};

// 在应用程序启动时注册所有适配器
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 注册所有适配器类型
    AdapterRegistry::registerAllAdapters();
    
    // 应用程序逻辑...
    
    return app.exec();
}
```

### 插件式适配器加载

```cpp
class PluginAdapterLoader
{
public:
    static void loadAdapterPlugins(const QString& pluginDir) {
        NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
        
        QDir dir(pluginDir);
        QStringList filters;
        filters << "*adapter*.dll"; // Windows
        
        QFileInfoList pluginFiles = dir.entryInfoList(filters, QDir::Files);
        
        for (const QFileInfo& fileInfo : pluginFiles) {
            loadAdapterPlugin(fileInfo.absoluteFilePath(), factory);
        }
    }
    
private:
    static void loadAdapterPlugin(const QString& pluginPath, 
                                 NetworkAdapterFactory* factory) {
        QLibrary library(pluginPath);
        
        if (library.load()) {
            // 获取插件注册函数
            typedef void (*RegisterAdapterFunc)(NetworkAdapterFactory*);
            RegisterAdapterFunc registerFunc = 
                (RegisterAdapterFunc)library.resolve("registerAdapter");
            
            if (registerFunc) {
                registerFunc(factory);
                qDebug() << "插件加载成功:" << pluginPath;
            } else {
                qWarning() << "插件注册函数未找到:" << pluginPath;
            }
        } else {
            qWarning() << "插件加载失败:" << pluginPath;
        }
    }
};
```

### 适配器创建的错误处理

```cpp
class SafeAdapterCreator
{
public:
    static INetworkAdapter* createAdapterSafely(const QString& type) {
        NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
        
        // 检查类型是否注册
        if (!factory->isTypeRegistered(type)) {
            qWarning() << "适配器类型未注册:" << type;
            return nullptr;
        }
        
        // 尝试创建适配器
        INetworkAdapter* adapter = factory->createAdapter(type);
        if (!adapter) {
            qWarning() << "适配器创建失败:" << type;
            return nullptr;
        }
        
        // 验证适配器接口
        if (!validateAdapter(adapter)) {
            qWarning() << "适配器验证失败:" << type;
            delete adapter;
            return nullptr;
        }
        
        qDebug() << "适配器创建并验证成功:" << type;
        return adapter;
    }
    
private:
    static bool validateAdapter(INetworkAdapter* adapter) {
        // 基本接口验证
        if (!adapter) return false;
        
        // 可以添加更多验证逻辑
        // 例如：检查必要的方法是否可用
        
        return true;
    }
};
```

## 调试信息

### 🔍 调试输出格式

#### 注册阶段
```
⚠️ 适配器类型不能为空
⚠️ 适配器创建函数不能为空
⚠️ 适配器类型已存在，将被覆盖: HTTP
✅ 适配器类型注册成功: HTTP
```

#### 创建阶段
```
⚠️ 未注册的适配器类型: UNKNOWN
✅ 适配器创建成功: HTTP
⚠️ 适配器创建失败: HTTP
❌ 创建适配器时发生异常: HTTP, 异常信息: Out of memory
❌ 创建适配器时发生未知异常: HTTP
```

#### 查询阶段
```
可用适配器类型: ("HTTP", "TCP", "UDP")
HTTP适配器已注册: true
UDP适配器未注册: false
```

### 🔧 调试技巧

1. **启用详细日志**: 确保qDebug()输出可见
2. **检查注册状态**: 使用getAvailableTypes()查看已注册类型
3. **验证创建函数**: 确保创建函数返回有效指针
4. **异常监控**: 关注异常信息定位问题
5. **内存检查**: 验证适配器对象的内存管理

## 性能优化

### 🚀 内存管理
- **延迟创建**: 单例实例延迟初始化
- **智能指针**: 建议使用智能指针管理适配器生命周期
- **对象池**: 可实现适配器对象池减少创建开销

### ⚡ 创建优化
- **缓存机制**: 可缓存常用适配器实例
- **预创建**: 应用启动时预创建常用适配器
- **异常处理**: 高效的异常捕获和处理

### 📊 查询优化
- **哈希映射**: QMap提供O(log n)查询性能
- **类型缓存**: 缓存类型检查结果
- **批量操作**: 支持批量适配器创建

## 扩展开发

### 添加新适配器类型

```cpp
// 1. 实现INetworkAdapter接口
class CustomAdapter : public INetworkAdapter {
public:
    bool connect() override {
        // 自定义连接逻辑
        return true;
    }
    
    void disconnect() override {
        // 自定义断开逻辑
    }
    
    bool sendData(const QString& data) override {
        // 自定义数据发送逻辑
        return true;
    }
    
    bool isConnected() const override {
        // 自定义连接状态检查
        return true;
    }
};

// 2. 注册新适配器类型
NetworkAdapterFactory* factory = NetworkAdapterFactory::getInstance();
factory->registerAdapter("CUSTOM", []() -> INetworkAdapter* {
    return new CustomAdapter();
});

// 3. 使用新适配器
INetworkAdapter* adapter = factory->createAdapter("CUSTOM");
```

### 实现适配器配置

```cpp
class ConfigurableAdapterFactory : public NetworkAdapterFactory
{
public:
    void registerAdapterWithConfig(const QString& type, 
                                  AdapterCreator creator,
                                  const QJsonObject& config) {
        registerAdapter(type, creator);
        m_configs[type] = config;
    }
    
    INetworkAdapter* createAdapterWithConfig(const QString& type) {
        INetworkAdapter* adapter = createAdapter(type);
        if (adapter && m_configs.contains(type)) {
            configureAdapter(adapter, m_configs[type]);
        }
        return adapter;
    }
    
private:
    void configureAdapter(INetworkAdapter* adapter, const QJsonObject& config) {
        // 根据配置设置适配器参数
        if (config.contains("timeout")) {
            // adapter->setTimeout(config["timeout"].toInt());
        }
        if (config.contains("retries")) {
            // adapter->setRetries(config["retries"].toInt());
        }
    }
    
    QMap<QString, QJsonObject> m_configs;
};
```

### 实现适配器版本管理

```cpp
struct AdapterInfo {
    QString type;
    QString version;
    AdapterCreator creator;
    QStringList dependencies;
};

class VersionedAdapterFactory : public NetworkAdapterFactory
{
public:
    void registerAdapterWithVersion(const AdapterInfo& info) {
        if (validateDependencies(info.dependencies)) {
            registerAdapter(info.type, info.creator);
            m_adapterInfos[info.type] = info;
        }
    }
    
    QString getAdapterVersion(const QString& type) const {
        if (m_adapterInfos.contains(type)) {
            return m_adapterInfos[type].version;
        }
        return QString();
    }
    
private:
    bool validateDependencies(const QStringList& dependencies) {
        for (const QString& dep : dependencies) {
            if (!isTypeRegistered(dep)) {
                qWarning() << "依赖的适配器类型未注册:" << dep;
                return false;
            }
        }
        return true;
    }
    
    QMap<QString, AdapterInfo> m_adapterInfos;
};
```

## 注意事项

### ⚠️ 线程安全
- 单例实例创建是线程安全的
- 适配器注册应在单线程中进行
- 适配器创建可以在多线程中调用
- 建议在应用启动时完成所有注册

### 🔒 内存管理
- 工厂不负责适配器实例的生命周期管理
- 调用者需要负责删除创建的适配器实例
- 建议使用智能指针自动管理内存
- 避免内存泄漏和重复删除

### 🛡️ 异常安全
- 所有创建操作都有异常保护
- 异常信息会被记录到日志
- 创建失败时返回nullptr
- 不会抛出异常到调用者

### 📋 最佳实践

1. **早期注册**: 在应用启动时注册所有适配器类型
2. **类型验证**: 创建前检查类型是否已注册
3. **异常处理**: 始终检查创建结果是否为nullptr
4. **内存管理**: 使用智能指针管理适配器生命周期
5. **日志记录**: 利用调试输出进行问题诊断
6. **接口一致**: 确保所有适配器实现相同的接口
7. **配置管理**: 考虑适配器的配置需求

## 相关文件

- `NetworkAdapterFactory.h`: 工厂类声明头文件
- `INetworkAdapter.h`: 适配器接口定义
- `NetworkAdapterMgr.h/cpp`: 适配器管理器（使用工厂）
- `HttpAdapter.h/cpp`: HTTP适配器实现
- `NETWORK_ADAPTER_MGR_USAGE.md`: 适配器管理器文档
- `HTTP_ADAPTER_README.md`: HTTP适配器详细文档

## 版本历史

- **v1.0.0**: 初始版本
  - 单例模式实现
  - 基本的适配器注册和创建功能
  - 完整的异常处理
  - 类型查询功能
  - 详细的调试输出
  - 线程安全的设计