# Log_service.cpp 使用说明文档

## 概述

`log_service.cpp` 是日志服务类的核心实现文件，负责将设备日志上传到飞书API。该文件实现了完整的日志上传流程，包括配置文件读取、JSON构建、网络请求和响应处理。

## 文件结构

### 📁 依赖文件
```cpp
#include "log_service.h"        // 日志服务头文件
#include "getFeishuToken.h"     // 飞书认证服务
#include "NetworkAdapterMgr.h"  // 网络适配器管理器
#include "HTTPAdapter.h"        // HTTP适配器
#include <QJsonDocument>        // JSON文档处理
#include <QEventLoop>           // 事件循环
#include <QDateTime>            // 日期时间
#include <QDebug>               // 调试输出
#include <QCoreApplication>     // 核心应用
#include <QDomDocument>         // XML DOM文档
#include <QFile>                // 文件操作
#include <QTimer>               // 定时器
```

## 核心功能实现

### 🏗️ 构造函数
```cpp
Log_service::Log_service(QObject *parent)
    : QObject(parent), authService(nullptr)
```

**功能说明**:
- 初始化日志服务实例
- 创建飞书认证服务 (`getFeishuToken`)
- 设置父对象关系，便于Qt对象树管理

**调试输出**:
- 🏗️ 初始化日志服务...
- ✅ 日志服务初始化完成

### 📤 日志上传方法
```cpp
void Log_service::uploadLog(const QString &logText, qint64 timestamp)
```

**参数说明**:
- `logText`: 要上传的日志内容文本
- `timestamp`: 时间戳（当前版本未使用，预留参数）

**执行流程**:
1. **配置文件读取**: 从 `TypeCfg.xml` 读取设备ID
2. **XML解析**: 使用 `QDomDocument` 解析配置文件
3. **设备ID提取**: 查找 `DeviceId` 节点并获取 `value` 属性
4. **JSON构建**: 创建符合飞书API格式的请求体
5. **请求发送**: 调用 `sendRequest` 方法

**错误处理**:
- 配置文件无法打开
- XML解析失败
- 设备ID缺失或为空

### 🚀 网络请求方法
```cpp
void Log_service::sendRequest(const QJsonObject &requestBody)
```

**功能说明**:
- 通过NetworkAdapterMgr发送HTTP POST请求到飞书API
- 处理认证、请求头设置和响应解析

**执行步骤**:
1. **适配器获取**: 获取NetworkAdapterMgr实例
2. **适配器设置**: 设置HTTP适配器类型
3. **类型转换**: 将适配器转换为HttpAdapter
4. **令牌获取**: 通过authService获取飞书访问令牌
5. **请求配置**: 设置URL、请求头和请求体
6. **信号连接**: 连接响应处理信号槽
7. **请求发送**: 执行POST请求

## 配置文件要求

### TypeCfg.xml 格式
```xml
<?xml version='1.0' encoding='utf-8'?>
<TypeCfg>
    <DeviceId value="your_device_id_here" name="id"/>
    <!-- 其他配置项... -->
</TypeCfg>
```

**关键字段**:
- `DeviceId`: 设备标识符，必须包含有效的 `value` 属性

## API接口规范

### 飞书API端点
```
URL: https://ae-openapi.feishu.cn/v1/data/namespaces/justra_mes__c/objects/obj_deviceLog/records
方法: POST
认证: Bearer Token
```

### 请求体格式
```json
{
  "record": {
    "logContent": "日志内容文本",
    "device": {
      "_id": "设备ID"
    }
  }
}
```

### 响应格式
```json
{
  "code": "0",
  "msg": "success",
  "data": {
    "id": "record_id_123"
  }
}
```

## 使用示例

### 基本使用
```cpp
#include "log_service.h"

// 创建日志服务实例
Log_service *logService = new Log_service(this);

// 连接成功信号
connect(logService, &Log_service::logUploadSuccess, 
        [](const QString &recordId) {
    qDebug() << "✅ 日志上传成功，记录ID:" << recordId;
});

// 连接错误信号
connect(logService, &Log_service::logUploadError, 
        [](const QString &errorMessage) {
    qDebug() << "❌ 日志上传失败:" << errorMessage;
});

// 上传日志
logService->uploadLog("这是一条测试日志");
```

### 批量日志上传
```cpp
QStringList logs = {
    "系统启动日志",
    "设备连接成功",
    "开始数据处理"
};

for (const QString &log : logs) {
    logService->uploadLog(log);
    // 建议添加适当延时避免频繁请求
    QThread::msleep(100);
}
```

## 调试信息

### 表情符号含义
- 🏗️ 初始化过程
- 📤 开始上传
- 📋 配置读取
- 📝 数据构建
- 🚀 网络请求
- 🔑 令牌获取
- 🌐 URL设置
- 📥 响应接收
- 🔍 状态检查
- ✅ 操作成功
- ❌ 错误发生

### 调试输出示例
```
🏗️ 初始化日志服务...
✅ 日志服务初始化完成
📤 开始上传日志，内容长度: 15
📋 读取到设备ID: 1836587092454441
📝 构建的请求体: {"record":{"device":{"_id":"1836587092454441"},"logContent":"这是一条测试日志"}}
🚀 开始发送请求到飞书API...
🔑 成功获取访问令牌，长度: 1234
🌐 设置API端点: https://ae-openapi.feishu.cn/v1/data/namespaces/justra_mes__c/objects/obj_deviceLog/records
📥 收到API响应: {"code":"0","msg":"success","data":{"id":"rec_123"}}
🔍 API返回码: 0
✅ 日志上传成功，记录ID: rec_123
```

## 错误处理

### 常见错误类型

#### 1. 配置文件错误
```
❌ 无法打开配置文件进行读取: TypeCfg.xml
❌ XML解析失败: [具体错误信息]
❌ 配置文件中未找到有效的设备ID
```

#### 2. 网络适配器错误
```
❌ 设置HTTP适配器类型失败
❌ 无法获取当前适配器实例
❌ 当前适配器不是HTTP适配器
```

#### 3. 认证错误
```
❌ 获取飞书访问令牌失败
```

#### 4. 网络错误
```
❌ 网络请求失败: [具体错误信息]
❌ POST请求发送失败
❌ 无法连接到飞书API服务器
```

#### 5. API错误
```
❌ API响应JSON解析失败
❌ 飞书API错误 [错误码]: [错误信息]
```

## 性能优化建议

### 1. 批量处理
- 避免频繁的单条日志上传
- 考虑实现本地缓存机制

### 2. 错误重试
- 网络错误时实现指数退避重试
- 设置最大重试次数限制

### 3. 资源管理
- 及时断开信号槽连接
- 避免内存泄漏

### 4. 异步处理
- 利用Qt的信号槽机制
- 避免阻塞主线程

## 注意事项

1. **配置文件**: 确保 `TypeCfg.xml` 文件存在且格式正确
2. **网络权限**: 确保应用具有网络访问权限
3. **飞书权限**: 确保令牌具有写入多维表格的权限
4. **线程安全**: 该类设计为在主线程中使用
5. **信号连接**: 注意及时断开不需要的信号连接

## 扩展开发

### 添加新功能
1. **离线缓存**: 网络不可用时缓存日志
2. **压缩传输**: 大日志内容压缩后传输
3. **加密存储**: 敏感日志内容加密处理
4. **分级日志**: 支持不同级别的日志分类

### 代码维护
1. 遵循单一职责原则
2. 保持良好的错误处理
3. 添加单元测试
4. 定期更新依赖库

## 相关文件

- `log_service.h`: 类声明头文件
- `getFeishuToken.h/cpp`: 飞书认证服务
- `NetworkAdapterMgr.h/cpp`: 网络适配器管理
- `HTTPAdapter.h/cpp`: HTTP适配器实现
- `TypeCfg.xml`: 配置文件
- `LOG_SERVICE_README.md`: 完整文档说明