#ifndef ROBOT_SHM_H
#define ROBOT_SHM_H
#include <QString>  // 确保包含
#include <QTextCodec>  // 新增
#define MAX_IMAGE_DATA     36864100//4096*3000*3 +100
#define SHM_NAME         "/robot_shared_memory"
#define MAX_CLASS_DATA  300
#define CONFIG_PATH "../config/TypeCfg.xml"
//图片数据
typedef struct _shm_imageData{
    int imageindex;
    int w;
    int h;
    int c;
    unsigned char data[MAX_IMAGE_DATA];
} m_shm_imageData;

//机器人的状态
typedef struct _shm_RobotState
{
    char Robotstate;					  //机器人状态3 急停 1停止  2 运行
    char Robotcamstate;                   //相机状态
    char RobotVersion[32];                    //设备版本号
    int  RobotBandspeed;				  //传送带速度
    unsigned int  RobotClassnum[MAX_CLASS_DATA];	  //机器人统计的属性个数
}m_shm_RobotState;

//机器人要写的数据
typedef struct _shm_writeData
{
    int  Robot_peifang;                              //设置配方的数据标志
    int  Robotclass[MAX_CLASS_DATA];		//设备的整体类别数
    int  Robot_sysflag;                     //设置系统参数标志
    int  RobotCamtime;                      //相机拍照时间
    float debug_height;                   //相机的安装高度
    int debug_gax_time;                   //吹气时间
    double debug_encoder_cali;            //编码器的分辨率
    double debug_start_gax;               //吹气气孔的数据
    double debug_end_follow_distance;     //吹气时机

}m_shm_writeData;

//机器人实时传送的debug数据
typedef struct _shm_debugData
{
    float  debug_encoder_enddif;		    //调试的编码的的区别数据
    float  debug_y_dif;                     //调试的y轴的区别
    float  debug_datanum;                   //调试目前的总的个数
    float  debug_gat_num;                   //要吹气的电磁阀中心数据
    float  distance ;                       //吹气的物体距离
}m_shm_debugData;

//总架构结构体
typedef struct _robot_shmdata
{
    m_shm_imageData shm_imageData;
    m_shm_RobotState shm_RobotState;
    m_shm_writeData  shm_writeData;
    m_shm_debugData  shm_debugData;


}m_robot_shmdata;

//配方的类别信息
typedef struct _robot_class_formula
{
    QString name; //名字
    int classData[MAX_CLASS_DATA]; //配方
    _robot_class_formula() {
           std::fill(std::begin(classData), std::end(classData), -1);
       }

}m_robot_class_formula;


//总的类别信息
typedef struct _robot_class_all
{
    QString name; //名字
    int classItem; //类别
    QString group;//類別

}m_robot_class_all;

//设备的总的结构体
typedef struct _robot_class_data
{
    int formulaNum ;                                   //配方的信息
    m_robot_class_all robot_class_all[MAX_CLASS_DATA]; //总的类别信息
    m_robot_class_formula robot_class_formula[MAX_CLASS_DATA]; //配方
    m_robot_class_formula robot_class_curformula; //当前配方

}m_robot_class_data;

//保存图片信息数据
typedef struct _save_image
{
    int image_index; //图片的保存帧率
    int isSaveimage;//是否保存图片

}m_save_image;
#endif // PCH_H
