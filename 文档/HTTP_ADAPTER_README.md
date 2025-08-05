# HTTP适配器使用说明

## 概述

HTTP适配器是网络适配层的一个重要组件，实现了基于HTTP协议的网络通信功能。它遵循开闭原则和单一职责原则，提供了简洁易用的HTTP客户端接口。

## 特性

- 支持GET、POST、PUT、DELETE等HTTP方法
- 支持自定义请求头和参数
- 支持JSON和表单数据格式
- 支持请求超时设置
- 提供详细的错误处理和状态反馈
- 与现有网络适配层框架无缝集成

## 基本使用

### 1. 通过NetworkAdapterMgr使用

```cpp
#include "NetworkAdapterMgr.h"
#include "HttpAdapter.h"

// 获取管理器实例
NetworkAdapterMgr* manager = NetworkAdapterMgr::getInstance();

// 设置适配器类型为HTTP
manager->setAdapterType("HTTP");

// 设置服务器地址
manager->setServerAddress("https://api.example.com");

// 连接
manager->connect();

// 发送数据（会自动使用POST方法发送JSON数据）
manager->sendData("{\"key\": \"value\"}");
```

### 2. 直接使用HttpAdapter

```cpp
#include "HttpAdapter.h"

// 创建HTTP适配器实例
HttpAdapter* httpAdapter = new HttpAdapter();

// 设置服务器地址
httpAdapter->setServerAddress("https://api.example.com");

// 连接
httpAdapter->connect();

// 设置请求头
httpAdapter->setHeader("Authorization", "Bearer token123");
httpAdapter->setHeader("Content-Type", "application/json");

// 执行GET请求
httpAdapter->setParam("page", 1);
httpAdapter->setParam("limit", 10);
httpAdapter->get("/users");

// 执行POST请求
httpAdapter->setJsonBody("{\"name\": \"John\", \"email\": \"john@example.com\"}");
httpAdapter->post("/users");
```

## 详细功能说明

### 请求方法

#### GET请求
```cpp
// 设置查询参数
httpAdapter->setParam("search", "keyword");
httpAdapter->setParam("category", "tech");

// 执行GET请求
httpAdapter->get("/api/search");
// 实际请求URL: https://api.example.com/api/search?search=keyword&category=tech
```

#### POST请求
```cpp
// 方式1：使用JSON数据
httpAdapter->setJsonBody("{\"title\": \"新文章\", \"content\": \"文章内容\"}");
httpAdapter->post("/api/articles");

// 方式2：使用表单数据
httpAdapter->setParam("title", "新文章");
httpAdapter->setParam("content", "文章内容");
httpAdapter->post("/api/articles");
```

#### PUT请求
```cpp
httpAdapter->setJsonBody("{\"id\": 1, \"title\": \"更新的文章\"}");
httpAdapter->put("/api/articles/1");
```

#### DELETE请求
```cpp
httpAdapter->deleteRequest("/api/articles/1");
```

### 请求配置

#### 设置请求头
```cpp
// 单个请求头
httpAdapter->setHeader("Authorization", "Bearer your-token");
httpAdapter->setHeader("User-Agent", "MyApp/1.0");

// 批量设置请求头
QMap<QString, QString> headers;
headers["Authorization"] = "Bearer your-token";
headers["Accept"] = "application/json";
headers["Content-Type"] = "application/json";
httpAdapter->setHeaders(headers);
```

#### 设置请求参数
```cpp
// 单个参数
httpAdapter->setParam("page", 1);
httpAdapter->setParam("limit", 20);

// 批量设置参数
QMap<QString, QVariant> params;
params["page"] = 1;
params["limit"] = 20;
params["sort"] = "created_at";
httpAdapter->setParams(params);
```

#### 设置超时时间
```cpp
// 设置30秒超时
httpAdapter->setTimeout(30000);
```

### 响应处理

#### 连接信号处理响应
```cpp
// 连接数据接收信号
connect(httpAdapter, &HttpAdapter::dataReceived, [](const QString& data) {
    qDebug() << "收到响应数据:" << data;
});

// 连接错误信号
connect(httpAdapter, &HttpAdapter::errorOccurred, [](const QString& error) {
    qWarning() << "HTTP错误:" << error;
});

// 连接连接状态变化信号
connect(httpAdapter, &HttpAdapter::connectionStateChanged, [](bool connected) {
    qDebug() << "连接状态:" << (connected ? "已连接" : "已断开");
});
```

#### 获取响应信息
```cpp
// 获取最后一次响应的状态码
int statusCode = httpAdapter->getLastStatusCode();
qDebug() << "HTTP状态码:" << statusCode;

// 获取最后一次响应的内容类型
QString contentType = httpAdapter->getLastContentType();
qDebug() << "内容类型:" << contentType;
```

### 请求管理

#### 取消请求
```cpp
// 取消当前正在进行的请求
httpAdapter->cancelRequest();
```

## 完整示例

```cpp
#include <QCoreApplication>
#include <QDebug>
#include "HttpAdapter.h"

class HttpExample : public QObject
{
    Q_OBJECT
    
public:
    HttpExample()
    {
        httpAdapter = new HttpAdapter(this);
        
        // 连接信号
        connect(httpAdapter, &HttpAdapter::dataReceived,
                this, &HttpExample::onDataReceived);
        connect(httpAdapter, &HttpAdapter::errorOccurred,
                this, &HttpExample::onError);
        
        // 配置适配器
        httpAdapter->setServerAddress("https://jsonplaceholder.typicode.com");
        httpAdapter->setTimeout(10000);
        httpAdapter->setHeader("User-Agent", "HttpAdapter-Example/1.0");
        
        // 连接并开始请求
        if (httpAdapter->connect()) {
            performRequests();
        }
    }
    
private slots:
    void performRequests()
    {
        // GET请求获取用户列表
        httpAdapter->get("/users");
        
        // 延迟执行POST请求
        QTimer::singleShot(2000, this, [this]() {
            httpAdapter->setJsonBody(R"({
                "title": "foo",
                "body": "bar",
                "userId": 1
            })");
            httpAdapter->post("/posts");
        });
    }
    
    void onDataReceived(const QString& data)
    {
        qDebug() << "收到响应:";
        qDebug() << "状态码:" << httpAdapter->getLastStatusCode();
        qDebug() << "内容类型:" << httpAdapter->getLastContentType();
        qDebug() << "数据:" << data.left(200) << "...";
    }
    
    void onError(const QString& error)
    {
        qWarning() << "HTTP错误:" << error;
    }
    
private:
    HttpAdapter* httpAdapter;
};

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    
    HttpExample example;
    
    return app.exec();
}

#include "main.moc"
```

## 注意事项

1. **线程安全**: HttpAdapter不是线程安全的，应该在同一个线程中使用。

2. **内存管理**: 使用完毕后记得删除HttpAdapter实例，或者使用智能指针管理。

3. **错误处理**: 始终连接errorOccurred信号来处理网络错误。

4. **请求清理**: 每次请求完成后，参数和JSON数据会被自动清理，但请求头会保留以便重用。

5. **HTTPS支持**: 自动支持HTTPS，无需额外配置。

6. **超时设置**: 默认超时时间为30秒，可以根据需要调整。

## 与其他适配器的集成

HTTP适配器完全兼容现有的网络适配层框架，可以与TCP适配器、MQTT适配器等无缝切换使用：

```cpp
// 动态切换适配器类型
NetworkAdapterMgr* manager = NetworkAdapterMgr::getInstance();

// 使用HTTP适配器
manager->setAdapterType("HTTP");
manager->setServerAddress("https://api.example.com");
manager->connect();

// 切换到TCP适配器
manager->setAdapterType("TCP");
manager->setServerAddress("127.0.0.1:8080");
manager->connect();

// 切换回HTTP适配器
manager->setAdapterType("HTTP");
```

这种设计使得应用程序可以根据不同的需求灵活选择最适合的网络协议。