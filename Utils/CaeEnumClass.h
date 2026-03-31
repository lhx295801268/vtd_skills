#pragma once
/*****************
 * Creator:
 * Date:
 * Brief:
 *******************/
#include <cmath>
#include <string>
#include <iostream>
//#pragma region Def const
#define DEBUG true

#define CAN_NOT_FIND -9999

#define DefRoundValue(value) (round(value * 100) / 100)

#define DefDoubleEqual(a, b) (round(a * 100) - round(b * 100) == 0)

// 判断指针是否为无效指针
#define DefIsInvalidPointer(ptr) (!ptr || ptr == nullptr || ptr == 0)
// range 范围的默认值
#define DefRangeValue (300)
#define DefRangeMaxValue (3000)
// 默认的地图对象的名字
#define DefMapObjectDefaultName ("MapObjectType_None")
// 查找地图中的偏移量
#define DefMapTrakSDefaltOffset (0.01)
// 窄路默认阈值
#define DefNarrowRoadWidthThreshold (5)
// 急弯默认阈值
#define DefCurveThreshold 0.02
// 坡度默认阈值
#define DefSlopeThreshold 0.07

#define DefControlLeftDir ('\x1')
#define DefControlAllDir ('\x4')

//#pragma endregion

enum PrintLevelEnum
{
    PrintLevel_Debug,
    PrintLevel_Info,
    PrintLevel_Warning,
    PrintLevel_Error
};
#define DefPrintLevel PrintLevel_Debug
template <typename T>
void printString(const T &str);

template <typename T, typename... Args>
void printStrings(const T &first, const Args &...rest);

void printStrings();

template <typename... T>
inline void PrintInfo(PrintLevelEnum level, T &...printContentParams);

enum class CaeFBDirType
{
    none = 0b0,
    front = 0b1,
    back = 0b10,
    all = 0b11
};

enum class CaeLRDirType
{
    none = 0b0,
    left = 0b1,
    right = 0b10
};

enum class CaeTurningType
{
    // 左转 000左转
    TurningType_Left = 0,
    // 右转 001右转
    TurningType_Right = 1,
    // 左掉头 010左转掉头
    TurningType_LReverse = 2,
    // 右掉头 011右转掉头
    TurningType_RReverse = 3,

    // 直行
    TurningType_None = 0xffff,
};

enum class EnCaObjectType
{
    OBJECT_TYPE_NONE = 0,       //
    OBJECT_TYPE_OBSTACLE,       // 障碍物
    OBJECT_TYPE_WIND,           // 防风屏
    OBJECT_TYPE_POLE,           // 直立杆（放置物体的支撑直立杆）
    OBJECT_TYPE_TREE,           // 树木
    OBJECT_TYPE_VEGETATION,     // 植被
    OBJECT_TYPE_BARRIER,        // 锥桶障碍
    OBJECT_TYPE_BUILDING,       // 建筑物
    OBJECT_TYPE_PARKING_SPACE,  // 停车位
    OBJECT_TYPE_PATCH,          // 修补
    OBJECT_TYPE_RAILING,        // 栏杆
    OBJECT_TYPE_TRAFFIC_ISLAND, // 交通导向岛
    OBJECT_TYPE_CROSSWALK,      // 人行横道
    OBJECT_TYPE_STREETLAMP,     // 路灯
    OBJECT_TYPE_GANTRY,         // 龙门架 高架？类似桥的架空结构
    OBJECT_TYPE_SOUND_BARRIER,  // 防声屏障
    // 新增部分
    //   "bike" 自行车
    OBJECT_TYPE_BIKE,
    // "bus" 公交车
    OBJECT_TYPE_BUS,
    // " car " 汽车
    OBJECT_TYPE_CAR,
    // " motorbike " 摩托车
    OBJECT_TYPE_MOTORBIKE,
    // "pedestrian " 行人
    OBJECT_TYPE_PEDESTRIAN,
    // "roadMark " 路标
    OBJECT_TYPE_ROAD_MARK,
    // "trailer " 路况预告
    OBJECT_TYPE_TRAILER,
    // "train " 火车
    OBJECT_TYPE_TRAIN,
    // "tram " 电车
    OBJECT_TYPE_TRAM,
    // "van " 货车
    OBJECT_TYPE_VAN,
};

template <typename T>
inline void printString(const T &str)
{
    std::cout << str;
}

template <typename T, typename... Args>
inline void printStrings(const T &first, const Args &...rest)
{
    printString(first);
    if (sizeof...(Args) <= 0)
    {
        std::cout << "\n";
        return;
    }
    printStrings(rest...);
}

template <typename... T>
inline void PrintInfo(PrintLevelEnum level, T &...printContentParams)
{

    // auto argCount = sizeof...(printContentParams);
    std::string firstStr = "";
    switch (level)
    {
    case PrintLevel_Debug:
        firstStr = level >= DefPrintLevel ? "DEBUG: " : "";
        break;
    case PrintLevel_Info:
        firstStr = level >= DefPrintLevel ? "INFO: " : "";
        break;
    case PrintLevel_Warning:
        firstStr = level >= DefPrintLevel ? "WARNING: " : "";
        break;
    case PrintLevel_Error:
        firstStr = level >= DefPrintLevel ? "ERROR: " : "";
        break;
    default:
        break;
    }
    if (firstStr.size() <= 0)
    {
        return;
    }
    printf(firstStr.c_str());
    printStrings(printContentParams...);
}
