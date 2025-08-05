/**
 * @file example_usage.cpp
 * @brief DatabaseManager使用示例
 * 
 * 展示如何使用DatabaseManager类通过NetworkAdapterMgr和getFeishuToken
 * 将数据批量发送到飞书API
 */

#include "DatabaseManager.h"
#include <QCoreApplication>
#include <QDebug>
#include <QList>

/**
 * @brief 使用示例函数
 */
void exampleUsage()
{
    qDebug() << "=== DatabaseManager 使用示例 ===";
    
    // 1. 获取DatabaseManager单例实例
    DatabaseManager& dbManager = DatabaseManager::instance();
    
    // 2. 准备测试数据
    QList<DatabaseManager::OnlineData> testData;
    
    // 添加第一条数据
    DatabaseManager::OnlineData data1;
    data1.id = 1;
    data1.classItem = 101;
    data1.num = 50;
    data1.type = "产品A";
    testData.append(data1);
    
    // 添加第二条数据
    DatabaseManager::OnlineData data2;
    data2.id = 2;
    data2.classItem = 102;
    data2.num = 75;
    data2.type = "产品B";
    testData.append(data2);
    
    // 添加第三条数据
    DatabaseManager::OnlineData data3;
    data3.id = 3;
    data3.classItem = 103;
    data3.num = 30;
    data3.type = "产品C";
    testData.append(data3);
    
    qDebug() << "📋 准备发送" << testData.size() << "条数据到飞书";
    
    // 3. 设置设备ID
    QString deviceId = "DEVICE_001";
    
    // 4. 调用批量发送方法
    DatabaseManager::ErrorCode result = dbManager.sendBatchToFeishu(testData, deviceId);
    
    // 5. 处理结果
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
        default:
            qDebug() << "❓ 未知错误";
            break;
    }
    
    qDebug() << "=== 示例结束 ===";
}

/**
 * @brief 主函数（如果作为独立程序运行）
 */
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    
    qDebug() << "🚀 启动DatabaseManager使用示例...";
    
    // 运行示例
    exampleUsage();
    
    qDebug() << "📝 示例运行完成";
    
    return 0;
}