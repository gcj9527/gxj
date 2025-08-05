# DatabaseManager 使用说明

## 概述

`DatabaseManager` 是一个用于管理数据库操作和与飞书API进行数据同步的类。该类遵循单一职责原则和开闭原则，通过 `NetworkAdapterMgr` 和 `getFeishuToken` 实现网络通信和认证功能。

## 主要特性

- **单例模式**：确保全局只有一个DatabaseManager实例
- **异步网络通信**：通过NetworkAdapterMgr进行HTTP请求
- **自动认证**：集成getFeishuToken进行飞书API认证
- **错误处理**：完善的错误代码和异常处理机制
- **数据转换**：自动将本地数据格式转换为飞书API格式

## 类结构

### 数据结构

```cpp
// 在线数据结构
struct OnlineData {
    int id;           // 数据ID
    int classItem;    // 分类项目
    int num;          // 数量
    QString type;     // 类型
};

// 错误代码枚举
enum class ErrorCode {
    Success,        // 成功
    InvalidInput,   // 无效输入
    AuthError,      // 认证错误
    NetworkError,   // 网络错误
    ApiError        // API错误
};
```

### 主要方法

```cpp
// 获取单例实例
static DatabaseManager& instance();

// 批量发送数据到飞书
ErrorCode sendBatchToFeishu(const QList<OnlineData> &dataList, const QString &deviceId);
```

## 使用方法

### 1. 基本使用

```cpp
#include "DatabaseManager.h"

// 获取单例实例
DatabaseManager& dbManager = DatabaseManager::instance();

// 准备数据
QList<DatabaseManager::OnlineData> dataList;
DatabaseManager::OnlineData data;
data.id = 1;
data.classItem = 101;
data.num = 50;
data.type = "产品A";
dataList.append(data);

// 发送数据
DatabaseManager::ErrorCode result = dbManager.sendBatchToFeishu(dataList, "DEVICE_001");

// 处理结果
if (result == DatabaseManager::ErrorCode::Success) {
    qDebug() << "数据发送成功！";
} else {
    qDebug() << "数据发送失败，错误代码:" << static_cast<int>(result);
}
```

### 2. 错误处理

```cpp
DatabaseManager::ErrorCode result = dbManager.sendBatchToFeishu(dataList, deviceId);

switch (result) {
    case DatabaseManager::ErrorCode::Success:
        qDebug() << "✅ 数据发送成功！";
        break;
    case DatabaseManager::ErrorCode::InvalidInput:
        qDebug() << "❌ 输入数据无效";
        break;
    case DatabaseManager::ErrorCode::AuthError:
        qDebug() << "❌ 认证失败，请检查飞书Token配置";
        break;
    case DatabaseManager::ErrorCode::NetworkError:
        qDebug() << "❌ 网络错误，请检查网络连接";
        break;
    case DatabaseManager::ErrorCode::ApiError:
        qDebug() << "❌ API错误，请检查飞书API响应";
        break;
}
```

## 依赖关系

### 必需的头文件

```cpp
#include "DatabaseManager.h"
#include "getFeishuToken.h"      // 飞书认证
#include "NetworkAdapterMgr.h"   // 网络适配器管理
#include "HTTPAdapter.h"         // HTTP适配器
```

### Qt模块依赖

- `Qt Core`：基础功能
- `Qt Network`：网络通信
- `Qt Sql`：数据库操作（如果需要）

## 配置要求

### 1. 飞书API配置

确保 `getFeishuToken` 类中的以下配置正确：
- `CLIENT_ID`：飞书应用客户端ID
- `CLIENT_SECRET`：飞书应用客户端密钥
- `API_ENDPOINT`：飞书认证API端点

### 2. 网络配置

确保网络环境可以访问：
- 飞书认证API：`https://ae-openapi.feishu.cn/auth/v1/appToken`
- 飞书数据API：`https://ae-openapi.feishu.cn/api/cloudfunction/v1/namespaces/justra_mes__c/invoke/RobotDataUpdate`

## 数据格式

### 输入格式

```cpp
DatabaseManager::OnlineData data;
data.id = 1;                    // 数据ID
data.classItem = 101;           // 分类项目编号
data.num = 50;                  // 数量
data.type = "产品类型";          // 产品类型描述
```

### 飞书API格式（自动转换）

```json
{
  "params": {
    "datas": [
      {
        "classItem": "101",
        "num": "50",
        "device_id": "DEVICE_001",
        "type": "产品类型"
      }
    ]
  }
}
```

## 注意事项

1. **线程安全**：DatabaseManager使用单例模式，但不是线程安全的，在多线程环境中使用时需要额外的同步机制。

2. **网络超时**：默认网络请求超时时间为30秒，可以根据需要调整。

3. **错误重试**：当前版本不包含自动重试机制，如果需要可以在调用层实现。

4. **内存管理**：使用Qt的对象树管理内存，确保正确的父子关系。

5. **日志输出**：类中包含详细的调试日志，生产环境中可以通过Qt日志过滤器控制输出级别。

## 示例代码

完整的使用示例请参考 `example_usage.cpp` 文件。

## 编译配置

在 `NetworkAdapter.pro` 文件中已包含必要的配置：

```pro
SOURCES += src/DatabaseManager.cpp
HEADERS += include/DatabaseManager.h
```

确保项目包含所有依赖的源文件和头文件。