#include <QCoreApplication>
#include <QDebug>
#include <QTimer>
#include <QJsonObject>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonParseError>
#include "NetworkAdapterMgr.h"
#include "HttpAdapter.h"
#include "getFeishuToken.h"
#include "log_service.h"
#include "DatabaseManager.h"
#include "device_service.h"



/**
 * @brief 测试addDevice函数
 * @details 测试DeviceService::addDevice函数的各种场景
 */
void testAddDeviceFunction()
{
    qDebug() << "\n=== 开始测试 addDevice 函数 ===";
    
    // 创建DeviceService实例
    DeviceService deviceService;
    
    // 测试1：添加正常的新设备
    qDebug() << "\n测试1：添加正常的新设备";
    DeviceInfo newDevice1;
    newDevice1.token = "newdevicetoken002";
    newDevice1.model = "TestModel_001";
    newDevice1.status = "option_b4d194dce38";  // 设置设备状态为正常
    newDevice1.beltSpeed = 1.8;
    newDevice1.workingHours = 0.0;  // 新设备工作时长为0
    newDevice1.powerOnTime = 0.0;
    newDevice1.lastPowerOnTime = 0.0;
   
    
    qDebug() << "✓ 准备添加新设备";
    qDebug() << "✓ 设备令牌:" << newDevice1.token;
    qDebug() << "✓ 设备型号:" << newDevice1.model;
    qDebug() << "✓ 设备状态:" << newDevice1.status;
    qDebug() << "✓ 传送带速度:" << newDevice1.beltSpeed;
    qDebug() << "✓ 工作时长:" << newDevice1.workingHours;
    
    int result1 = deviceService.addDevice(newDevice1);
    if (result1 == 0) {
        qDebug() << "✓ 测试1 成功：新设备添加操作完成";
    } else {
        qDebug() << "✗ 测试1 失败：错误码" << result1;
    }
    
   
    qDebug() << "\n=== addDevice 函数测试完成 ===";
}

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
    
    // 延迟执行测试，确保应用程序完全初始化
    QTimer::singleShot(1000, []() {
        testAddDeviceFunction();
        
        // 测试完成后退出应用程序
        QTimer::singleShot(2000, []() {
            QCoreApplication::quit();
        });
    });
    
    return a.exec();
}
