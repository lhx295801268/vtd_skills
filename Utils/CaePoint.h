#pragma once
/*****************
 * Creator:
 * Date:
 * Brief:
 *******************/
#include <cmath>
#include "CaeEnumClass.h"
#include <string>
class CaePoint
{
//#pragma region public attribute
public:
    float x{CAN_NOT_FIND};
    float y{CAN_NOT_FIND};
    float z{0};

    int roadId{CAN_NOT_FIND};
    int laneId{CAN_NOT_FIND};
    float trackS{CAN_NOT_FIND};
    float trackT{CAN_NOT_FIND};
    float offsetT{CAN_NOT_FIND};
    float heading{CAN_NOT_FIND};
//#pragma endregion

//#pragma region public method
public:
    CaePoint(float xParam = CAN_NOT_FIND, float yParam = CAN_NOT_FIND, float zParam = 0)
        : x{xParam}, y{yParam}, z{zParam} {};

    CaePoint(int roadIdParam, float sParam, float tParam, int laneIdParam) : roadId(roadIdParam), laneId(laneIdParam), trackS(sParam)
    {
        if (laneIdParam != CAN_NOT_FIND)
        {
            offsetT = tParam;
        }
        else
        {
            trackT = tParam;
        }
    }
    // 显式定义拷贝构造函数以解决-Wdeprecated-copy警告
    CaePoint(const CaePoint& other){
        *this = other;
    };

    ~CaePoint();

    bool operator==(const CaePoint &desObj)
    {
        return DefDoubleEqual(x, desObj.x) && DefDoubleEqual(y, desObj.y) && DefDoubleEqual(z, desObj.z);
    }

    bool operator==(const CaePoint *pDesObj)
    {
        if (!pDesObj)
        {
            return !this;
        }
        return DefDoubleEqual(x, pDesObj->x) && DefDoubleEqual(y, pDesObj->y) && DefDoubleEqual(z, pDesObj->z);
    }

    bool operator!=(const CaePoint *pDesObj)
    {
        if (!pDesObj)
        {
            return true;
        }
        return !DefDoubleEqual(x, pDesObj->x) || !DefDoubleEqual(y, pDesObj->y) || !DefDoubleEqual(z, pDesObj->z);
    }

    bool operator!=(const CaePoint &desObj)
    {
        return (!DefDoubleEqual(x, desObj.x) || !DefDoubleEqual(y, desObj.y) || !DefDoubleEqual(z, desObj.z));
    }
    void operator=(const CaePoint &desObj)
    {
        x = desObj.x;
        y = desObj.y;
        z = desObj.z;
        roadId = desObj.roadId;
        laneId = desObj.laneId;
        trackS = desObj.trackS;
        trackT = desObj.trackT;
        offsetT = desObj.offsetT;
        heading = desObj.heading;
    }
    void operator=(const CaePoint *pDesObj)
    {
        if (!pDesObj)
        {
            return;
        }
        
        x = pDesObj->x;
        y = pDesObj->y;
        z = pDesObj->z;
        roadId = pDesObj->roadId;
        laneId = pDesObj->laneId;
        trackS = pDesObj->trackS;
        trackT = pDesObj->trackT;
        offsetT = pDesObj->offsetT;
        heading = pDesObj->heading;
    }

    std::string getMapKey()
    {
        float key_x = DefRoundValue(x);
        float key_y = DefRoundValue(y);
        float key_z = z == CAN_NOT_FIND ? 0 :DefRoundValue(z);
        float key_s = DefRoundValue(trackS);

        float key_t = DefRoundValue(fabs(trackT));
        std::string key_t_str = trackT < 0 ? "negative" + std::to_string(key_t) : std::to_string(key_t);
        return std::to_string(key_x) + "_" + std::to_string(key_y) + "_" + 
        std::to_string(key_z) + "_roadid_" + 
        std::to_string(roadId) + "_laneid_" + std::to_string(laneId) + 
        "_trackS_" + std::to_string(key_s) + "_trackT_" + key_t_str;
    }
    std::string getMapKey4XYZ()
    {
        return std::to_string(DefRoundValue(x)) + "_" + std::to_string(DefRoundValue(y)) + "_" + std::to_string(z == CAN_NOT_FIND ? 0 : DefRoundValue(z));
    }

    inline std::string buildCjsonPointStr()
    {
        return "{" + std::to_string(DefRoundValue(x)) + ", " + std::to_string(DefRoundValue(y)) + ", " + std::to_string(DefRoundValue(z)) + "}";
    }

    bool isInvailidPointXYZ()
    {
        return x == CAN_NOT_FIND && y == CAN_NOT_FIND && z == 0;
    }
//#pragma endregion

//#pragma region private method
private:
    /**
     * @brief : 本地类释放函数
     * @author: TsunamiLee
     **/
    void dealloc();
//#pragma endregion

//#pragma region private attribute
private:
//#pragma endregion
};
