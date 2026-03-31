#pragma once

#include "CaePoint.h"

class CaeRect
{
//#pragma region public attribute
public:
    CaePoint LF;
    CaePoint LB;
    CaePoint RF;
    CaePoint RB;

    // 额外的属性 人行横道参考

    // 绑定对象的id 拓展使用（这里目前只用于人行横道使用）
    int bindObjId = CAN_NOT_FIND;  // 几何中心点坐标
    CaePoint centerPoint;
    // 长 宽 高
    double length = 0;
    double width = 0;
    double height = 0;

    // x, y, z 方向的大小
    double xSize = 0;
    double ySize = 0;
    double zSize = 0;

    // 输出参数 距离
    double out_distance = CAN_NOT_FIND;
//#pragma endregion

//#pragma region public method
public:
    CaeRect();
    ~CaeRect();
    CaeRect(CaePoint lf, CaePoint lb, CaePoint rf, CaePoint rb) {
        LF = lf;
        LB = lb;
        RF = rf;
        RB = rb;
    };

    bool operator==(const CaeRect& desRect) {
        return LF == desRect.LF && LB == desRect.LB && RF == desRect.RF && RB == desRect.RB;
    }

    bool operator!=(const CaeRect& desRect) {
        return LF != desRect.LF || LB != desRect.LB || RF != desRect.RF || RB != desRect.RB;
    }
    /// 判断检查点是否在矩形区域内
    inline bool GetIntersection(const CaePoint& check_point) const {
        double a11 = (this->LB.x - this->RB.x) * (check_point.y - this->RB.y)
                     - (check_point.x - this->RB.x) * (this->LB.y - this->RB.y);
        double a12 = (this->RF.x - this->LF.x) * (check_point.y - this->LF.y)
                     - (check_point.x - this->LF.x) * (this->RF.y - this->LF.y);
        double a21 = (this->LF.x - this->LB.x) * (check_point.y - this->LB.y)
                     - (check_point.x - this->LB.x) * (this->LF.y - this->LB.y);
        double a22 = (this->RB.x - this->RF.x) * (check_point.y - this->RF.y)
                     - (check_point.x - this->RF.x) * (this->RB.y - this->RF.y);

        return a11 * a12 >= 0 && a21 * a22 >= 0;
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
