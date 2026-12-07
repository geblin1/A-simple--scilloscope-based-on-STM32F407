/**
  * @file    Measure.h
  * @brief   波形测量算法：Vmax / Vmin / Vpp / RMS / 均值 / 频率 / 周期 / 占空比
  *
  * 纯算法层：只吃"输入电压数组（mV，带符号）+ 采样率"，
  * 不碰任何外设、全局状态或屏幕，也不知道 ADC / 偏置的存在。
  *
  * 频率 / 周期 / 占空比的统一口径
  * ------------------------------
  * 以均值为门限，带滞回（h = 幅度/8，最小 5 mV）先确认方向，
  * 再在门限处做 Q16 亚采样插值（与 Trigger 的 Trigger_FracQ16 同一思路），
  * 用多个周期的平均跨度求频率 / 周期，用上升沿到上升沿之间的高电平时间求占空比。
  * 全部整数运算，不引入浮点或 libm。
  */

#ifndef __MEASURE_H
#define __MEASURE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 结果标志位（Measure_Result.flags） */
#define MEASURE_FLAG_FREQ       0x01U   /* freq_mhz / period_us 有效 */
#define MEASURE_FLAG_DUTY       0x02U   /* duty_permille 有效 */
#define MEASURE_FLAG_NEAR_NYQ   0x04U   /* 频率接近/超过采样率 1/4，读数仅供参考 */

/**
  * @brief  一次测量的结果
  * @note   电压单位 mV（可带符号），频率单位 0.001 Hz，周期单位 us，
  *         占空比单位 0.1%（0..1000）。valid = 0 时其余字段无意义。
  */
typedef struct
{
    uint8_t  valid;        /* 1 = 数据可用 */
    uint8_t  flags;        /* MEASURE_FLAG_xxx */
    int32_t  vmax_mv;      /* 最大值 */
    int32_t  vmin_mv;      /* 最小值 */
    int32_t  vpp_mv;       /* 峰峰值 = vmax - vmin */
    int32_t  rms_mv;       /* 有效值（含直流分量） */
    int32_t  mean_mv;      /* 直流分量（平均值） */
    int32_t  freq_mhz;     /* 频率，0.001 Hz 为单位；0 表示测不到 */
    int32_t  period_us;    /* 周期，us；0 表示测不到 */
    uint16_t duty_permille;/* 占空比，0.1% 为单位；高电平时间 / 周期 */
} Measure_Result;

/**
  * @brief  分析一段波形
  * @param  samples      输入电压数组，单位 mV，**带符号**（已由 Frontend 扣零点、补增益）
  * @param  count        样本个数
  * @param  sample_rate  采样率 Sa/s，用于把样本间隔换算成时间
  * @param  out          输出结果（先整体清零再填）
  * @note   本模块只认"输入 mV"，不关心 ADC 码值、偏置或量程，
  *         换算全部由 User/BSP/Src/Frontend.c 负责。
  *         幅度小于 60 mV 时不做频率 / 周期 / 占空比测量（噪声门槛）。
  */
void Measure_Analyze(const int32_t *samples, uint16_t count,
                     uint32_t sample_rate, Measure_Result *out);

#ifdef __cplusplus
}
#endif

#endif /* __MEASURE_H */
