# Log Service 日志服务类

## 概述

`Log_service` 是一个专门用于将设备日志上传到飞书API的服务类。该类封装了完整的日志上传流程，包括配置文件读取、JSON构建、网络请求和响应处理。

## 功能特性

### 🔧 核心功能
- **设备日志上传**: 将本地日志内容上传到飞书多维表格
- **配置文件支持**: 从XML配置文件读取设备ID
- **网络适配器集成**: 使用项目统一的网络适配器架构
- **异步处理**: 支持异步上传，不阻塞主线程
- **信号机制**: 通过Qt信号槽通知上传结果

### 🛡️ 安全特性
- **令牌管理**: 自动获取和管理飞书访问令牌
- **错误处理**: 完善的错误检测和报告机制
- **资源管理**: 自动清理网络资源，防止内存泄漏
- **配置安全**: 从XML配置文件安全读取设备信息

## 类结构

### 公共接口

```cpp
class Log_service : public QObject
{
    Q_OBJECT

public:
    explicit Log_service(QObject *parent = nullptr);
    void uploadLog(const QString &logText, qint64 timestamp = 0);

signals:
    void logUploadSuccess(const QString &recordId);
    void logUploadError(const QString &errorMessage);

private:
    void sendRequest(const QJsonObject &requestBody);
};
```

### 方法说明

#### `uploadLog(const QString &logText, qint64 timestamp)`
- **功能**: 上传日志到飞书API
- **参数**:
  - `logText`: 要上传的日志内容
  - `timestamp`: 时间戳（当前版本未使用，预留参数）
- **流程**:
  1. 从TypeCfg.xml配置文件读取设备ID
  2. 构建包含日志内容和设备信息的JSON请求体
  3. 调用sendRequest发送请求

#### `sendRequest(const QJsonObject &requestBody)`
- **功能**: 发送HTTP请求到飞书API
- **特性**:
  - 使用NetworkAdapterMgr管理网络适配器
  - 通过HttpAdapter进行HTTP通信
  - 自动获取飞书访问令牌
  - 异步处理响应结果
  - 完善的错误处理和信号通知

## 配置文件格式

项目需要一个 `TypeCfg.xml` 文件来存储设备配置信息：

```xml
<?xml version='1.0' encoding='utf-8'?>
<TypeCfg>
    <IsUpdate help="是否更新" value="1"/>
    <Token value="your_token_here" name="token"/>
    <DeviceId value="your_device_id_here" name="id"/>
    <Time value="" name="3"/>
    <ftpFile value="B063"/>
    <product value="ai" />
    <!-- 其他配置项... -->
</TypeCfg>
```

## 使用示例

### 基本使用

```cpp
#include "log_service.h"

// 创建日志服务实例
Log_service *logService = new Log_service(this);

// 连接信号槽
connect(logService, &Log_service::logUploadSuccess, [](const QString &recordId) {
    qDebug() << "日志上传成功，记录ID:" << recordId;
});

connect(logService, &Log_service::logUploadError, [](const QString &errorMessage) {
    qDebug() << "日志上传失败:" << errorMessage;
});

// 上传日志
logService->uploadLog("这是一条测试日志");
```

### 带时间戳的日志上传

```cpp
qint64 timestamp = QDateTime::currentMSecsSinceEpoch();
logService->uploadLog("带时间戳的日志", timestamp);
```

## API接口

### 飞书API端点
- **URL**: `https://ae-openapi.feishu.cn/v1/data/namespaces/justra_mes__c/objects/obj_deviceLog/records`
- **方法**: POST
- **认证**: Bearer Token

### 请求格式

```json
{
  "record": {
    "logContent": "日志内容",
    "device": {
      "_id": "设备ID"
    }
  }
}
```

**注意**: 当前版本不包含timestamp字段，只保留必要的logContent和device字段。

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

## 依赖关系

### 项目内部依赖
- `getFeishuToken`: 飞书令牌管理
- `NetworkAdapterMgr`: 网络适配器管理器
- `HTTPAdapter`: HTTP网络适配器
- `INetworkAdapter`: 网络适配器接口

### Qt模块依赖
- `QtCore`: 核心功能
- `QtNetwork`: 网络通信（通过适配器）
- `QtXml`: XML配置文件解析（QDomDocument）

## 错误处理

### 常见错误类型
1. **配置文件错误**
   - TypeCfg.xml文件不存在或无法读取
   - XML格式错误或解析失败
   - DeviceId节点缺失或值为空

2. **网络适配器错误**
   - HTTP适配器类型设置失败
   - 无法获取当前适配器实例
   - 适配器类型转换失败

3. **认证错误**
   - 飞书访问令牌获取失败
   - 令牌为空或无效

4. **网络错误**
   - 连接超时
   - 服务器不可达
   - POST请求发送失败

5. **API错误**
   - 请求格式错误
   - 权限不足
   - 服务器内部错误
   - JSON响应解析失败

### 错误信号
所有错误都会通过 `logUploadError` 信号发出，包含详细的错误描述。

## 性能考虑

### 异步处理
- 所有网络请求都是异步的，不会阻塞UI线程
- 使用信号槽机制通知结果

### 资源管理
- 自动清理网络适配器和认证对象
- 防止内存泄漏

### 调试支持
- 详细的调试日志输出
- 使用表情符号标识不同类型的日志
- 完整的请求和响应日志记录
- 网络连接状态监控

## 扩展建议

### 功能增强
1. **批量上传**: 支持一次上传多条日志
2. **离线缓存**: 网络不可用时缓存日志
3. **重试机制**: 失败时自动重试
4. **压缩支持**: 大日志内容压缩传输

### 配置优化
1. **环境变量**: 支持从环境变量读取配置
2. **加密存储**: 敏感信息加密存储
3. **动态配置**: 运行时修改配置

## 测试

项目包含完整的测试代码，位于 `main.cpp` 中：
- 自动化测试流程
- 多次上传测试
- 错误处理验证
- 超时保护机制

运行测试：
```bash
qmake && nmake
.\NetworkAdapter.exe
```

## 注意事项

1. **配置文件路径**: 确保 `TypeCfg.xml` 文件存在于可执行文件同目录
2. **网络权限**: 确保应用有网络访问权限
3. **飞书权限**: 确保使用的令牌有写入多维表格的权限
4. **线程安全**: 该类设计为在主线程中使用

## 实现细节

### 网络适配器架构
该类使用项目统一的网络适配器架构：
1. **NetworkAdapterMgr**: 网络适配器管理器，负责适配器的创建和管理
2. **HttpAdapter**: HTTP适配器实现，处理具体的HTTP请求
3. **信号槽机制**: 通过Qt信号槽处理异步响应

### 配置文件处理
- 使用QDomDocument解析XML配置文件
- 通过elementsByTagName查找DeviceId节点
- 支持多个DeviceId节点，取第一个有效值

### 错误处理策略
- 每个关键步骤都有详细的错误检查
- 使用表情符号增强日志可读性
- 通过信号机制异步通知错误状态

## 版本历史

- **v1.0.0**: 初始版本，基本日志上传功能
  - 支持TypeCfg.xml配置文件
  - 集成NetworkAdapterMgr网络适配器架构
  - 完善的错误处理机制
  - 异步信号槽通信
  - 详细的调试日志输出