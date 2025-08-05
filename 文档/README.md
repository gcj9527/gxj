# 网络适配层 (Network Adapter Layer)

基于Qt/C++的网络适配层设计，采用"接口＋工厂＋策略"模式，支持多种网络协议的统一管理和动态切换。

## 架构设计

```
+----------------------+
|   NetworkAdapterMgr  |   ← 外部调用入口
+----------+-----------+
           |
+----------v-----------+
|  INetworkAdapter     |   ← 抽象接口（纯虚类）
+----+-----+-----+-----+
     |           |
+----+------+ +--+--------------+
|HTTPAdapter| | TCPAdapter      |   ...还有 MQTTAdapter 等
+-----------+ +-----------------+
```

## 设计原则

- **开闭原则**: 对扩展开放，对修改关闭。新增协议适配器无需修改现有代码。
- **单一职责原则**: 每个类只负责一个特定的功能。
- **依赖倒置原则**: 高层模块不依赖低层模块，都依赖于抽象。

## 支持的协议

1. **HTTP适配器** - 支持HTTP/HTTPS协议，包括GET、POST、PUT、DELETE等方法

## 快速开始

### 编译项目

```bash
qmake NetworkAdapter.pro
make
```

### 基本使用

```cpp
#include "NetworkAdapterMgr.h"

// 获取管理器实例
NetworkAdapterMgr* manager = NetworkAdapterMgr::getInstance();

// 设置适配器类型为HTTP
manager->setAdapterType("HTTP");
manager->setServerAddress("https://api.example.com");
manager->connect();
```

### 信号处理

```cpp
// 连接信号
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
            qWarning() << "错误:" << error;
        });
```

## 扩展新协议

要添加新的网络协议支持，只需要：

1. **创建适配器类**，继承自`INetworkAdapter`
2. **实现所有纯虚函数**
3. **在管理器中注册**新的适配器类型

### 示例：添加WebSocket适配器

```cpp
// WebSocketAdapter.h
class WebSocketAdapter : public INetworkAdapter
{
    Q_OBJECT
public:
    explicit WebSocketAdapter(QObject *parent = nullptr);
    
    // 实现INetworkAdapter接口
    void setServerAddress(const QString& address) override;
    bool connect() override;
    void disconnect() override;
    bool sendData(const QString& data) override;
    bool isConnected() const override;
    QString getAdapterType() const override;
    
private:
    QWebSocket* m_webSocket;
    // 其他成员变量...
};

// 在NetworkAdapterMgr::initializeAdapters()中注册
factory->registerAdapter("WebSocket", []() -> INetworkAdapter* {
    return new WebSocketAdapter();
});
```

## 协议特定功能

### HTTP适配器

```cpp
HttpAdapter* httpAdapter = qobject_cast<HttpAdapter*>(manager->getCurrentAdapter());
if (httpAdapter) {
    // 设置请求头
    httpAdapter->setHeader("Content-Type", "application/json");
    httpAdapter->setHeader("Authorization", "Bearer token");
    
    // 设置JSON请求体
    QJsonObject jsonData;
    jsonData["key"] = "value";
    httpAdapter->setJsonBody(jsonData);
    
    // 发送HTTP请求
    httpAdapter->get("/api/data");
    httpAdapter->post("/api/submit");
    httpAdapter->put("/api/update");
    httpAdapter->deleteResource("/api/delete");
}
```

## 项目结构

```
光选机/
├── .trae/                      # Trae AI配置目录
│   └── rules/                  # 项目规则配置
├── NetworkAdapter.pro          # qmake项目文件
├── NetworkAdapter.pro.user     # Qt Creator用户配置
├── TypeCfg.xml                 # 类型配置文件
├── example_config.json         # 示例配置文件
├── example_usage.cpp           # 使用示例代码
├── include/                    # 头文件目录
│   ├── INetworkAdapter.h       # 网络适配器抽象接口
│   ├── NetworkAdapterMgr.h     # 网络适配器管理器
│   ├── NetworkAdapterFactory.h # 网络适配器工厂类
│   ├── HTTPAdapter.h           # HTTP适配器
│   ├── DatabaseManager.h       # 数据库管理器
│   ├── device_service.h        # 设备服务
│   ├── getFeishuToken.h        # 飞书Token获取
│   ├── log_service.h           # 日志服务
│   └── robot_shm.h             # 机器人共享内存
├── src/                        # 源文件目录
│   ├── main.cpp                # 主程序入口
│   ├── NetworkAdapterMgr.cpp   # 网络适配器管理器实现
│   ├── NetworkAdapterFactory.cpp # 网络适配器工厂实现
│   ├── HTTPAdapter.cpp         # HTTP适配器实现
│   ├── DatabaseManager.cpp     # 数据库管理器实现
│   ├── device_service.cpp      # 设备服务实现
│   ├── getFeishuToken.cpp      # 飞书Token获取实现
│   └── log_service.cpp         # 日志服务实现
├── tests/                      # 测试目录
└── 文档/                       # 项目文档目录
    ├── README.md               # 主要项目文档
    ├── DATABASE_MANAGER_README.md # 数据库管理器文档
    ├── HTTP_ADAPTER_README.md  # HTTP适配器文档
    ├── GETFEISHUTOKEN_USAGE.md # 飞书Token使用文档
    ├── LOG_SERVICE_README.md   # 日志服务文档
    ├── LOG_SERVICE_CPP_USAGE.md # 日志服务C++使用文档
    ├── NETWORK_ADAPTER_FACTORY_USAGE.md # 网络适配器工厂使用文档
    └── NETWORK_ADAPTER_MGR_USAGE.md # 网络适配器管理器使用文档
```

## 注意事项

1. **线程安全**: 当前实现不是线程安全的，如需在多线程环境使用，请添加适当的同步机制。
2. **HTTP实现**: 当前HTTP适配器基于QNetworkAccessManager实现，支持常见的HTTP方法和JSON数据传输。
3. **错误处理**: 建议在实际使用中添加更完善的错误处理和重连机制。
4. **内存管理**: 使用智能指针管理对象生命周期，避免内存泄漏。

## 依赖项

- Qt 5.12+ (需要Core和Network模块)
- C++17编译器支持
- qmake构建系统

## 许可证

本项目采用MIT许可证，详见LICENSE文件。