#include "MapUtil.h"
#include <chrono>
#include <cfloat>
#include <cstring>
#include <stdio.h>
#include <fstream>
#include <iostream>
#if __cplusplus >= 201703L
#include <filesystem>
#include <cctype>
#include <locale>
#elif _WIN64 || _WIN32
#include <windows.h>
#include <stringapiset.h>
#elif __unix__ || __linux__
#include <dirent.h>
#include <sys/types.h>
#endif
#include <math.h>
#include <cmath>
#include <algorithm>
#include "hasht.h"
// #include <eigen3/Eigen/Dense>
using namespace std;

#define DefTwoPointDistance(arg1, arg2) \
    (sqrt(pow(arg1.x - arg2.x, 2) + pow(arg1.y - arg2.y, 2)))

std::string MapUtil::Int2String(int desParam)
{
    std::string result = std::to_string(desParam);
    return result;
}

int MapUtil::String2Int(std::string desStr)
{
    if (desStr.size() <= 0)
    {
        return CAN_NOT_FIND;
    }
    int result = atoi(desStr.c_str());
    return result;
}

float MapUtil::CalcIncludedAngle(float angle1, float angle2)
{
    float result = angle1 - angle2;
    result = fmod(result, M_PI * 2);
    return result;
}

uint32_t MapUtil::getUniqueId4PosAndId(float x, float y, float z, uint32_t id)
{
    std::string keyStr = std::to_string(DefRoundValue(x)) + "_" + std::to_string(DefRoundValue(y)) + "_" + std::to_string(DefRoundValue(z)) + "_" + std::to_string(id);
    return hash_compile_time(keyStr.c_str());
}

CaeFBDirType MapUtil::isSameDirection4AngleDevalue(float angleVlaue, float sameDirThreshod)
{
    float angle = fmod(angleVlaue, M_PI * 2);
    float maxAngle = 2 * M_PI;
    float minAngle = -2 * M_PI;
    if (angle >= 0)
    {
        if ((angle >= 0 && angle <= (sameDirThreshod) /*[0, pi/4]*/) || ((angle >= (maxAngle - sameDirThreshod)) && (angle <= (maxAngle))) /*[7pi/4, 2pi]*/)
        {
            return CaeFBDirType::front;
        }
        else if (angle >= (M_PI - sameDirThreshod) && angle <= (M_PI + sameDirThreshod) /*[0.75pi, 1.25pi]*/)
        {
            return CaeFBDirType::back;
        }
        return CaeFBDirType::all;
    }

    if ((angle > -sameDirThreshod && angle < 0 /*[-pi/4, 0)*/) || ((angle >= (minAngle)) && (angle <= (minAngle + sameDirThreshod)) /*[-2pi, -7pi/4]*/))
    {
        return CaeFBDirType::front;
    }
    else if ((angle >= -(M_PI + sameDirThreshod)) && (angle <= -(M_PI - sameDirThreshod)) /*[-0.75pi/4, -1.25pi]*/)
    {
        return CaeFBDirType::back;
    }
    return CaeFBDirType::all;
}

CaeTurningType MapUtil::getTurningDirection(float startHeading, float endHeading, bool isNeedJudgeRevers,
                                            float threshold)
{
    float startAngle = startHeading;
    float endAngle = endHeading;
    float devalueAngle = (endAngle - startAngle);
    if (devalueAngle > 2 * M_PI)
    {
        devalueAngle = fmod((endAngle - startAngle), 2 * M_PI);
    }
    CaeTurningType result = CaeTurningType::TurningType_None;
    if (((devalueAngle >= 0) && (devalueAngle <= threshold)) || ((devalueAngle >= 11 * threshold) && (devalueAngle <= M_PI * 2))
        // 负值
        || (devalueAngle <= 0 && devalueAngle >= -threshold) || ((devalueAngle <= -11 * threshold) && (devalueAngle >= -M_PI * 2)))
    {
        result = CaeTurningType::TurningType_None;
    }
    else if (((devalueAngle > threshold) && (devalueAngle <= 5 * threshold))
             // 负值
             || ((devalueAngle < -7 * threshold) && (devalueAngle > -11 * threshold)))
    {
        result = CaeTurningType::TurningType_Left;
    }
    else if (((devalueAngle > 5 * threshold) && (devalueAngle <= 7 * threshold)))
    {
        if (isNeedJudgeRevers)
        {
            result = CaeTurningType::TurningType_LReverse;
        }
        else if (devalueAngle <= M_PI)
        {
            result = CaeTurningType::TurningType_Left;
        }
        else
        {
            result = CaeTurningType::TurningType_Right;
        }
        result = CaeTurningType::TurningType_Left;
    }
    else if ((devalueAngle < -5 * threshold) && (devalueAngle >= -7 * threshold))
    {
        if (isNeedJudgeRevers)
        {
            result = CaeTurningType::TurningType_RReverse;
        }
        else if (devalueAngle >= -M_PI)
        {
            result = CaeTurningType::TurningType_Right;
        }
        else
        {
            result = CaeTurningType::TurningType_Left;
        }
    }
    else if (((devalueAngle > 7 * threshold) && (devalueAngle <= 11 * threshold))
             // 负值
             || ((devalueAngle < -threshold) && (devalueAngle >= -5 * threshold)))
    {
        result = CaeTurningType::TurningType_Right;
    }
    return result;
    return CaeTurningType();
}

float MapUtil::getHeadingAngleDevalue(float srcHeading, float desHeading)
{
    float firstHeading = fmod(srcHeading, 2 * M_PI);
    float secHeading = fmod(desHeading, 2 * M_PI);
    if (firstHeading < (-2 * M_PI))
    {
        firstHeading = fmod(firstHeading, -2 * M_PI);
    }
    if (secHeading < (-2 * M_PI))
    {
        secHeading = fmod(secHeading, -2 * M_PI);
    }

    return firstHeading - secHeading;
}

float MapUtil::Cross(CaePoint &O, CaePoint &A, CaePoint &B)
{
    return (A.x - O.x) * (B.y - O.y) - (A.y - O.y) * (B.x - O.x);
}

std::vector<float> MapUtil::PolynomialFittingCalc(std::vector<CaePoint> &pointList, int degree, bool /*is_x_axis*/)
{
    int n = pointList.size();
    int m = degree; // 三次多项式

    vector<vector<float>> A(m + 1, vector<float>(m + 1, 0));
    vector<float> B(m + 1, 0);

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j <= m; j++)
        {
            for (int k = 0; k <= m; k++)
            {
                if (j == 0 && k == 0)
                {
                    A[j][k] += 1;
                }
                else
                {
                    A[j][k] += pow(pointList[i].x, j + k);
                }
            }
            B[j] += pow(pointList[i].x, j) * pointList[i].y;
        }
    }

    // 高斯-约旦消元
    for (int i = 0; i <= m; i++)
    {
        float d = A[i][i];
        for (int j = i; j <= m; j++)
        {
            A[i][j] /= d;
        }
        B[i] /= d;
        for (int j = i + 1; j <= m; j++)
        {
            float d2 = A[j][i];
            for (int k = i; k <= m; k++)
            {
                A[j][k] -= d2 * A[i][k];
            }
            B[j] -= d2 * B[i];
        }
    }
    vector<float> res(m + 1);
    for (int i = m; i >= 0; i--)
    {
        for (int j = i + 1; j <= m; j++)
        {
            B[i] -= A[i][j] * res[j];
        }
        // std::cout<<"cof "<<i<<" value is " << B[i] <<std::endl;
        res[i] = std::isnan(B[i]) ? 0 : B[i];
    }
    return res;

    // gong shi 2
    // // 构建系数矩阵A
    // Eigen::MatrixXd A(pointList.size(), degree + 1);
    // Eigen::VectorXd b(pointList.size());

    // // 填充系数矩阵和误差向量
    // for (int i = 0; i < pointList.size(); ++i)
    // {
    //     for (int j = degree; j >= 0; --j)
    //     {
    //         float calcValue = pointList[i].x;
    //         if (!is_x_axis){
    //             calcValue  = pointList[i].y;
    //         }
    //         A(i, degree - j) = std::pow(calcValue, j);
    //     }
    //     b[i] = pointList[i].y;
    //     if (!is_x_axis)
    //     {
    //         b[i] = pointList[i].x;
    //     }

    // }

    // // 求解系数向量
    // Eigen::VectorXd coefficients = A.colPivHouseholderQr().solve(b);
    // // 拟合多项式
    // std::vector<float> resultList;
    // for (int i = degree; i >= 0; --i)
    // {
    //     std::cout<<"cof "<<i<<" value is " << coefficients[i] <<std::endl;
    //     resultList.push_back(coefficients(i));
    // }
    // return resultList;
}

float MapUtil::calcLineDistanceTwoPoint(CaePoint &firstPoint, CaePoint &secondPoint)
{
    auto yDevalue = firstPoint.x - secondPoint.x, xDevalue = firstPoint.y - secondPoint.y;
    return sqrt(pow(yDevalue, 2) + pow(xDevalue, 2));
}

CaePoint MapUtil::twoPointLineFormula(CaePoint &firstLinePoint1, CaePoint &firstLinePoint2, CaePoint &secondLinePoint1,
                                      CaePoint &secondLinePoint2)
{
    if (firstLinePoint1.x == firstLinePoint2.x && firstLinePoint1.y == firstLinePoint2.y)
    {
        // 一个点 不存在公式
        return CaePoint();
    }
    auto firstKB = getLineFunctionKB(firstLinePoint1, firstLinePoint2);
    float k1 = firstKB.first;
    float b1 = firstKB.second;

    auto secKB = getLineFunctionKB(secondLinePoint1, secondLinePoint2);
    float k2 = secKB.first;
    float b2 = secKB.second;

    if (k1 == k2 && b1 != b2)
    { // 两线平行
        return CaePoint();
    }
    else if (b1 == b2 && k1 != k2)
    { // 相较于x=0 的Y 点
        return CaePoint(0, b1, CAN_NOT_FIND);
    }
    else if (k1 == k2 && b1 == b2)
    { // 同一条线
        if (isInArea4Point(&firstLinePoint1, &secondLinePoint1, &secondLinePoint2))
        {
            return firstLinePoint1;
        }
        if (isInArea4Point(&firstLinePoint2, &secondLinePoint1, &secondLinePoint2))
        {
            return firstLinePoint2;
        }
        if (isInArea4Point(&secondLinePoint1, &firstLinePoint1, &firstLinePoint2))
        {
            return secondLinePoint1;
        }
        if (isInArea4Point(&secondLinePoint2, &firstLinePoint1, &firstLinePoint2))
        {
            return secondLinePoint2;
        }
        return CaePoint();
    }
    float resultX = firstLinePoint1.x;
    float resultY = firstLinePoint1.y;
    if (k1 != CAN_NOT_FIND && k2 != CAN_NOT_FIND)
    { // 两条线都不平行于 Y 轴
        resultX = (b1 - b2) / (k2 - k1);
        resultY = k1 * resultX + b1;
    }
    else if (k1 == CAN_NOT_FIND)
    { // 第一条直线是平行与Y 轴的线
        resultX = firstLinePoint1.x;
        if (k2 == 0)
        { // 第二条线是平行X 轴的线
            resultY = secondLinePoint1.y;
        }
        else
        {
            resultY = k2 * resultX + b2;
        }
    }
    else if (k1 == 0)
    { // 第一条线是平行X 轴的线
        resultY = firstLinePoint1.y;
        if (k2 == CAN_NOT_FIND)
        { // 第二条直线是平行与Y 轴的线
            resultX = secondLinePoint1.x;
        }
        else
        {
            resultX = (resultY - b2) / k2;
        }
    }
    else if (k2 == CAN_NOT_FIND)
    { // 第二条直线是平行与Y 轴的线
        resultX = secondLinePoint1.x;
        if (k1 == 0)
        { // 第一条线是平行X 轴的线
            resultY = firstLinePoint1.y;
        }
        else
        {
            resultY = k1 * resultX + b1;
        }
    }
    else if (k2 == 0)
    { // 第二条线是平行X 轴的线
        resultY = secondLinePoint1.y;
        if (k1 == CAN_NOT_FIND)
        { // 第一条直线是平行与Y 轴的线
            resultX = firstLinePoint1.x;
        }
        else
        {
            resultX = (resultY - b1) / k1;
        }
    }
    CaePoint resultPoint = CaePoint(resultX, resultY, CAN_NOT_FIND);
    if (isInArea4Point(&resultPoint, &firstLinePoint1, &firstLinePoint2) && isInArea4Point(&resultPoint, &secondLinePoint1, &secondLinePoint2))
    {
        return resultPoint;
    }
    return CaePoint();
}

/**
 * @brief 判断两条线段是否相交
 * @param A 第一条线段的第一个端点
 * @param B 第一条线段的第二个端点
 * @param C 第二条线段的第一个端点
 * @param D 第二条线段的第二个端点
 * @return bool 如果两条线段相交返回true，否则返回false
 *
 * 该函数通过快速排斥试验和跨立实验来判断两条线段是否相交:
 * 1. 快速排斥：检查两条线段的包围盒是否重叠
 * 2. 跨立试验：利用向量叉积判断两条线段是否相互跨立
 * 3. 特殊处理：当端点在另一条线段上时（共线情况）的判断
 */
bool MapUtil::TowLineSegmentIntersection(CaePoint &A, CaePoint &B, CaePoint &C, CaePoint &D)
{
    double d1 = Cross(A, B, C);
    double d2 = Cross(A, B, D);
    double d3 = Cross(C, D, A);
    double d4 = Cross(C, D, B);
    const double eps = 1e-9;

    // 快速排斥：检查包围盒
    if (std::max(A.x, B.x) < std::min(C.x, D.x) - eps ||
        std::max(C.x, D.x) < std::min(A.x, B.x) - eps ||
        std::max(A.y, B.y) < std::min(C.y, D.y) - eps ||
        std::max(C.y, D.y) < std::min(A.y, B.y) - eps) {
        return false;
    }

    // 跨立实验
    if (d1 * d2 < -eps && d3 * d4 < -eps) return true;

    // 检查端点是否在另一线段上（处理共线情况）
    if (std::abs(d1) < eps && MapUtil::PointIsInPointsLineArea(C, A, B)) return true;
    if (std::abs(d2) < eps && MapUtil::PointIsInPointsLineArea(D, B, A)) return true;
    if (std::abs(d3) < eps && MapUtil::PointIsInPointsLineArea(A, D, C)) return true;
    if (std::abs(d4) < eps && MapUtil::PointIsInPointsLineArea(B, D, C)) return true;

    return false;
}
bool MapUtil::IsCurveIntersectSegment(std::vector<CaePoint> &centerLinePoints, CaePoint &stopLinePoint1, CaePoint &stopLinePoint2)
{
    // 检查曲线是否有效（至少需要两个点才能构成一条线段）
    if (centerLinePoints.size() < 2) return false; // 无效曲线

    // 遍历曲线上的所有线段，检查是否与给定线段相交
    for (size_t i = 0; i < centerLinePoints.size() - 1; ++i) {
        CaePoint& p1 = centerLinePoints[i];
        CaePoint& p2 = centerLinePoints[i + 1];
        // 使用线段相交判断函数检测当前曲线线段是否与目标线段相交
        if (TowLineSegmentIntersection(p1, p2, stopLinePoint1, stopLinePoint2)) {
            return true; // 任一折线段相交即返回
        }
    }
    return false; // 无相交
}
bool MapUtil::getVerticalIntersectionPoint4Point2Line(CaePoint *pDesPoint, float lineK, float lineB,
                                                      CaePoint &out_interSectionPoint)
{
    if (DefIsInvalidPointer(pDesPoint) || (*pDesPoint) == CaePoint())
    {
        return false;
    }
    if (lineK == CAN_NOT_FIND)
    { // 平行Y轴的直线
        if (pDesPoint->x == -lineB)
        {
            out_interSectionPoint = *pDesPoint;
            return true;
        }
        float outY = pDesPoint->y;
        float outX = -lineB;
        out_interSectionPoint.x = outX;
        out_interSectionPoint.y = outY;
        return true;
    }
    else if (lineK == 0)
    {
        if (pDesPoint->y == lineB)
        {
            out_interSectionPoint = *pDesPoint;
            return true;
        }
        float outX = pDesPoint->x;
        float outY = lineB;
        out_interSectionPoint.x = outX;
        out_interSectionPoint.y = outY;
        return true;
    }
    if (DoubleIsEqual(lineK * pDesPoint->x + lineB, pDesPoint->y))
    {
        out_interSectionPoint = *pDesPoint;
        return true;
    }
    float verticalLineK = -(1 / lineK);
    float verticalLineB = pDesPoint->y - verticalLineK * pDesPoint->x;
    auto tempPoint = twoLineInersectionPoint(lineK, lineB, verticalLineK, verticalLineB);
    if (tempPoint != CaePoint())
    {
        out_interSectionPoint = tempPoint;
        return true;
    }
    return false;
}

CaeLRDirType MapUtil::pointDir4SrcPoint(float x, float y, float srcX, float srcY)
{
    if (MapUtil::DoubleIsEqual(srcX, x))
    {
        return DoubleIsEqual(srcY, y) ? CaeLRDirType::none : y > srcY ? CaeLRDirType::left : CaeLRDirType::right;
    }
    if (MapUtil::DoubleIsEqual(srcY, y))
    {
        return DoubleIsEqual(srcX, x) ? CaeLRDirType::none : x > srcX ? CaeLRDirType::right : CaeLRDirType::left;
    }
    CaePoint firstPoint(x, y);
    CaePoint secondPoint(srcX, srcY);
    auto lineKBPair = MapUtil::getLineFunctionKB(secondPoint, firstPoint);
    // 当连线角度在0到π之间时，判定为目标点在源点左侧
    if (lineKBPair.first > 0 && lineKBPair.first < M_PI)
    {
        return CaeLRDirType::left;
    }
    
    
    return CaeLRDirType::right;
}

float MapUtil::CalcPoint2LineDistance(CaePoint &srcPoint, float srcHeading, CaePoint &desPoint, bool &out_isFront)
{
    // 计算从srcPoint到desPoint的向量
    double deltaX = desPoint.x - srcPoint.x;
    double deltaY = desPoint.y - srcPoint.y;
    
    // 计算从srcPoint沿着heading方向的单位向量
    double dirX = cos(srcHeading);
    double dirY = sin(srcHeading);
    
    // 计算desPoint到srcPoint的向量在方向向量上的投影长度
    double projectionLength = deltaX * dirX + deltaY * dirY;
    
    // 判断desPoint是否在srcPoint的前方（投影长度为正表示前方）
    out_isFront = projectionLength >= 0;
    
    // 计算垂直距离（使用向量叉积的模除以方向向量的模）
    // 叉积的模 = |deltaX * dirY - deltaY * dirX|
    float out_distance = fabs(deltaX * dirY - deltaY * dirX);
    
    return out_distance;
}

float MapUtil::dis4Point2Line(CaePoint *pDesPoint, float k, float b)
{
    if (DefIsInvalidPointer(pDesPoint))
    {
        return CAN_NOT_FIND;
    }
    if (k == CAN_NOT_FIND)
    {
        if (pDesPoint->x == -b)
        {
            return 0;
        }
        return fabs(-b - pDesPoint->x);
    }

    if (((k * pDesPoint->x) + b) == pDesPoint->y)
    {
        return 0;
    }

    CaePoint interSectionPoint;
    if (getVerticalIntersectionPoint4Point2Line(pDesPoint, k, b, interSectionPoint))
    {
        return sqrt(pow((interSectionPoint.x - pDesPoint->x), 2) + pow((interSectionPoint.y - pDesPoint->y), 2));
    }
    return CAN_NOT_FIND;
}

bool MapUtil::dis4Point2LineList(CaePoint *pDesPoint, std::vector<LineSegmentParamStruct> &lineKBList)
{
    if (DefIsInvalidPointer(pDesPoint))
    {
        return false;
    }
    for (auto iter = lineKBList.begin(); iter != lineKBList.end(); iter++)
    {
        auto temp = dis4Point2Line(pDesPoint, iter->k, iter->b);

        iter->distance = temp;
    }
    return true;
}

CaePoint MapUtil::twoLineInersectionPoint(float firstK, float firstB, float secondK, float secondB)
{
    float k1 = firstK;
    float b1 = firstB;
    float k2 = secondK;
    float b2 = secondB;

    if (k1 == k2 && b1 != b2)
    { // 两线平行
        return CaePoint();
    }
    else if (b1 == b2 && k1 != k2)
    { // 相较于x=0 的Y 点
        return CaePoint(0, b1, CAN_NOT_FIND);
    }
    else if (k1 == k2 && b1 == b2)
    { // 同一条线
        return CaePoint(DBL_MAX, DBL_MAX, DBL_MAX);
    }
    float resultX = CAN_NOT_FIND;
    float resultY = CAN_NOT_FIND;
    if (k1 != CAN_NOT_FIND && k2 != CAN_NOT_FIND)
    { // 两条线都不平行于 Y 轴
        resultX = (b1 - b2) / (k2 - k1);
        resultY = k1 * resultX + b1;
    }
    else if (k1 == CAN_NOT_FIND)
    { // 第一条直线是平行与Y 轴的线
        resultX = -b1;
        if (k2 == 0)
        { // 第二条线是平行X 轴的线
            resultY = b2;
        }
        else
        {
            resultY = k2 * resultX + b2;
        }
    }
    else if (k1 == 0)
    { // 第一条线是平行X 轴的线
        resultY = b1;
        if (k2 == CAN_NOT_FIND)
        { // 第二条直线是平行与Y 轴的线
            resultX = -b2;
        }
        else
        {
            resultX = (resultY - b2) / k2;
        }
    }
    else if (k2 == CAN_NOT_FIND)
    { // 第二条直线是平行与Y 轴的线
        resultX = -b2;
        if (k1 == 0)
        { // 第一条线是平行X 轴的线
            resultY = b1;
        }
        else
        {
            resultY = k1 * resultX + b1;
        }
    }
    else if (k2 == 0)
    { // 第二条线是平行X 轴的线
        resultY = b2;
        if (k1 == CAN_NOT_FIND)
        { // 第一条直线是平行与Y 轴的线
            resultX = -b1;
        }
        else
        {
            resultX = (resultY - b1) / k1;
        }
    }
    return CaePoint(resultX, resultY, CAN_NOT_FIND);
}

CaePoint MapUtil::getRectCenterPoint(CaeRect *pDesRect)
{
    if (DefIsInvalidPointer(pDesRect))
    {
        return CaePoint();
    }
    if (pDesRect->LF == pDesRect->RF && pDesRect->RF == pDesRect->LB && pDesRect->RF == pDesRect->RB)
    { // 这个矩形是一个点
        return pDesRect->LF;
    }
    // 对角线交点
    auto firstLineKB = getLineFunctionKB(pDesRect->LF, pDesRect->RB);
    auto secondLineKB = getLineFunctionKB(pDesRect->RF, pDesRect->LB);
    return twoLineInersectionPoint(firstLineKB.first, firstLineKB.second, secondLineKB.first, secondLineKB.second);
}

std::pair<float, float> MapUtil::getLineFunctionKB(CaePoint &firstPoint, CaePoint &secondPoint)
{

    float k = 0;
    float b = 0;
    if (!DoubleIsEqual(firstPoint.x, secondPoint.x))
    {
        k = (secondPoint.y - firstPoint.y) / (secondPoint.x - firstPoint.x);
        b = firstPoint.y - k * firstPoint.x;
    }
    else
    {
        if (DoubleIsEqual(firstPoint.y, secondPoint.y))
        {
            return {CAN_NOT_FIND, CAN_NOT_FIND};
        }
        k = CAN_NOT_FIND;
        b = -firstPoint.x;
    }
    return {k, b};
}

std::pair<float, float> MapUtil::getLineFunctionKB(CaePoint &firstPoint, float heading)
{
    std::pair<float, float> result = {CAN_NOT_FIND, CAN_NOT_FIND};
    float alphaValue = fmod(heading, M_PI * 2);
    float k = CAN_NOT_FIND;
    float b = CAN_NOT_FIND;
    float m_pi_3_2 = M_PI * 3 / 2;
    if (MapUtil::DoubleIsEqual(m_pi_3_2, fabs(heading), 100))
    {
        std::cout<< "MapUtil::getLineFunctionKB: heading = " << heading << std::endl;
    }
    
    if (DoubleIsEqual(fabs(heading), M_PI_2, 100) || DoubleIsEqual(fabs(heading), M_PI * 1.5, 100))
    {
        return {CAN_NOT_FIND, firstPoint.x};
    }
    else if (DoubleIsEqual(fabs(heading), 0, 100)|| DoubleIsEqual(fabs(heading), M_PI, 100) || DoubleIsEqual(fabs(heading), M_PI * 2, 100))
    {
        return {0, firstPoint.y};
    }

    k = tan(alphaValue);
    b = firstPoint.y - (k * firstPoint.x);
    result = {k, b};
    return result;
}

std::pair<float, float> MapUtil::getLineFunctionKBWithMoveCarHeading(float k, float b, float heandingAngle,
                                                                       float moveWidth)
{
    heandingAngle = fmod(heandingAngle, M_PI * 2);
    if (k == CAN_NOT_FIND)
    {
        if ((heandingAngle <= M_PI && heandingAngle >= 0) || ((heandingAngle) > -M_PI * 2 && (heandingAngle) <= -M_PI_2 * 3))
        {
            b -= moveWidth;
        }
        else
        {
            b += moveWidth;
        }
    }
    else if (k > 0)
    {
        float dy = 0;
        if (cos(heandingAngle) != 0)
        {
            dy = moveWidth / cos(heandingAngle);
        }
        if (heandingAngle > 0 || heandingAngle < -3 * M_PI_2)
        {
            b += dy;
        }
        else
        {
            b -= dy;
        }
    }
    else if (k < 0)
    {
        float dy = 0;
        if (cos(heandingAngle) != 0)
        {
            dy = moveWidth / cos(heandingAngle);
        }
        if ((heandingAngle > M_PI_2 && heandingAngle < M_PI) || (heandingAngle > -3 * M_PI_2 && heandingAngle < -M_PI))
        {
            b -= dy;
        }
        else
        {
            b += dy;
        }
    }
    else
    {
        if ((heandingAngle >= -M_PI_2 && heandingAngle <= M_PI_2) || (fabs(heandingAngle) > 3 * M_PI_2 && fabs(heandingAngle) <= M_PI * 2))
        {
            b += moveWidth;
        }
        else
        {
            b -= moveWidth;
        }
    }

    return {k, b};
}

CaeLRDirType MapUtil::GetPointAtLineLRDir(float k, float b, float heading, CaePoint &desPoint)
{
    heading = fmod(heading, M_PI * 2);
    if (k == CAN_NOT_FIND)
    {
        if (DoubleIsEqual(desPoint.x, -b))
        {
            return CaeLRDirType::none;
        }
        else if (desPoint.x > -b)
        {
            if ((heading > 0 && heading < M_PI) || (heading > M_PI * -2 && heading < -M_PI))
            {
                return CaeLRDirType::right;
            }
            return CaeLRDirType::left;
        }
        else
        {
            if ((heading > 0 && heading < M_PI) || (heading > M_PI * -2 && heading < -M_PI))
            {
                return CaeLRDirType::left;
            }
            return CaeLRDirType::right;
        }
    }
    else if (k == 0)
    {
        if (DoubleIsEqual(desPoint.y, b))
        {
            return CaeLRDirType::none;
        }
        else if (desPoint.y > b)
        {
            if ((heading > -M_PI_2 && heading < M_PI_2) || (heading > 3 * M_PI_2 && heading <= 2 * M_PI) || (heading >= -2 * M_PI && heading < M_PI_2 * -3))
            {
                return CaeLRDirType::left;
            }
            return CaeLRDirType::right;
        }
        else
        {
            if ((heading > -M_PI_2 && heading < M_PI_2) || (heading > 3 * M_PI_2 && heading <= 2 * M_PI) || (heading >= -2 * M_PI && heading < M_PI_2 * -3))
            {
                return CaeLRDirType::right;
            }
            return CaeLRDirType::left;
        }
    }
    float funcY = k * desPoint.x + b;
    if (DoubleIsEqual(funcY, desPoint.y))
    {
        return CaeLRDirType::none;
    }
    else if (k > 0)
    {
        if ((heading > 0 && heading < M_PI) || (heading > M_PI * -2 && heading < -M_PI))
        {
            return (funcY < desPoint.y) ? CaeLRDirType::left : CaeLRDirType::right;
        }
        return (funcY < desPoint.y) ? CaeLRDirType::right : CaeLRDirType::left;
    }

    if ((heading > 0 && heading < M_PI) || (heading > M_PI * -2 && heading < -M_PI))
    {
        return (funcY < desPoint.y) ? CaeLRDirType::right : CaeLRDirType::left;
    }
    return (funcY < desPoint.y) ? CaeLRDirType::left : CaeLRDirType::right;
}

CaeFBDirType MapUtil::PointDir2Point(CaePoint &startPoint, float heandingAngle, CaePoint &desPoint)
{
    std::pair<float, float> linePair = getLineFunctionKB(startPoint, heandingAngle);

    if (DoubleIsEqual(0, linePair.first))
    {
        if ((-M_PI_2 < heandingAngle && heandingAngle < M_PI_2) ||
            (2 * M_PI >= heandingAngle && heandingAngle > M_PI_2 * 3) ||
            (-2 * M_PI <= heandingAngle && heandingAngle < -M_PI_2 * 3))
        {
            if (desPoint.x > startPoint.x)
            {
                return CaeFBDirType::front;
            }
            else if (desPoint.x < startPoint.x)
            {
                return CaeFBDirType::back;
            }
            return CaeFBDirType::none;
        }

        if (desPoint.x > startPoint.x)
        {
            return CaeFBDirType::back;
        }
        else if (desPoint.x < startPoint.x)
        {
            return CaeFBDirType::front;
        }
        return CaeFBDirType::all;
    }

    if (CAN_NOT_FIND == linePair.first)
    {
        if ((-M_PI * 2 < heandingAngle && heandingAngle < -M_PI) || (M_PI > heandingAngle && heandingAngle > 0))
        {
            if (desPoint.y > startPoint.y)
            {
                return CaeFBDirType::front;
            }
            else if (desPoint.y < startPoint.y)
            {
                return CaeFBDirType::back;
            }
            return CaeFBDirType::all;
        }

        if (desPoint.y > startPoint.y)
        {
            return CaeFBDirType::back;
        }
        else if (desPoint.y < startPoint.y)
        {
            return CaeFBDirType::front;
        }
        return CaeFBDirType::all;
    }

    CaePoint intersectionPoint;
    if (getVerticalIntersectionPoint4Point2Line(&desPoint, linePair.first, linePair.second, intersectionPoint))
    {

        if (intersectionPoint.y > startPoint.y)
        {
            if ((0 < heandingAngle && heandingAngle < M_PI) || (-M_PI > heandingAngle && heandingAngle > -M_PI * 2))
            {
                return CaeFBDirType::front;
            }
            return CaeFBDirType::back;
        }
        else if (intersectionPoint.y < startPoint.y)
        {
            if ((0 < heandingAngle && heandingAngle < M_PI) || (-M_PI > heandingAngle && heandingAngle > -M_PI * 2))
            {
                return CaeFBDirType::back;
            }
            return CaeFBDirType::front;
        }
        return CaeFBDirType::all;
    }
    return CaeFBDirType::none;
}

CaePoint MapUtil::getDisPoint(float k, float b, CaePoint *pStartPoint, float distance, CaeFBDirType xDir)
{
    if (DefIsInvalidPointer(pStartPoint))
    {
        return CaePoint();
    }
    distance = xDir == CaeFBDirType::front ? fabs(distance) : -fabs(distance);
    if (k == CAN_NOT_FIND)
    { // 平行与Y 轴
        return CaePoint(pStartPoint->x + distance, pStartPoint->y, pStartPoint->z);
    }
    if (k == 0)
    { // 平行于X 轴
        return CaePoint(pStartPoint->x, pStartPoint->y + distance, pStartPoint->z);
    }
    
    if (!MapUtil::DoubleIsEqual((k * pStartPoint->x + b), pStartPoint->y))
    {
        return CaePoint();
    }
    float A = pow(k, 2) + 1;
    float B = 0 - 2 * (pStartPoint->x + pStartPoint->y * k);
    float C = pow(pStartPoint->y, 2) + pow(pStartPoint->x, 2) - 2 * b * pStartPoint->y + pow(b, 2) + pow(distance, 2);
    auto resultPair = solveXTwoFunctionRoot(A, B, C);
    float resultX = resultPair.first;
    if (xDir == CaeFBDirType::front)
    {
        if (resultPair.first < resultPair.second)
        {
            resultX = resultPair.second;
        }
    }
    else
    {
        if (resultPair.first > resultPair.second)
        {
            resultX = resultPair.second;
        }
    }
    float resultY = k * resultX + b;
    return CaePoint(resultX, resultY, pStartPoint->z);
}

CaePoint MapUtil::getMoveDisPoint(CaePoint *pStartPoint, float heading, float distance)
{
    heading = DefRoundValue(heading);
    // 将航向角标准化到 [0, 2π) 范围内
    heading = fmod(heading, M_PI * 2);
    if (heading < 0) {
        heading += M_PI * 2;
    }

    if (MapUtil::DoubleIsEqual(0, heading, 100) || MapUtil::DoubleIsEqual(M_PI * 2, heading, 100) || MapUtil::DoubleIsEqual(-M_PI * 2, heading, 100))
    {// x正方向
        return CaePoint(pStartPoint->x + distance, pStartPoint->y, pStartPoint->z);
    }else if (MapUtil::DoubleIsEqual(M_PI, heading, 100) || MapUtil::DoubleIsEqual(-M_PI, heading, 100))
    {// x负方向
        
        return CaePoint(pStartPoint->x - distance, pStartPoint->y, pStartPoint->z);
    }else if (MapUtil::DoubleIsEqual(M_PI_2, heading, 100) || MapUtil::DoubleIsEqual(-M_PI_2 * 3, heading, 100))
    {// y 正方向
        
        return CaePoint(pStartPoint->x, pStartPoint->y + distance, pStartPoint->z);
    }else if (MapUtil::DoubleIsEqual(M_PI_2 * 3, heading, 100) || MapUtil::DoubleIsEqual(M_PI_2 * -1, heading, 100))
    {// y 负方向
        return CaePoint(pStartPoint->x, pStartPoint->y - distance, pStartPoint->z);
    }

    // 检查输入参数的有效性
    if (fabs(distance) < -Def_Epsilon) {
        throw std::invalid_argument("Distance cannot be negative");
    }
    
    // 处理距离为0的特殊情况
    if (fabs(distance) < Def_Epsilon) {
        return *pStartPoint;
    }
    
    heading = DefRoundValue(heading);

    // 计算实际移动方向的角度
    double moveAngle = heading;
    if (distance > 0) {
        moveAngle = heading;  // 正向：沿航向角方向
    } else {
        moveAngle = heading + M_PI;  // 反向：航向角+180度
    }
    moveAngle = fmod(heading, M_PI * 2);
    
    // 计算平移向量
    double dx = distance * std::cos(moveAngle);
    double dy = distance * std::sin(moveAngle);
    
    // 返回平移后的坐标
    return CaePoint(pStartPoint->x + dx, pStartPoint->y + dy, pStartPoint->z);

    // if (DefIsInvalidPointer(pStartPoint))
    // {
    //     return CaePoint();
    // }
    // auto lineKBPair = getLineFunctionKB(*pStartPoint, heading);
    // heading = fmod(heading, M_PI * 2);
    // CaeFBDirType dir = CaeFBDirType::front;
    // if (lineKBPair.first == CAN_NOT_FIND)
    // {// 平行与Y
    //     dir = distance > 0 ? CaeFBDirType::front : CaeFBDirType::back;
    // }
    // else if (lineKBPair.first >= 0)
    // {// 平行于X
        
    //     dir = distance > 0 ? CaeFBDirType::front : CaeFBDirType::back;
    // }
    // else
    // {
    //     if ((heading >= 0 && heading <= M_PI_2) || (heading > M_PI_2 * 3 && heading <= M_PI * 2) || (heading <= 0 && heading >= -M_PI_2) || (heading <= (-3 * M_PI_2) && heading >= (-M_PI * 2)))
    //     {
    //         dir = CaeFBDirType::back;
    //     }
    // }
    // return getDisPoint(lineKBPair.first, lineKBPair.second, pStartPoint, distance, dir);
}

bool MapUtil::isInAreaPoints4XY(CaePoint desPoint, std::vector<CaePoint> areaPointList)
{
    if (areaPointList.size() <= 0)
    {
        return false;
    }
    if (areaPointList.size() == 1)
    {
        return (desPoint.x == areaPointList.begin()->x && desPoint.y == areaPointList.begin()->y);
    }
    using namespace std;

    vector<LineSegmentParamStruct> lineSegmentList;
    for (auto pointIter = areaPointList.begin(); pointIter != areaPointList.end(); pointIter++)
    {
        if (pointIter == areaPointList.begin())
        {
            continue;
        }
        CaePoint prePoint = *(pointIter - 1);
        CaePoint curPoint = *pointIter;
        auto kbPair = getLineFunctionKB(prePoint, curPoint);
        float itemK = kbPair.first;
        float itemB = kbPair.second;
        LineSegmentParamStruct itemStruct{itemK, itemB, prePoint, curPoint};
        lineSegmentList.push_back(itemStruct);

        if (pointIter == (areaPointList.end() - 1))
        {
            kbPair = getLineFunctionKB(*areaPointList.begin(), curPoint);
            float lastLineK = kbPair.first;
            float lastLineB = kbPair.second;
            LineSegmentParamStruct lastItemStruct{lastLineK, lastLineB, curPoint, *areaPointList.begin()};
            lineSegmentList.push_back(lastItemStruct);
        }
    }

    int resultCount = 0;
    LineSegmentParamStruct desPointLine{0, desPoint.y, desPoint, CaePoint(DBL_MAX, desPoint.y, 0)};
    for (auto lineSegIter = lineSegmentList.begin(); lineSegIter != lineSegmentList.end(); lineSegIter++)
    {
        if (desPointLine.k == lineSegIter->k && desPointLine.b == lineSegIter->b)
        { // 如果射线 kb和线重合代表点落在线上
            if (isInArea4LineSection(desPointLine.startPoint.x, lineSegIter->startPoint.x, lineSegIter->endPoint.x))
            { // 因为是水平射线 所以只需要比对x
                return true;
            }
        }
        auto intersectionPoint = MapUtil::twoLineInersectionPoint(desPointLine.k, desPointLine.b, lineSegIter->k, lineSegIter->b);
        if (intersectionPoint == CaePoint())
        {
            continue;
        }
        if (MapUtil::isInArea4LineSection(intersectionPoint.x, lineSegIter->startPoint.x, lineSegIter->endPoint.x) && MapUtil::isInArea4LineSection(intersectionPoint.y, lineSegIter->startPoint.y, lineSegIter->endPoint.y))
        {
            if (intersectionPoint.x >= desPointLine.startPoint.x)
            {
                resultCount++;
            }
        }
    }

    return (resultCount > 0 && (resultCount % 2 != 0));
}

std::vector<CaePoint> MapUtil::getIntersectionPointList4Rect(float k, float b, CaeRect *pDesRect)
{
    std::vector<CaePoint> resultList;
    if (DefIsInvalidPointer(pDesRect) || *pDesRect == CaeRect())
    {
        return resultList;
    }
    std::vector<LineSegmentParamStruct> lineSegmentList;
    auto lineKB = getLineFunctionKB(pDesRect->RF, pDesRect->LF);
    lineSegmentList.push_back(LineSegmentParamStruct(lineKB.first, lineKB.second, pDesRect->RF, pDesRect->LF));

    lineKB = getLineFunctionKB(pDesRect->LF, pDesRect->LB);
    lineSegmentList.push_back(LineSegmentParamStruct(lineKB.first, lineKB.second, pDesRect->LF, pDesRect->LB));

    lineKB = getLineFunctionKB(pDesRect->LB, pDesRect->RB);
    lineSegmentList.push_back(LineSegmentParamStruct(lineKB.first, lineKB.second, pDesRect->LB, pDesRect->RB));

    lineKB = getLineFunctionKB(pDesRect->RB, pDesRect->RF);
    lineSegmentList.push_back(LineSegmentParamStruct(lineKB.first, lineKB.second, pDesRect->RB, pDesRect->RF));

    //int resultCount = 0;
    LineSegmentParamStruct desPointLine{k, b, CaePoint(DBL_MIN, DBL_MIN, 0), CaePoint(DBL_MAX, DBL_MAX, 0)};
    for (auto lineSegIter = lineSegmentList.begin(); lineSegIter != lineSegmentList.end(); lineSegIter++)
    {
        if (desPointLine.k == lineSegIter->k && desPointLine.b == lineSegIter->b)
        { // 同一条线
            resultList.push_back(lineSegIter->startPoint);
            resultList.push_back(lineSegIter->endPoint);
            continue;
        }
        auto intersectionPoint =
            MapUtil::twoLineInersectionPoint(desPointLine.k, desPointLine.b, lineSegIter->k, lineSegIter->b);
        if (intersectionPoint == CaePoint())
        {
            continue;
        }
        if (MapUtil::isInArea4Point(&intersectionPoint, &lineSegIter->startPoint, &lineSegIter->endPoint))
        {
            resultList.push_back(intersectionPoint);
        }
    }
    return resultList;
}

CaePoint MapUtil::getLateralOffsetPoint(CaePoint &srcPoint, float heading, float distance, bool isLeft)
{
    
    heading = DefRoundValue(heading);
    // 将航向角标准化到 [0, 2π) 范围内
    heading = fmod(heading, M_PI * 2);
    if (heading < 0) {
        heading += M_PI * 2;
    }

    if (MapUtil::DoubleIsEqual(0, heading, 100) || MapUtil::DoubleIsEqual(M_PI * 2, heading, 100) || MapUtil::DoubleIsEqual(-M_PI * 2, heading, 100))
    {// x正方向
        if (isLeft)
        {
            return CaePoint(srcPoint.x, srcPoint.y + distance);
        }else {
            return CaePoint(srcPoint.x, srcPoint.y - distance);
        }
    }else if (MapUtil::DoubleIsEqual(M_PI, heading, 100) || MapUtil::DoubleIsEqual(-M_PI, heading, 100))
    {// x负方向
        if (!isLeft)
        {
            return CaePoint(srcPoint.x, srcPoint.y + distance);
        }else {
            return CaePoint(srcPoint.x, srcPoint.y - distance);
        }
    }else if (MapUtil::DoubleIsEqual(M_PI_2, heading, 100) || MapUtil::DoubleIsEqual(-M_PI_2 * 3, heading, 100))
    {// y 正方向
        if (!isLeft)
        {
            return CaePoint(srcPoint.x + distance, srcPoint.y);
        }else {
            return CaePoint(srcPoint.x - distance, srcPoint.y);
        }
    }else if (MapUtil::DoubleIsEqual(M_PI_2 * 3, heading, 100) || MapUtil::DoubleIsEqual(M_PI_2 * -1, heading, 100))
    {// y 负方向
        if (!isLeft)
        {
            return CaePoint(srcPoint.x - distance, srcPoint.y);
        }else {
            return CaePoint(srcPoint.x + distance, srcPoint.y);
        }
    }
    // 计算左右偏移的航向角
    // 左偏移: 航向角 + π/2
    // 右偏移: 航向角 - π/2
    float lateralHeading = isLeft ? heading + M_PI_2 : heading - M_PI_2;
    
    // 计算平移向量
    double dx = distance * std::cos(lateralHeading);
    double dy = distance * std::sin(lateralHeading);
    // 返回平移后的坐标
    return CaePoint(srcPoint.x + dx, srcPoint.y + dy, srcPoint.z);
}

bool MapUtil::PointIsInPointsLineArea(CaePoint &desPoint, CaePoint &startPoint, CaePoint &endPoint)
{
    return std::min(startPoint.x, endPoint.x) <= desPoint.x + 1e-9 && desPoint.x <= std::max(startPoint.x, endPoint.x) + 1e-9 &&
           std::min(startPoint.y, endPoint.y) <= desPoint.y + 1e-9 && desPoint.y <= std::max(startPoint.y, endPoint.y) + 1e-9;
}

bool MapUtil::isInArea4LineSection(float s, float startS, float endS)
{
    if (MapUtil::DoubleIsEqual(s, startS, 100) || MapUtil::DoubleIsEqual(s, endS, 100))
    {
        return true;
    }
    return (s >= startS && s <= endS) || (s >= endS && s <= startS);
    
    // float resultfloat = ((s - startS) * (s - endS));
    // return resultfloat <= 0.001; // 精度调整
}

bool MapUtil::isInArea4Point(CaePoint *pDesPoint, CaePoint *pStartPoint, CaePoint *pEndPoint)
{
    if (DefIsInvalidPointer(pStartPoint) || DefIsInvalidPointer(pEndPoint) || DefIsInvalidPointer(pDesPoint))
    {
        return false;
    }
    if (pStartPoint == pEndPoint)
    {
        return pDesPoint == pStartPoint;
    }
    auto kbPair = getLineFunctionKB(*pStartPoint, *pEndPoint);
    if (kbPair.first == CAN_NOT_FIND)
    {
        if (DoubleIsEqual(pDesPoint->x, pStartPoint->x) && isInArea4LineSection(pDesPoint->y, pStartPoint->y, pEndPoint->y))
        {
            return true;
        }
    }
    else if (kbPair.first == 0)
    {
        if (DoubleIsEqual(pDesPoint->y, pStartPoint->y) && isInArea4LineSection(pDesPoint->x, pStartPoint->x, pEndPoint->x))
        {
            return true;
        }
    }
    else
    {
        float calcYVlaue = kbPair.first * pDesPoint->x + kbPair.second;
        if (DoubleIsEqual((calcYVlaue), pDesPoint->y))
        {
            if (isInArea4LineSection(pDesPoint->x, pStartPoint->x, pEndPoint->x) && isInArea4LineSection(pDesPoint->y, pStartPoint->y, pEndPoint->y))
            {
                return true;
            }
        }
    }
    return false;
}

bool MapUtil::isHaveIntersection2LineSection(float srcStartX, float srcEndX, float desStartX, float desEndX)
{
    float srcMinX = srcStartX;
    float srcMaxX = srcEndX;
    float desMinX = desStartX;
    float desMaxX = desEndX;
    if (srcStartX > srcEndX)
    {
        srcMinX = srcEndX;
        srcMaxX = srcStartX;
    }
    if (desMinX > desEndX)
    {
        desMinX = desEndX;
        desMaxX = desStartX;
    }
    return !(srcMinX > desMaxX || srcMaxX < desMaxX);
}

std::pair<CaePoint, CaePoint> MapUtil::countRoundOrg(CaePoint &startPoint, CaePoint &endPoint, float r, float /*alphaValue*/)
{
    float startX = startPoint.x, endX = endPoint.x, startY = startPoint.y, endY = endPoint.y;
    float c1 = (endX * endX - startX * startX + endY * endY - startY * startY) / (2 * (endX - startX));
    if (endX == startX && endY != startY)
    { // 同一条直线上
        float resultY = (endY > startY ? startY : endY) + (fabs(endY - startY) / 2);
        return {CaePoint(endX, resultY, 0), CaePoint()};
    }
    else if (endY == startY && endX != startX)
    {
        float resultX = (endX > startX ? startX : endX) + (fabs(endX - startX) / 2);
        return {CaePoint(resultX, endY, 0), CaePoint()};
    }
    float c2 = (endY - startY) / (endX - startX); // 斜率
    float A = (c2 * c2 + 1);
    float B = (2 * startX * c2 - 2 * c1 * c2 - 2 * startY);
    float C = startX * startX - 2 * startX * c1 + c1 * c1 + startY * startY - r * r;
    auto resultYPair = solveXTwoFunctionRoot(A, B, C);
    float resultX1 = CAN_NOT_FIND, resultX2 = CAN_NOT_FIND;
    if (resultYPair.first != CAN_NOT_FIND)
    {
        resultX1 = c1 - c2 * resultYPair.first;
    }
    if (resultYPair.second != CAN_NOT_FIND)
    {
        resultX2 = c1 - c2 * resultYPair.second;
    }
    return {CaePoint(resultX1, resultYPair.first, CAN_NOT_FIND), CaePoint(resultX2, resultYPair.second, CAN_NOT_FIND)};
}

std::vector<CaePoint> MapUtil::GetIntersectionList4Polygon(float lineK, float lineB, std::vector<CaePoint> &polygonPointList)
{
    std::vector<CaePoint> resultList;
    auto firstPointIter = polygonPointList.begin();
    for (auto pointIter = polygonPointList.begin(); pointIter != polygonPointList.end(); pointIter++)
    {
        if (pointIter == firstPointIter)
        {
            continue;
        }
        auto prePointIter = pointIter - 1;
        auto preItemKB = getLineFunctionKB(*prePointIter, *pointIter);
        auto intersectionPoint = twoLineInersectionPoint(lineK, lineB, preItemKB.first, preItemKB.second);
        if (intersectionPoint != CaePoint() && isInArea4LineSection(intersectionPoint.x, prePointIter->x, pointIter->x))
        {
            resultList.push_back(intersectionPoint);
        }
        if (pointIter == (polygonPointList.end() - 1))
        {
            auto sufixItemKB = getLineFunctionKB(*pointIter, *firstPointIter);
            intersectionPoint = twoLineInersectionPoint(lineK, lineB, sufixItemKB.first, sufixItemKB.second);
            if (intersectionPoint != CaePoint() && isInArea4LineSection(intersectionPoint.x, firstPointIter->x, pointIter->x))
            {
                resultList.push_back(intersectionPoint);
            }
        }
    }
    return resultList;
}

void MapUtil::BuildRect4PointHeading(CaeRect &out_rect, CaePoint &srcPoint, float heading, float l, float width)
{
    heading = fmod(heading, M_PI * 2);
    float widthOffset = width / 2;
    float longOffset = l / 2;
    float judgeHeading = fabs(heading);
    if (judgeHeading == 0 || judgeHeading == M_PI || judgeHeading == M_PI * 2)
    {
        out_rect = {CaePoint(srcPoint.x - widthOffset, srcPoint.y + longOffset, 0),
                    CaePoint(srcPoint.x + widthOffset, srcPoint.y + longOffset, 0),
                    CaePoint(srcPoint.x - widthOffset, srcPoint.y - longOffset, 0),
                    CaePoint(srcPoint.x + widthOffset, srcPoint.y - longOffset, 0)};
    }
    else if (judgeHeading == M_PI_2 || judgeHeading == M_PI_2 * 1.5)
    {
        out_rect = {CaePoint(srcPoint.x - longOffset, srcPoint.y + widthOffset, 0),
                    CaePoint(srcPoint.x + longOffset, srcPoint.y + widthOffset, 0),
                    CaePoint(srcPoint.x - longOffset, srcPoint.y - widthOffset, 0),
                    CaePoint(srcPoint.x + longOffset, srcPoint.y - widthOffset, 0)};
    }
    else
    {
        auto srcLinePKB = getLineFunctionKB(srcPoint, heading);
        float bOffset = longOffset / (2 * sin(heading));
        if (srcLinePKB.first > 0)
        {
            if (heading > M_PI && heading < M_PI_2 * 1.5)
            {
                heading = heading - M_PI;
            }
            else if (heading < -M_PI_2 && heading > -M_PI)
            {
                heading = M_PI - fabs(heading);
            }
            else if (heading < -M_PI_2 * 1.5 && heading > -M_PI * 2)
            {
                heading = M_PI * 2 - fabs(heading);
            }
            float bLeftLine = srcLinePKB.second + bOffset;
            // float bRightLine = srcLinePKB.second - bOffset;
            float yLeftF = srcPoint.y;
            // float xLeftF = (yLeftF - bLeftLine) / srcLinePKB.first;
            //  yE - yF =  |bOffset| * cos(heading) * sin(heading)
            float yLeftE = yLeftF + bOffset * cos(heading) * sin(heading);
            float xLeftE = (yLeftE - bLeftLine) / srcLinePKB.first;

            float xLeftA = xLeftE - (widthOffset / 2) * cos(heading);
            float yLeftA = yLeftE - (widthOffset / 2) * sin(heading);

            float xLeftD = xLeftA + width * cos(heading);
            float yLeftD = yLeftA + width * sin(heading);

            float xRightB = xLeftA + l * sin(heading);
            float yRightB = yLeftA - l * cos(heading);

            float xRightC = xRightB + width * cos(heading);
            float yRightC = yRightB + width * sin(heading);

            out_rect = CaeRect(CaePoint(xRightC, yRightC, 0), CaePoint(xLeftD, yLeftD, 0), CaePoint(xRightB, xRightC, 0),
                               CaePoint(xLeftA, yLeftA, 0));
        }
        else
        {
            if (heading > M_PI_2 && heading < M_PI)
            {
                heading = M_PI - heading;
            }
            else if (heading > M_PI_2 * 1.5 && heading < M_PI * 2)
            {
                heading = M_PI * 2 - heading;
            }
            else if (heading > -M_PI_2 && heading < 0)
            {
                heading = -heading;
            }
            else if (heading < -M_PI && heading > -M_PI * 1.5)
            {
                heading = -M_PI - heading;
            }
            float bLeftLine = srcLinePKB.second - bOffset;
            float longFE = bOffset * cos(heading);
            float longFD = l / 2 - longFE;
            float xF = (srcPoint.y - bLeftLine) / srcLinePKB.first, yF = srcPoint.y;
            float xLeftD = xF - longFD * cos(heading), yLeftD = yF + longFD * sin(heading);
            float xLeftA = xLeftD + width * cos(heading), yLeftA = yLeftD - width * cos(heading);
            float xRightB = xLeftA + l * sin(heading), yRightB = yLeftA + l * cos(heading);
            float xRightC = xRightB - width * cos(heading), yRightC = yRightB + width * sin(heading);
            out_rect = CaeRect(CaePoint(xRightC, yRightC, 0), CaePoint(xLeftD, yLeftD, 0), CaePoint(xRightB, xRightC, 0),
                               CaePoint(xLeftA, yLeftA, 0));
        }
    }
}

std::vector<CaePoint> MapUtil::lineFormula2Around(float k, float b, float orgA, float orgB, float r)
{
    std::vector<CaePoint> result;
    if (k == CAN_NOT_FIND)
    {
        float x = -b;
        float sqrData = pow(r, 2) - pow((x - orgA), 2);
        if (sqrData >= 0)
        { // 有解
            float y = pow(orgB, 2) + sqrt(sqrData);
            result.push_back(CaePoint(x, y, 0));
            if (sqrData != 0)
            {
                y = pow(orgB, 2) - sqrt(sqrData);
                result.push_back(CaePoint(x, y, 0));
            }
            return result;
        }
        else
        { // 无解
            return result;
        }
    }
    else if (k == 0)
    {
        float y = b;
        float sqrData = pow(r, 2) - pow((y - orgB), 2);
        if (sqrData < 0)
        { // 无解
            return result;
        }
        float x = orgA + sqrt(sqrData);
        result.push_back(CaePoint(x, y, 0));
        x = orgA - sqrt(sqrData);
        result.push_back(CaePoint(x, y, 0));
        return result;
    }

    float lastA = pow(k, 2) + 1, lastB = 2 * (k * b - k * orgB - orgA), lastC = (pow(orgA, 2) + pow(b, 2) - 2 * b * orgB + pow(orgB, 2) - pow(r, 2));
    // 求解 lastA * pow(x, 2) + lastB * x + lastC = 0;
    auto derta = pow(lastB, 2) - 4 * (lastA * lastC);
    if (derta < 0)
    { // 无意义的虚函数求解
        return result;
    }

    if (lastA == 0)
    {
        if (lastB == 0)
        { // 无解
            return result;
        }
        result.push_back(twoLineInersectionPoint(k, b, lastB, lastC));
    }
    else
    {
        if (derta == 0)
        {
            float x = (-lastB) / (2 * lastA);
            float y = k * x + b;
            result.push_back(CaePoint(x, y, 0));
            return result;
        }
        auto x = (sqrt(derta) - lastB) / (2 * lastA);
        float y = k * x + b;
        result.push_back(CaePoint(x, y, 0));
        x = (-sqrt(derta) - lastB) / (2 * lastA);
        y = k * x + b;
        result.push_back(CaePoint(x, y, 0));
    }
    return result;
}

std::vector<CaePoint> MapUtil::twoAroundRectFormulaPoint(float srcA, float srcB, float srcR, float desA, float desB,
                                                         float desR)
{

    std::vector<CaePoint> result;
    if (srcA == desA && desB == srcB && srcR != desR)
    {
        // 永不相交
        return result;
    }

    if (srcA == desA && desB == srcB && srcR == desR)
    { // 同一个圆
        result.push_back(CaePoint());
        return result;
    }
    if (desB - srcB == 0)
    {
        return result;
    }
    // 求解两圆相交之后的两点连线即割线的必要参数
    float rDevalue = desR * desR - srcR * srcR;
    float k = -((desA - srcA) / (desB - srcB)), b = ((desA * desA - srcA * srcA + desB * desB - srcB * srcB) - rDevalue) / (2 * (desB - srcB));

    result = lineFormula2Around(k, b, desA, desB, desR);
    return result;
}

std::pair<float, float> MapUtil::solveXTwoFunctionRoot(float a, float b, float c)
{

    if (a == 0)
    {
        return {CAN_NOT_FIND, CAN_NOT_FIND};
    }

    float derta = pow(b, 2) - 4 * a * c;
    if (derta < 0)
    {
        return {CAN_NOT_FIND, CAN_NOT_FIND};
    }

    float sqDerta = sqrt(derta);

    return {((-b) + sqDerta) / (2 * a), ((-b) - sqDerta) / (2 * a)};
}

std::pair<CaeFBDirType, float> MapUtil::des2SrcDirDistanceXY(CaePoint *pSrcPoint, float srcHeading,
                                                              CaePoint *pDesPoint, float desHeading)
{
    if (DefIsInvalidPointer(pSrcPoint) || DefIsInvalidPointer(pDesPoint))
    {
        return {CaeFBDirType::none, CAN_NOT_FIND};
    }
    srcHeading = fmod(srcHeading, M_PI * 2);
    desHeading = fmod(desHeading, M_PI * 2);
    float distance = CAN_NOT_FIND;
    distance = sqrt(pow((pSrcPoint->x - pDesPoint->x), 2) + pow((pSrcPoint->y - pDesPoint->y), 2));
    auto srcKB = getLineFunctionKB(*pSrcPoint, srcHeading);
    auto desKB = getLineFunctionKB(*pDesPoint, desHeading);
    if (srcKB.first == desKB.first)
    { // 两线平行
        if (srcKB.first == CAN_NOT_FIND)
        { // 平行于x轴
            if (srcHeading == 0 || srcHeading == M_PI * 2)
            {
                if (pDesPoint->x >= pSrcPoint->x)
                {
                    return {CaeFBDirType::front, distance};
                }
                if (pDesPoint->x <= pSrcPoint->x)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
            else
            {
                if (pDesPoint->x <= pSrcPoint->x)
                {
                    return {CaeFBDirType::front, distance};
                }

                if (pDesPoint->x >= pSrcPoint->x)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
        }
        else if (srcKB.first == 0)
        { // 平行于y轴
            if (srcHeading == M_PI_2 || srcHeading == -M_PI_2 * 1.5)
            {
                if (pDesPoint->y >= pSrcPoint->y)
                {
                    return {CaeFBDirType::front, distance};
                }

                if (pDesPoint->y <= pSrcPoint->y)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
            else
            {
                if (pDesPoint->y <= pSrcPoint->y)
                {
                    return {CaeFBDirType::front, distance};
                }

                if (pDesPoint->y >= pSrcPoint->y)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
        }
        else
        {
            float desIntersectionPointX = pDesPoint->x;
            float desIntersectionPointY = srcKB.first * desIntersectionPointX + srcKB.second;
            if ((srcHeading > 0 && srcHeading < M_PI) || (srcHeading > -M_PI * 2 && srcHeading < -M_PI))
            { // 原坐标航向角开口向上Y的正方向
                if (desIntersectionPointY >= pSrcPoint->y)
                {
                    return {CaeFBDirType::front, distance};
                }

                if (desIntersectionPointY <= pSrcPoint->y)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
            else
            { // 原坐标航向角开口向上Y的负方向方向
                if (desIntersectionPointY <= pSrcPoint->y)
                {
                    return {CaeFBDirType::front, distance};
                }

                if (desIntersectionPointY >= pSrcPoint->y)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
        }
    }
    else
    {
        //         求两线的相交点
        //         CaePoint intersectionCaePoint = MapUtil::twoLineInersectionPoint(srcKB.first, srcKB.second, desKB.first, desKB.second); if (!(intersectionCaePoint == CaePoint())) {
        //         float src2IntersectionDistance =
        //             sqrt(pow((pSrcPoint->x - intersectionPoint.x), 2) + pow((pSrcPoint->y - intersectionPoint.y), 2));
        //         float des2IntersectionDistance =
        //             sqrt(pow((intersectionPoint.x - pDesPoint->x), 2) + pow((intersectionPoint.y - pDesPoint->y), 2));
        //
        //
        //         }
        if ((srcHeading >= 0 && srcHeading <= M_PI_4) || (srcHeading >= 7 * M_PI_4 && srcHeading <= M_PI * 2) || (srcHeading <= 0 && srcHeading >= -M_PI_4) || (srcHeading > -M_PI * 2 && srcHeading <= -7 * M_PI_4))
        { // 以 X 轴正向作为比对
            if (pDesPoint->x >= pSrcPoint->x)
            {
                return {CaeFBDirType::front, distance};
            }
            if (pDesPoint->x <= pSrcPoint->x)
            {
                return {CaeFBDirType::back, distance};
            }
        }
        else if ((srcHeading >= 3 * M_PI_4 && srcHeading <= 5 * M_PI_4) || (srcHeading <= -3 * M_PI_4 && srcHeading >= -5 * M_PI_4))
        { // 以 X 轴负向作为比对
            if (pDesPoint->x >= pSrcPoint->x)
            {
                return {CaeFBDirType::back, distance};
            }
            if (pDesPoint->x <= pSrcPoint->x)
            {
                return {CaeFBDirType::front, distance};
            }
        }
        else
        { // 以 Y 轴作为比对
            if ((srcHeading > M_PI_4 && srcHeading < 3 * M_PI_4) || (srcHeading < -5 * M_PI_4 && srcHeading > -7 * M_PI_4))
            {
                if (pDesPoint->y >= pSrcPoint->y)
                {
                    return {CaeFBDirType::front, distance};
                }
                if (pDesPoint->y <= pSrcPoint->y)
                {
                    return {CaeFBDirType::back, distance};
                }
            }
            else
            {
                if (pDesPoint->y >= pSrcPoint->y)
                {
                    return {CaeFBDirType::back, distance};
                }
                if (pDesPoint->y <= pSrcPoint->y)
                {
                    return {CaeFBDirType::front, distance};
                }
            }
        }
    }
    return {CaeFBDirType::none, CAN_NOT_FIND};
}

bool MapUtil::isIntersect4Rect(CaeRect *pFirstRect, CaeRect *pSecondRect)
{
    if (DefIsInvalidPointer(pFirstRect) || DefIsInvalidPointer(pSecondRect))
    {
        return false;
    }

    //auto srcFrontLineKB = getLineFunctionKB(pFirstRect->LF, pFirstRect->RF);
    //auto srcLeftLineKB = getLineFunctionKB(pFirstRect->LF, pFirstRect->LB);
    //auto srcBackLineKB = getLineFunctionKB(pFirstRect->LB, pFirstRect->RB);
    //auto srcRightLineKB = getLineFunctionKB(pFirstRect->RB, pFirstRect->RF);

    //auto desFrontLineKB = getLineFunctionKB(pSecondRect->LF, pSecondRect->RF);
    //auto desLeftLineKB = getLineFunctionKB(pSecondRect->LF, pSecondRect->LB);
    //auto desBackLineKB = getLineFunctionKB(pSecondRect->LB, pSecondRect->RB);
    //auto desRightLineKB = getLineFunctionKB(pSecondRect->RB, pSecondRect->RF);

    auto intersectionCountLamdaMethod = [&](CaePoint &srcStartPoint, CaePoint &srcEndPoint) -> int
    {
        int lineIntersectionCount = 0;
        auto firstIntersectionCaePoint = twoPointLineFormula(srcStartPoint, srcEndPoint, pSecondRect->LF, pSecondRect->RF);
        if (firstIntersectionCaePoint != CaePoint())
        {
            lineIntersectionCount++;
        }
        firstIntersectionCaePoint = twoPointLineFormula(srcStartPoint, srcEndPoint, pSecondRect->LF, pSecondRect->LB);
        if (firstIntersectionCaePoint != CaePoint())
        {
            lineIntersectionCount++;
        }
        firstIntersectionCaePoint = twoPointLineFormula(srcStartPoint, srcEndPoint, pSecondRect->LB, pSecondRect->RB);
        if (firstIntersectionCaePoint != CaePoint())
        {
            lineIntersectionCount++;
        }
        firstIntersectionCaePoint = twoPointLineFormula(srcStartPoint, srcEndPoint, pSecondRect->RB, pSecondRect->RF);
        if (firstIntersectionCaePoint != CaePoint())
        {
            lineIntersectionCount++;
        }
        return lineIntersectionCount;
    };

    int srcFrontLineIntersectionCount = intersectionCountLamdaMethod(pFirstRect->LF, pFirstRect->RF);
    if (srcFrontLineIntersectionCount > 1)
    {
        return true;
    }
    int srcLeftLineIntersectionCount = intersectionCountLamdaMethod(pFirstRect->LF, pFirstRect->LB);
    if (srcLeftLineIntersectionCount > 1)
    {
        return true;
    }
    int srcBackLineIntersectionCount = intersectionCountLamdaMethod(pFirstRect->LB, pFirstRect->RB);
    if (srcBackLineIntersectionCount > 1)
    {
        return true;
    }
    int srcRightLineIntersectionCount = intersectionCountLamdaMethod(pFirstRect->RB, pFirstRect->RF);
    if (srcRightLineIntersectionCount > 1)
    {
        return true;
    }

    if (srcFrontLineIntersectionCount + srcLeftLineIntersectionCount + srcBackLineIntersectionCount + srcRightLineIntersectionCount > 1)
    {
        return true;
    }

    std::vector<CaePoint> secPointList = {pSecondRect->LF, pSecondRect->LB, pSecondRect->RB, pSecondRect->RF};
    bool firstPointInArea2Des = isInAreaPoints4XY(pFirstRect->LF, secPointList);
    bool secPointInArea2Des = isInAreaPoints4XY(pFirstRect->LF, secPointList);
    bool thirdPointInArea2Des = isInAreaPoints4XY(pFirstRect->LF, secPointList);
    bool fourthPointInArea2Des = isInAreaPoints4XY(pFirstRect->LF, secPointList);
    if (firstPointInArea2Des && secPointInArea2Des && thirdPointInArea2Des && fourthPointInArea2Des)
    {
        return true;
    }

    return false;
}

bool MapUtil::IsInterSection4ArcRect(CaePoint *pArcOrgPoint, float arcR, CaeRect *pRect, CaePoint &out_intersectionPoint)
{
    if (DefIsInvalidPointer(pArcOrgPoint) || DefIsInvalidPointer(pRect))
    {
        return false;
    }
    CaePoint rectOrgPoint = getRectCenterPoint(pRect);
    if (rectOrgPoint == CaePoint())
    {
        return false;
    }
    //bool result = false;
    // 中心点之间的距离
    //float orgDistance = sqrt(pow(pArcOrgPoint->x - rectOrgPoint.x, 2) + pow(pArcOrgPoint->y - rectOrgPoint.y, 2));
    // 中心线连线

    auto lineIntersectionArcLamda = [&](CaePoint &firstPoint, CaePoint &secondPoint) -> bool
    {
        auto rectLineKB = getLineFunctionKB(firstPoint, secondPoint);
        auto pointList =
            lineFormula2Around(rectLineKB.first, rectLineKB.second, pArcOrgPoint->x, pArcOrgPoint->y, arcR);
        if (pointList.size() == 1)
        { // 切线
            out_intersectionPoint = *pointList.begin();
            return true;
        }
        else if (pointList.size() == 2)
        { // 割线相交
            if (isInArea4LineSection(pointList.begin()->x, firstPoint.x, secondPoint.x))
            {
                if (isInArea4LineSection((pointList.end() - 1)->x, firstPoint.x, secondPoint.x))
                { // 两个点都在直线内 取两点中点为撞击点
                    float tempX = max(pointList.begin()->x, (pointList.end() - 1)->x) - fabs(pointList.begin()->x - ((pointList.end() - 1)->x)) / 2;
                    float tempY = max(pointList.begin()->y, (pointList.end() - 1)->y) - fabs(pointList.begin()->y - ((pointList.end() - 1)->y)) / 2;
                    out_intersectionPoint = CaePoint(tempX, tempY, 0);
                    return true;
                }
                else
                {
                    out_intersectionPoint = *pointList.begin();
                    return true;
                }
            }
        }
        return false;
    };
    if (lineIntersectionArcLamda(pRect->LF, pRect->LB) || lineIntersectionArcLamda(pRect->LB, pRect->RB) || lineIntersectionArcLamda(pRect->RB, pRect->RF) || lineIntersectionArcLamda(pRect->RF, pRect->LF))
    {
        return true;
    }
    if (isInAreaPoints4XY(*pArcOrgPoint, {pRect->LF, pRect->LB, pRect->RB, pRect->RF}))
    {
        out_intersectionPoint = *pArcOrgPoint;
        return true;
    }
    return false;
}

bool MapUtil::DoubleIsEqual(float firstfloat, float secondfloat, float threshold)
{
    if (secondfloat < -1000)
    {
        secondfloat = 0;
    }
    if (firstfloat < -1000)
    {
        firstfloat = 0;
    }
    int first = static_cast<int>(round(firstfloat * threshold));
    int second = static_cast<int>(round(secondfloat * threshold));
    return (first - second) == 0;
}

std::pair<float, float> MapUtil::vectorComponentsValue(float srcValue, float alphaValue)
{
    alphaValue = fmod(alphaValue, M_PI * 2);
    float verticalValue = srcValue * sin(alphaValue);
    float horizontalValue = srcValue * cos(alphaValue);
    return {horizontalValue, verticalValue};
}

void MapUtil::changeStr2UpOrLower(std::string &srcStr, bool isUper)
{
    std::transform(srcStr.begin(), srcStr.end(), srcStr.begin(), isUper ? ::toupper : ::tolower);
}

void MapUtil::SortPointList2Geometry(std::vector<CaePoint> &pointList, size_t startIndex)
{
    //if (startIndex < 0 || startIndex >= pointList.size())
    if (startIndex >= pointList.size())
    {
        return;
    }

    // 定义排序比较Lambda函数，根据点到startIndex点的距离进行比较
    auto sortLamdaMethod = [&](CaePoint p1, CaePoint p2) -> bool
    {
        float dis1 = MapUtil::calcLineDistanceTwoPoint(pointList[startIndex], p1);
        float dis2 = MapUtil::calcLineDistanceTwoPoint(pointList[startIndex], p2);
        return dis1 < dis2;
    };
    std::sort(pointList.begin() + startIndex, pointList.end(), sortLamdaMethod);
    return MapUtil::SortPointList2Geometry(pointList, startIndex + 1);
}

float MapUtil::spdKMHAndMSChange(float srcSpd, bool isToKMH)
{
    float scaleValue = 5.0 / 18;
    if (isToKMH)
    {
        return srcSpd * scaleValue;
    }

    return srcSpd / scaleValue;
}

float MapUtil::getCurTime()
{
    return MapUtil::GetTimestamp(1);
}

int MapUtil::GetTimestamp()
{
    auto now = std::chrono::system_clock::now();
    // 转换为time_point_cast<std::chrono::milliseconds>
    auto now_ms = std::chrono::time_point_cast<std::chrono::milliseconds>(now);

    // 获取自Unix纪元以来的毫秒数
    auto millis = now_ms.time_since_epoch();
    auto millis_count = std::chrono::duration_cast<std::chrono::milliseconds>(millis).count();
    return millis_count;
}

int64_t MapUtil::GetTimestamp(int timeLevel)
{
    auto now = std::chrono::system_clock::now();
    auto now_time = 0;
    std::chrono::time_point<std::chrono::_V2::system_clock, std::chrono::milliseconds> now_ms;
    switch (timeLevel)
    {
    case 0:
        return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    case 1:
        return std::chrono::time_point_cast<std::chrono::milliseconds>(now).time_since_epoch().count();
    case 2:
        return std::chrono::time_point_cast<std::chrono::microseconds>(now).time_since_epoch().count();
    case 3:
        return std::chrono::time_point_cast<std::chrono::nanoseconds>(now).time_since_epoch().count();
    default:
        return std::chrono::time_point_cast<std::chrono::seconds>(now).time_since_epoch().count();
    }
}

std::string MapUtil::GetSuffixStr(std::string desStr)
{
    if (desStr.empty() || desStr.length() <= 0)
    {
        return "";
    }
    auto index = desStr.rfind(".");
    if (index == std::string::npos || index >= (desStr.length() - 1))
    {
        return "";
    }

    return desStr.substr(index + 1, desStr.length());
}

bool MapUtil::FileNameSuffixCompair(std::string desStr, std::vector<std::string> compairSuffixList)
{
    auto desSuffixStr = GetSuffixStr(desStr);
    if (desSuffixStr.empty())
    {
        return false;
    }
    std::transform(desSuffixStr.begin(), desSuffixStr.end(), desSuffixStr.begin(), [](unsigned char c)
                   { return std::tolower(c); });
    for (auto itemSuffixIter = compairSuffixList.begin(); itemSuffixIter != compairSuffixList.end(); itemSuffixIter++)
    {
        std::transform((*itemSuffixIter).begin(), (*itemSuffixIter).end(), (*itemSuffixIter).begin(), [](unsigned char c)
                       { return std::tolower(c); });
        if ((*itemSuffixIter) == desSuffixStr)
        {
            return true;
        }
    }
    return false;
}

void MapUtil::GetFolderFilePathList(std::string rootPath, std::vector<std::string> compairSuffixList, std::vector<std::string> &out_resultList)
{
    if (rootPath.empty())
    {
        return;
    }
#if __cplusplus >= 201703L
    for (auto it = std::filesystem::directory_iterator(rootPath); it != std::filesystem::directory_iterator(); it++)
    {
        auto iterPath = it->path();
        auto itemFileName = iterPath.filename();
        if (it->is_directory())
        {
            std::string nextRootPath = rootPath + "\\" + itemFileName.string();
            GetFolderFilePathList(nextRootPath, compairSuffixList, out_resultList);
        }
        else
        {
            std::string suffixName = iterPath.extension().string();
            for (char &cItem : suffixName)
            {
                cItem = std::tolower(cItem);
            }

            if (FileNameSuffixCompair(suffixName, compairSuffixList))
            {
                out_resultList.push_back(rootPath + "\\" + itemFileName.string());
            }
        }
    }

#elif _WIN64 || _WIN32
    WIN32_FIND_DATA findedData;
    std::wstring findFolderPath;
    // string 2 wstring
    std::string folderPath = rootPath;
    folderPath += "\\*";
    int len = MultiByteToWideChar(CP_ACP, 0, folderPath.c_str(), folderPath.size(), NULL, 0);
    TCHAR *buffer = new TCHAR[len + 1];
    MultiByteToWideChar(CP_ACP, 0, folderPath.c_str(), folderPath.size(), buffer, len);
    buffer[len] = '\0';
    findFolderPath.append(buffer);

    // 遍历文件夹，找到第一个文件
    HANDLE findHandle = FindFirstFile(findFolderPath.c_str(), &findedData);

    if (findHandle != INVALID_HANDLE_VALUE)
    {
        do
        {
            // wchar 2 string
            auto nameCharLen = WideCharToMultiByte(CP_OEMCP, 0, findedData.cFileName, wcslen(findedData.cFileName), NULL, 0, NULL, NULL);
            char *itemFileName = new char[nameCharLen + 1];
            memset(itemFileName, '\0', nameCharLen + 1);
            WideCharToMultiByte(CP_OEMCP, 0, findedData.cFileName, wcslen(findedData.cFileName), itemFileName, nameCharLen, NULL, NULL);

            std::string fileNameStr{itemFileName};
            if (fileNameStr != "." && fileNameStr != "..")
            {
                std::string itemFilePath = rootPath + "\\" + fileNameStr;
                if (findedData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                { // 文件夹
                    GetFolderFilePathList(itemFilePath, compairSuffixList, out_resultList);
                }
                else
                {
                    if (FileNameSuffixCompair(fileNameStr, compairSuffixList))
                    {
                        out_resultList.push_back(itemFilePath);
                    }
                }
            }

        } while (FindNextFile(findHandle, &findedData));
    }
#elif __unix__ || __linux__ // linux unix 下的操作
    DIR *pDir;
    struct dirent *ptr;
    if (!(pDir = opendir(rootPath.c_str())))
    {
        printf("ERROR: open dir error!!!!\n");
        return;
    }
    while ((ptr = readdir(pDir)) != 0)
    {

        if (strcmp(ptr->d_name, ".") == 0 && strcmp(ptr->d_name, "..") == 0)
        {
            continue;
        }
        std::string itemPath = rootPath + "\\" + ptr->d_name;
        if (ptr->d_type == DT_DIR)
        {
            GetFolderFilePathList(itemPath, compairSuffixList, out_resultList);
        }
        if (FileNameSuffixCompair(ptr->d_name, compairSuffixList))
        {
            out_resultList.push_back(itemPath);
        }
    }
    closedir(pDir);
#endif
}

void MapUtil::FindDirAllFile(std::string folderPath, std::vector<std::string> compairSuffixList,
                             std::vector<std::string> &out_filePathList)
{
    if (folderPath.empty())
    {
        return;
    }
#if __cplusplus >= 201703L
    for (auto it = std::filesystem::directory_iterator(folderPath); it != std::filesystem::directory_iterator(); it++)
    {
        auto iterPath = it->path();
        auto itemFileName = iterPath.filename();
        if (it->is_directory())
        {
            GetFolderFilePathList(folderPath + "\\" + itemFileName.string(), compairSuffixList, out_filePathList);
        }
        else
        {
            auto suffixName = iterPath.extension().string();
            for (char &cItem : suffixName)
            {
                cItem = std::tolower(cItem);
            }

            if (FileNameSuffixCompair(suffixName, compairSuffixList))
            {
                out_filePathList.push_back(folderPath + "\\" + itemFileName.string());
            }
        }
    }

#elif _WIN64 || _WIN32
    WIN32_FIND_DATA findedData;
    std::wstring findFolderPath;
    // string 2 wstring
    folderPath += "\\*";
    int len = MultiByteToWideChar(CP_ACP, 0, folderPath.c_str(), folderPath.size(), NULL, 0);
    TCHAR *buffer = new TCHAR[len + 1];
    MultiByteToWideChar(CP_ACP, 0, folderPath.c_str(), folderPath.size(), buffer, len);
    buffer[len] = '\0';
    findFolderPath.append(buffer);

    // 遍历文件夹，找到第一个文件
    HANDLE findHandle = FindFirstFile(findFolderPath.c_str(), &findedData);

    if (findHandle != INVALID_HANDLE_VALUE)
    {
        do
        {
            // wchar 2 string
            auto nameCharLen = WideCharToMultiByte(CP_OEMCP, 0, findedData.cFileName, wcslen(findedData.cFileName),
                                                   NULL, 0, NULL, NULL);
            char *itemFileName = new char[nameCharLen + 1];
            memset(itemFileName, '\0', nameCharLen + 1);
            WideCharToMultiByte(CP_OEMCP, 0, findedData.cFileName, wcslen(findedData.cFileName), itemFileName,
                                nameCharLen, NULL, NULL);

            std::string fileNameStr{itemFileName};
            if (fileNameStr != "." && fileNameStr != "..")
            {
                std::string itemFilePath = folderPath + "\\" + fileNameStr;
                if (findedData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                { // 文件夹

                    GetFolderFilePathList(itemFilePath, compairSuffixList, out_filePathList);
                }
                else
                {
                    if (FileNameSuffixCompair(fileNameStr, compairSuffixList))
                    {
                        out_filePathList.push_back(itemFilePath);
                    }
                }
            }

        } while (FindNextFile(findHandle, &findedData));
    }
#elif __unix__ || __linux__ // linux unix 下的操作
    DIR *pDir;
    struct dirent *ptr;
    if (!(pDir = opendir(folderPath.c_str())))
    {
        return;
    }
    while ((ptr = readdir(pDir)) != 0)
    {
        if (strcmp(ptr->d_name, ".") == 0 && strcmp(ptr->d_name, "..") == 0)
        {
            continue;
        }
        std::string itemPath = folderPath + "\\" + ptr->d_name;
        if (ptr->d_type == DT_DIR)
        {
            GetFolderFilePathList(itemPath, compairSuffixList, out_filePathList);
        }
        if (FileNameSuffixCompair(ptr->d_name, compairSuffixList))
        {
            out_filePathList.push_back(itemPath);
        }
    }
    closedir(pDir);
#endif
}

std::string MapUtil::ReadFileContent(std::string filePath)
{
    // 尝试以输入模式打开文件
    std::ifstream file(filePath);

    // 检查文件是否成功打开
    if (!file.is_open())
    {
        std::cerr << "无法打开文件: " << filePath << std::endl;

        return "";
    }

    // 用于存储文件内容的字符串
    std::string content;
    std::string line;

    // 逐行读取文件内容
    while (std::getline(file, line))
    {
        content += line + "\n";
    }

    // 移除最后一个多余的换行符
    if (!content.empty())
    {
        content.pop_back();
    }

    // 关闭文件
    file.close();

    return content;
}

void MapUtil::WriteStr2File(std::string filePathStr, std::string contentStr, bool isConvert)
{
    if (filePathStr.size() <= 0)
    {
        return;
    }
    
    if (isConvert)
    {
        std::ofstream outputFile(filePathStr, std::ios::out);
        if (!outputFile)
        {
            return;
        }
        outputFile << contentStr;
        outputFile.close();
        return;    
    }

    std::ofstream outputFile(filePathStr, std::ios::out | std::ios::app);

    if (!outputFile)
    {
        // std::cout << "ERROR: Failed to open or create file: " << filePathStr << std::endl;
        return;
    }
    outputFile << contentStr;
    outputFile.close();
}
