#ifndef __MathEx__
#define __MathEx__
#include <cmath>
class MathEx
{
public:
	/**
	   * @brief	保留digits位小数，不四舍五入
	   * @param[in]	value : 需要四舍五入的值
	   * @param[in]	digits : 位数
	   * @return 处理后的值
	   */
	inline static double round(double value, int digits) {
		auto bNum = std::pow(10, digits);
		if (value < 0)
		{
			return std::ceil(value * bNum) / bNum;
		}
		else
		{
			return std::floor(value * bNum) / bNum;
		}
	}

	/**
	   * @brief		保留digits位小数，四舍五入
	   * @param[in]	value : 需要四舍五入的值
	   * @param[in]	digits : 位数
	   * @note  double 类型四舍五入
	   * @return
	   *	val 四舍五入后的小数 \n
	   * @author ly 2023/2/23
	   */
	inline static double around(const double value, const int digits) {
		std::stringstream numStr;
		numStr.setf(ios::fixed);
		numStr.precision(digits);
		numStr << value;
		return atof(numStr.str().c_str());
	}

	/**
	   * @brief	弧度转角度
	   * @param[in]	radian : 弧度值
	   * @return 角度值
	   */
	inline static double radian2Angle(double radian) {
		return radian * 180 / M_PI;
	}

	/**
	   * @brief	角度转弧度
	   * @param[in]	radian : 角度值
	   * @return 弧度值
	   */
	inline static double angle2Radian(double angle) {
		return angle * M_PI / 180.0;
	}

	/**
	   * @brief	弧度处理在2PI内
	   * @param[in]	radian : 弧度值
	   * @return 处理后的弧度值
	   */
	inline static double radianUnder2PI(double radian) {
		while (radian - (2 * M_PI) >= 0)
		{
			radian = radian - (2 * M_PI);
		}
		while (radian < 0)
		{
			radian = radian + (2 * M_PI);
		}
		return radian;
	}
};

#endif // !__MathEx__



