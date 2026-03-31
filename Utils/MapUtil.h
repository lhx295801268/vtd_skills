#pragma once
#include <cfloat>
#include <iostream>
#include <string>
#include <vector>
#include "CaeEnumClass.h"
#include "CaePoint.h"
#include "CaeRect.h"
#include <random>
// 地球长半轴
#define DefEarthLongRadius = 6378137;

// 地球短半轴
#define DefEarthShortRadius = 6356752.3141;

// 地球偏心率
#define DefEarthE = sqrt(1 - pow(DefEarthShortRadius, 2) / pow(DefEarthLongRadius, 2));

#define Def_Epsilon (0.0001)

struct LineSegmentParamStruct
{
    float k = 0;
    float b = 0;
    CaePoint startPoint;
    CaePoint endPoint;
    float distance = 0;

    LineSegmentParamStruct(float kParam, float bParam,
                           CaePoint startPointParam = CaePoint(CAN_NOT_FIND, CAN_NOT_FIND, CAN_NOT_FIND),
                           CaePoint endPointParam = CaePoint(CAN_NOT_FIND, CAN_NOT_FIND, CAN_NOT_FIND))
    {
        k = kParam;
        b = bParam;
        startPoint = startPointParam;
        endPoint = endPointParam;
    };
    ~LineSegmentParamStruct() {};
};

class MapUtil
{
public:
    /**
     * @brief : 整型转字符串
     * @param :
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/6/6 13:35
     **/
    static std::string Int2String(int desParam);
    /**
     * @brief : 字符串转整型
     * @param :
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/6/6 13:35
     **/
    static int String2Int(std::string desStr);
    /**
     * @brief : 计算夹角差值
     * @param : 夹角1 ， 夹角2
     **/
    static float CalcIncludedAngle(float angle1, float angel2);

    static uint32_t getUniqueId4PosAndId(float x, float y, float z, uint32_t id);

    /**
     * @brief : 根据夹角判断是否同向
     * @param : angleVlaue 两个目标物的夹角 (主车转向角 - 道路转向角)
     * @param : sameDirThreshod [0, PI / 2] 判断同向的时候的基础值 老版本使用的是M_PI_2 新版本用的是M_PI_4
     * @return: DIRFRONT 正向向前, DIRBACK 反向, DIROTHER 其他靠近垂直轴
     * @author: TsunamiLee
     * @date  : 2023/3/23 9:10
     **/

    static CaeFBDirType isSameDirection4AngleDevalue(float angleVlaue, float sameDirThreshod = M_PI_4);

    /**
     * @brief : 根据航向角判定转弯状态
     * @param : startHeading 起始航向角
     * @param : endHeading 结束航向角
     * @param : isNeedJudgeRevers 是否需要判定掉头
     * @param : threshold 转弯角度阈值
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/9/12 10:36
     **/
    static CaeTurningType getTurningDirection(float startHeading, float endHeading, bool isNeedJudgeRevers = false,
                                              float threshold = M_PI / 6);

    /**
     * @brief : 航向角差值获取
     * @param : srcHeading 第一航向角
     * @param : desHeading 第二航向角
     * @return: -2PI~2PI之间的值
     * @author: TsunamiLee
     * @date  : 2023/9/12 10:36
     **/
    static float getHeadingAngleDevalue(float srcHeading, float desHeading);

    // 计算向量叉积 (OA × OB)
    static float Cross(CaePoint &O, CaePoint &A, CaePoint &B);

    /**
     * @brief 对给定点集进行多项式拟合计算
     * @param pointList 点集，用于拟合的输入数据点
     * @param degree 多项式的度数
     * @param is_x_axis 是否基于x轴进行拟合（当前未使用）
     * @return 返回拟合多项式的系数向量，从常数项到最高次项排列
     */
    static std::vector<float> PolynomialFittingCalc(std::vector<CaePoint> &pointList, int degree = 3, bool is_x_axis = true);

    /**
     * @brief : 计算两点的直线距离
     * @param : firstPoint 第一个点
     * @param : secondPoint 第二个点
     * @return: 直线距离
     * @author: TsunamiLee
     * @date  : 2023/5/25 13:58
     **/
    static float calcLineDistanceTwoPoint(CaePoint &firstPoint, CaePoint &secondPoint);

    /**
     * @brief : 获取线函数的KB
     * @param : firstPoint 坐标点
     * @param : secondPoint 第二个坐标点
     * @return: <k, b>
     * @author: TsunamiLee
     * @date  : 2023/5/23 9:43
     **/
    static std::pair<float, float> getLineFunctionKB(CaePoint &firstPoint, CaePoint &secondPoint);
    /**
     * @brief : 获取线函数的KB
     * @param : firstPoint 坐标点
     * @param : heading 航向角
     * @return: <k, b>
     * @author: TsunamiLee
     * @date  : 2023/5/23 9:43
     **/
    static std::pair<float, float> getLineFunctionKB(CaePoint &firstPoint, float heading);

    /**
     * @brief : getLineFunctionKBWithMoveCarHeading 直线沿着航向角偏移距离之后的直线函数
     * @param : k 直线K 值,
     * @param : b 直线B 值,
     * @param : heandingAngle 车头航向角,
     * @param : moveWidth 偏移量 沿着航向角方向向右边偏移为负值 左边偏移为正值
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/11/13 11:13
     **/
    static std::pair<float, float> getLineFunctionKBWithMoveCarHeading(float k, float b, float heandingAngle,
                                                                         float moveWidth);

    /**
     * @brief : GetPointAtLineLRDir 获取坐标再折现heanding 朝向的左右边
     * @param : k, 直线K值
     * @param : b, 直线b值
     * @param : heading, 直线的朝向 航向角
     * @param : desPoint 目标坐标
     * @return: 在直线上面返回 LRNULL 否则返回 LEFT / RIGHT
     * @author: TsunamiLee
     * @date  : 2023/12/4 9:27
     **/
    static CaeLRDirType GetPointAtLineLRDir(float k, float b, float heading, CaePoint &desPoint);

    /**
     * @brief : PointDir2Point 目标点在起始点朝向直线的前方还是后方
     * @param : startPoint, 起始点
     * @param : heandingAngle, 朝向
     * @param : desPoint 目标判断点
     * @return: front 前方 back 后方 bfall 表示一个点 none 判定失败
     * @author: TsunamiLee
     * @date  : 2023/11/7 15:20
     **/
    static CaeFBDirType PointDir2Point(CaePoint &startPoint, float heandingAngle, CaePoint &desPoint);

    /**
     * @brief : 获取直线上一点移动固定距离之后的坐标
     * @param : k 直线函数的k
     * @param : b 直线函数的b
     * @param : pStartPoint 起始坐标
     * @param : distance 移动距离
     * @param : X 轴的正负方向 如果时平行与Y轴 向前表示向Y的正向 向下表示向Y的负方向
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/8/30 17:07
     **/
    static CaePoint getDisPoint(float k, float b, CaePoint *pStartPoint, float distance, CaeFBDirType xDir);

    /**
     * @brief : 获取一个点朝向移动一定距离之后的点的坐标
     * @param : pStartPoint 起始坐标
     * @param : heading 朝向航向角
     * @param : distance 距离
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/8/30 17:09
     **/
    static CaePoint getMoveDisPoint(CaePoint *pStartPoint, float heading, float distance);

    /**
     * @brief : 获取沿航向角左右平移后的坐标点
     * @param : srcPoint 原始坐标点
     * @param : heading 航向角
     * @param : distance 平移距离
     * @param : isLeft 是否向左平移，true为左，false为右
     * @return: 平移后的新坐标点
     * @author: 
     * @date  : 
     **/
    static CaePoint getLateralOffsetPoint(CaePoint &srcPoint, float heading, float distance, bool isLeft = true);

    /**
     * @brief 判断点是否在线段所在的矩形区域内
     * @param desPoint 待检测的目标点
     * @param startPoint 线段起点
     * @param endPoint 线段终点
     * @return 如果点在由线段起点和终点构成的矩形区域内则返回true，否则返回false
     * @note 该函数通过比较目标点与线段端点构成的边界框来判断点是否在区域内
     *       使用1e-9作为容差值处理浮点数精度问题
     */
    static bool PointIsInPointsLineArea(CaePoint &desPoint, CaePoint &startPoint, CaePoint &endPoint);

    /**
     * @brief : 点是否落在线段内
     * @param : s 判断点
     * @param : startX 线段起始
     * @param : endX 线段结束点
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/5/19 14:58
     **/
    static bool isInArea4LineSection(float s, float startS, float endS);
    /**
     * @brief : point 是否 落在两个Point之间
     * @param : pDesPoint 判断的点
     * @param : pStartPoint 起始点
     * @param : pEndPoint 结束点
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/7/18 9:02
     **/
    static bool isInArea4Point(CaePoint *pDesPoint, CaePoint *pStartPoint, CaePoint *pEndPoint);

    /**
     * @brief : 求两个线段的相交点
     * @param : firstLinePoint1 线段1的第一个点
     * @param : firstLinePoint2 线段1的第二个点
     * @param : secondLinePoint1 线段2的第一个点
     * @param : secondLinePoint2 线段2的第二个点
     * @param : isNeedJudgeOutLine 是否需要判断点是否在线段外 如果是 即使有相交点 也返回 无效值
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/4/14 15:38
     **/
    static CaePoint twoPointLineFormula(CaePoint &firstLinePoint1, CaePoint &firstLinePoint2, CaePoint &secondLinePoint1,
                                        CaePoint &secondLinePoint2);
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
    static bool TowLineSegmentIntersection(CaePoint &A, CaePoint &B, CaePoint &C, CaePoint &D);
    
    /// @brief 判断曲线是否与线段相交
    /// @param centerLinePoints 曲线座标集合
    /// @param stopLinePoint1 线段座标1
    /// @param stopLinePoint2 线段座标2
    /// @return 
    static bool IsCurveIntersectSegment(std::vector<CaePoint>& centerLinePoints,  CaePoint& stopLinePoint1, CaePoint& stopLinePoint2);
    
    /**
     * @brief : 获取点到线的垂直交点
     * @param : pDesPoint 目标坐标
     * @param : lineK 直线函数的 k
     * @param : lineB 直线函数的 b
     * @param : out_interSectionPoint 输出参数交点
     * @return: 如果有焦点 返回true 没有返回false
     * @author: TsunamiLee
     * @date  : 2023/8/21 9:46
     **/
    static bool getVerticalIntersectionPoint4Point2Line(CaePoint *pDesPoint, float lineK, float lineB, CaePoint &out_interSectionPoint);

    /**
     * @brief 判断目标点相对于源点的方向位置
     * @param x 目标点x坐标
     * @param y 目标点y坐标
     * @param srcX 源点x坐标
     * @param srcY 源点y坐标
     * @return CaeLRDirType 返回目标点相对于源点的方向类型：
     *         - CaeLRDirType::none: 两点重合
     *         - CaeLRDirType::left: 目标点在源点左侧
     *         - CaeLRDirType::right: 目标点在源点右侧
     * 
     * @details 函数通过以下逻辑判断方向：
     *          1. 如果两点x坐标相等，则根据y坐标判断上下关系
     *          2. 如果两点y坐标相等，则根据x坐标判断左右关系
     *          3. 其他情况通过计算两点连线的角度判断左右关系
     */
    static CaeLRDirType pointDir4SrcPoint(float x, float y, float srcX, float srcY);

    /**
     * @brief 计算点到直线的距离
     * 
     * 该函数计算从源点沿着给定方向的直线到目标点的垂直距离，并判断目标点是否在源点的前方
     * 
     * @param srcPoint 源点坐标
     * @param srcHeading 源点的航向角(弧度)
     * @param desPoint 目标点坐标
     * @param out_isFront 输出参数，标识目标点是否在源点前方
     * @return 返回目标点到源点前进方向直线的垂直距离
     */
    static float CalcPoint2LineDistance(CaePoint &srcPoint, float srcHeading, CaePoint &desPoint, bool &out_isFront);

    /**
     * @brief : 点到线的垂直距离
     * @param : pDesPoint 坐标
     * @param : k 线的k 值
     * @param : b 线的b 值
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/9/4 16:25
     **/
    static float dis4Point2Line(CaePoint *pDesPoint, float k, float b);
    /**
     * @brief : 计算点到一组线列表的垂直距离
     * @param : pDesPoint 坐标
     * @param : lineKBList 直线列表 距离输出在对象里面的distance 属性里
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/9/4 16:25
     **/
    static bool dis4Point2LineList(CaePoint *pDesPoint, std::vector<LineSegmentParamStruct> &lineKBList);

    /**
     * @brief : 求两个线的交点
     * @param : firstK第一条线的K值
     * @param : firstB第一条线的B值
     * @param : secondK第二条线的K值
     * @param : secondB第二条线的B值
     * @return: Point (-999, -999, -999)表示没有相交点 同一条直线Point(DBL_MAX, DBL_MAX, DBL_MAX)
     * @author: TsunamiLee
     * @date  : 2023/5/23 9:44
     **/
    static CaePoint twoLineInersectionPoint(float firstK, float firstB, float secondK, float secondB);

    /**
     * @brief : 获取矩形中心点
     * @param : pDesRect 目标矩形
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/8/16 10:16
     **/
    static CaePoint getRectCenterPoint(CaeRect *pDesRect);

    /**
     * @brief : xy坐标系范围内判断一个点是否在一个图形面积内
     * @param :  desPoint目标点位, areaPointList：以图形线段顺序排列的点位 不能错须排列
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/4/3 11:13
     **/
    static bool isInAreaPoints4XY(CaePoint desPoint, std::vector<CaePoint> areaPointList);

    /**
     * @brief : 获取直线与矩形的交点集合
     * @param : k 直线的K值
     * @param : b 直线B值
     * @param : pDesRect 目标矩形
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/7/6 8:56
     **/
    static std::vector<CaePoint> getIntersectionPointList4Rect(float k, float b, CaeRect *pDesRect);

    /**
     * @brief : 两个线段是否有交集
     * @param : srcStartX 第一线段起始
     * @param : srcEndX 第一线段结束
     * @param : desStartX 第二线断起始
     * @param : desEndX 第二线段结束
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/5/19 14:45
     **/
    static bool isHaveIntersection2LineSection(float srcStartX, float srcEndX, float desStartX, float desEndX);

    /**
     * @brief : 求圆心坐标
     * @param : startPoint 起点
     * @param : endPoint 结束点
     * @param : r 半径
     * @param : alphaValue 角度值
     * @return: 圆心坐标 二维的 不包含z轴
     * @author: TsunamiLee
     * @date  : 2023/5/22 11:18
     **/
    static std::pair<CaePoint, CaePoint> countRoundOrg(CaePoint &startPoint, CaePoint &endPoint, float r,
                                                       float alphaValue);

    /**
     * @brief : 获取直线与多边形边线的交点
     * @param : lineK 直线K
     * @param : lineB 直线B
     * @param : polygonPointList 多边形顺序点排列集合
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/8/16 10:52
     **/
    static std::vector<CaePoint> GetIntersectionList4Polygon(float lineK, float lineB,
                                                             std::vector<CaePoint> &polygonPointList);

    /**
     * @brief : 根据坐标以及航向角构建一个指定xy坐标轴的长宽的矩形
     * @param : out_rect 输出参数 矩形框
     * @param : srcPoint 坐标
     * @param : heading 航向角
     * @param : l 长
     * @param : width 宽
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/6/14 10:42
     **/
    static void BuildRect4PointHeading(CaeRect &out_rect, CaePoint &srcPoint, float heading, float l, float width);

    /**
     * @brief : 线于圆的相交点求解
     * @param : k 直线的k值
     * @param : b 直线的b值
     * @param : orgA 圆，圆弧的原点坐标x
     * @param : orgB 圆/圆弧的原点坐标y
     * @param : r 圆/圆弧的半径
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/5/22 13:08
     **/
    static std::vector<CaePoint> lineFormula2Around(float k, float b, float orgA, float orgB, float r);

    /**
     * @brief : 求两个圆，圆弧的相交点
     * @param : srcA 圆，圆弧的原点坐标x
     * @param : srcB 圆/圆弧的原点坐标y
     * @param : srcR 圆/圆弧的半径
     * @param : desA 目标圆/圆弧的原点坐标x
     * @param : desB 目标圆/圆弧的原点坐标y
     * @param : desR 目标圆/圆弧的半径
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/5/22 14:21
     **/
    static std::vector<CaePoint> twoAroundRectFormulaPoint(float srcA, float srcB, float srcR, float desA,
                                                           float desB, float desR);

    /**
     * @brief : 一元二次方程 求根
     * @author: TsunamiLee
     * @date  : 2023/5/26 11:04
     **/
    static std::pair<float, float> solveXTwoFunctionRoot(float a, float b, float c);

    /**
     * @brief : 两点之间基于坐标系 x, y 以原坐标作为基准的前后关系
     * @param : pSrcPoint 原坐标
     * @param : srcHeading 原坐标航向角
     * @param : pDesPoint 目标坐标
     * @param : desHeading 目标坐标航向角
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/6/27 16:04
     **/
    static std::pair<CaeFBDirType, float> des2SrcDirDistanceXY(CaePoint *pSrcPoint, float srcHeading,
                                                                CaePoint *pDesPoint, float desHeading);
    /**
     * @brief : 两个矩形是否相交
     * @param : pFirstRect 第一个矩形
     * @param : pSecondRect 第二个矩形
     * @return: true 相交 false 不相交
     * @author: TsunamiLee
     * @date  : 2023/7/4 8:33
     **/
    static bool isIntersect4Rect(CaeRect *pFirstRect, CaeRect *pSecondRect);

    /**
     * @brief : 判断两个矩形是否相交 并且输出相交点列表
     * @param : pFirstRect 第一个矩形
     * @param : pSecondRect 第二个矩形
     * @param : out_intersectionRect 如果相交返回相交矩形
     * @return: true:  相交. false: 不相交.
     * @author: TsunamiLee
     * @date  : 2023/8/16 9:55
     **/
    // static bool IsIntersect4Rect(CaeRect* pFirstRect, CaeRect* pSecondRect, CaeRect& out_intersectionRect);

    /**
     * @brief : 圆和矩形是否相交 并且返回相交点列表
     * @param : pArcOrgPoint 圆心坐标
     * @param : arcR 圆的半径
     * @param : pRect 矩形
     * @param : out_intersectionPoint 如果相交 矩形包含圆的情况下返回矩形的中心点 圆包含矩形的情况下返回矩形的中心
     *不包含的情况下返回中心之间直线与圆相交的点
     * @return: true:  相交. false: 不相交.
     * @author: TsunamiLee
     * @date  : 2023/8/16 9:56
     **/
    static bool IsInterSection4ArcRect(CaePoint *pArcOrgPoint, float arcR, CaeRect *pRect, CaePoint &out_intersectionPoint);

    /**
     * @brief : 判断两个float是否在精度内相等
     * @param : firstfloat 第一个数
     * @param : secondfloat 第二个数
     * @param : threshold 精度
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/7/12 19:23
     **/
    static bool DoubleIsEqual(float firstDouble, float secondDouble, float threshold = 1000);

    /**
     * @brief : 向量分量值获取
     * @param : srcValue 合值
     * @param : alphaValue 与标准线的夹角 （静态地图方面是与道路S 正方向的夹角）
     * @return: <标准线方向的分量值， 垂直标准向夹角PI/2正方向的分量值>
     * @author: TsunamiLee
     * @date  : 2023/7/19 16:32
     **/
    static std::pair<float, float> vectorComponentsValue(float srcValue, float alphaValue);

    /**
     * @brief : 将字符串转换为大小写
     * @param : srcStr 原始字符串
     * @param : isUper true 转为大写 false 转为小写
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/7/28 16:19
     **/
    static void changeStr2UpOrLower(std::string &srcStr, bool isUper);
        
    /**
     * @brief : 对点列表按与起始点的距离进行递归排序
     * @param : pointList 点列表，将被修改排序
     * @param : startIndex 起始索引，从该位置开始对后续所有点进行排序
     * @return: 无返回值
     * @details: 该函数会从startIndex位置开始，将该点之后的所有点按照与该点的距离由近到远排序，
     *           然后递归处理下一个起始点，直到处理完所有点。
     * @author: TsunamiLee
     * @date  : 2023/7/28 16:19
     **/
    static void SortPointList2Geometry(std::vector<CaePoint> &pointList, size_t startIndex = 0);

    /**
     * @brief : spdKMHAndMSChange 速度KM/H, M/S 相互转换
     * @param : srcSpd, 原始速度
     * @param : isToKMH 是否时转向千米每小时的 否则时千米每小时转米每秒
     * @return:
     * @author: TsunamiLee
     * @date  : 2023/9/8 10:30
     **/
    static float spdKMHAndMSChange(float srcSpd, bool isToKMH = false);

    /**
     * @brief : 获取当前时间
     * @author: TsunamiLee
     **/
    static float getCurTime();

    /**
     * @brief : 获取当前时间戳
     * @author: TsunamiLee
     **/
    static int GetTimestamp();
    /**
     * @brief 获取指定精度的时间戳
     * 
     * 根据时间级别返回不同精度的系统时间戳，支持秒、毫秒、微秒和纳秒级时间戳
     * 
     * @param timeLevel 时间精度级别：
     *                  0 - 秒级时间戳
     *                  1 - 毫秒级时间戳
     *                  2 - 微秒级时间戳
     *                  3 - 纳秒级时间戳
     *                  其他值默认返回秒级时间戳
     * @return int64_t 对应精度的时间戳值
     */
    static int64_t GetTimestamp(int timeLevel = 0);

//#pragma region Folder Dealwith
    static std::string GetSuffixStr(std::string desStr);

    static bool FileNameSuffixCompair(std::string desStr, std::vector<std::string> compairSuffixList);

    static void GetFolderFilePathList(std::string rootPath, std::vector<std::string> compairSuffixList,
                                      std::vector<std::string> &out_resultList);

    static void FindDirAllFile(std::string folderPath, std::vector<std::string> compairSuffixList,
                               std::vector<std::string> &out_filePathList);


    /**
     * @brief 读取文件内容
     * @param filePath 文件路径
     * @return
     */
    static std::string ReadFileContent(std::string filePath);

    static void WriteStr2File(std::string filePath, std::string contentStr, bool isConvert = false);
};
