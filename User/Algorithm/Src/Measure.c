/**
  * @file    Measure.c
  * @brief   波形测量算法实现（输入为已标定的 mV，带符号）
  *
  * 频率是怎么测的
  * --------------
  * 以均值为中心设一个带滞回的门限（h = 幅度/8，最小 5 mV）：
  * 信号先低于"低门限"再高于"高门限"算一次上升沿。
  * 与早期版本的区别：边沿位置不再取样本下标，而是在均值处做 Q16 插值
  * （与 Trigger 的亚采样对齐同一口径），低采样率下的周期 / 占空比更准。
  * 记录第一次和最后一次上升沿的位置，用 (次数-1) 个周期求平均频率。
  *
  * 占空比怎么测
  * ------------
  * 同样的门限同时找下降沿；对每一对相邻上升沿，若区间内恰好有一个下降沿，
  * 则 高电平时间 = 下降沿 - 前一个上升沿，累加所有有效周期的比值。
  * 区间内没有或有多于一个下降沿（毛刺 / 异常）的周期直接跳过，不猜。
  *
  * 为什么不用浮点
  * --------------
  * 本工程没开 printf 浮点，也不希望引入 libm；整数定点足够显示到 3 位有效数字。
  *
  * 单位约定
  * --------
  * 输入数组是"探头看到的电压"，单位 mV，可以为负。
  * 因为已经在 Frontend 里扣掉了偏置零点，这里的均值就是真实的直流分量。
  */

#include "Measure.h"

#define MEASURE_MAX_EDGES       16U
#define MEASURE_MIN_AMP_MV      60L     /* 峰峰值小于这个就当没有交流信号 */
#define MEASURE_HYST_MIN_MV     5L      /* 滞回窗口的下限 */
#define MEASURE_Q16_ONE         65536LL

/* 整数平方根（牛顿迭代） */
static uint32_t Measure_Sqrt(uint32_t v)
{
    uint32_t x;
    uint32_t y;

    if (v == 0U)
    {
        return 0U;
    }

    x = v;
    y = (x + 1U) / 2U;
    while (y < x)
    {
        x = y;
        y = (x + (v / x)) / 2U;
    }
    return x;
}

/*
 * 上升沿在 level 处的 Q16 位置。
 * 已知 samples[arm_idx] < level（滞回已确认低电平），samples[i] > level（越过门限），
 * 从 i-1 向前找第一个 <= level 的样本 j，在 (j, j+1) 之间线性插值。
 * 返回值 = j * 65536 + frac，frac 属于 [0, 65536)。
 */
static int32_t Measure_RisePos(const int32_t *samples, uint32_t arm_idx,
                               uint32_t i, int32_t level)
{
    uint32_t j = i - 1U;
    int32_t  v0;
    int32_t  v1;

    while ((j > arm_idx) && (samples[j] > level))
    {
        j--;
    }

    v0 = samples[j];
    v1 = samples[j + 1U];

    if ((v1 <= v0) || (v0 > level))
    {
        return (int32_t)(j * 65536U);
    }

    return (int32_t)((j * 65536U) +
                     (uint32_t)(((int64_t)(level - v0) * MEASURE_Q16_ONE) /
                                (int64_t)(v1 - v0)));
}

/*
 * 下降沿在 level 处的 Q16 位置，逻辑与上升沿对称。
 */
static int32_t Measure_FallPos(const int32_t *samples, uint32_t arm_idx,
                               uint32_t i, int32_t level)
{
    uint32_t j = i - 1U;
    int32_t  v0;
    int32_t  v1;

    while ((j > arm_idx) && (samples[j] < level))
    {
        j--;
    }

    v0 = samples[j];
    v1 = samples[j + 1U];

    if ((v1 >= v0) || (v0 < level))
    {
        return (int32_t)(j * 65536U);
    }

    return (int32_t)((j * 65536U) +
                     (uint32_t)(((int64_t)(v0 - level) * MEASURE_Q16_ONE) /
                                (int64_t)(v0 - v1)));
}

void Measure_Analyze(const int32_t *samples, uint16_t count,
                     uint32_t sample_rate, Measure_Result *out)
{
    uint16_t i;
    int64_t  sum = 0;
    uint64_t sum_sq = 0U;
    int32_t  vmin;
    int32_t  vmax;
    int32_t  mean_mv;
    int32_t  amp;

    if (out == 0)
    {
        return;
    }

    out->valid         = 0U;
    out->flags         = 0U;
    out->vmax_mv       = 0;
    out->vmin_mv       = 0;
    out->vpp_mv        = 0;
    out->rms_mv        = 0;
    out->mean_mv       = 0;
    out->freq_mhz      = 0;
    out->period_us     = 0;
    out->duty_permille = 0U;

    if ((samples == 0) || (count == 0U))
    {
        return;
    }

    /* ---- 基本统计：Vmax / Vmin / Vpp / RMS / 均值 ---- */
    vmin = samples[0];
    vmax = samples[0];

    for (i = 0U; i < count; i++)
    {
        int32_t s = samples[i];

        sum += (int64_t)s;
        sum_sq += (uint64_t)((int64_t)s * (int64_t)s);

        if (s < vmin)
        {
            vmin = s;
        }
        if (s > vmax)
        {
            vmax = s;
        }
    }

    mean_mv = (int32_t)(sum / (int64_t)count);

    out->vmax_mv = vmax;
    out->vmin_mv = vmin;
    out->mean_mv = mean_mv;
    out->vpp_mv  = vmax - vmin;
    out->rms_mv  = (int32_t)Measure_Sqrt((uint32_t)(sum_sq / (uint64_t)count));
    out->valid   = 1U;

    /* ---- 频率 / 周期 / 占空比（需要足够幅度和采样率） ---- */
    amp = vmax - vmin;
    if ((sample_rate == 0U) || (amp < MEASURE_MIN_AMP_MV) || (count < 8U))
    {
        return;
    }

    {
        int32_t  hyst = amp / 8;
        int32_t  lo_th;
        int32_t  hi_th;
        int32_t  rise[MEASURE_MAX_EDGES];
        int32_t  fall[MEASURE_MAX_EDGES];
        uint16_t n_rise = 0U;
        uint16_t n_fall = 0U;
        uint8_t  armed_lo = 0U;
        uint8_t  armed_hi = 0U;
        uint32_t arm_lo_idx = 0U;
        uint32_t arm_hi_idx = 0U;

        if (hyst < MEASURE_HYST_MIN_MV)
        {
            hyst = MEASURE_HYST_MIN_MV;
        }

        lo_th = mean_mv - hyst;
        hi_th = mean_mv + hyst;

        for (i = 1U; i < count; i++)
        {
            int32_t s = samples[i];

            /* 上升沿：先确认低于 lo，再越过 hi */
            if (armed_lo == 0U)
            {
                if (s < lo_th)
                {
                    armed_lo = 1U;
                    arm_lo_idx = i;
                }
            }
            else if (s > hi_th)
            {
                if (n_rise < MEASURE_MAX_EDGES)
                {
                    rise[n_rise] = Measure_RisePos(samples, arm_lo_idx, i, mean_mv);
                    n_rise++;
                }
                armed_lo = 0U;
            }

            /* 下降沿：先确认高于 hi，再低于 lo */
            if (armed_hi == 0U)
            {
                if (s > hi_th)
                {
                    armed_hi = 1U;
                    arm_hi_idx = i;
                }
            }
            else if (s < lo_th)
            {
                if (n_fall < MEASURE_MAX_EDGES)
                {
                    fall[n_fall] = Measure_FallPos(samples, arm_hi_idx, i, mean_mv);
                    n_fall++;
                }
                armed_hi = 0U;
            }
        }

        if (n_rise >= 2U)
        {
            int32_t  span_q16 = rise[n_rise - 1U] - rise[0U];
            uint32_t periods  = (uint32_t)(n_rise - 1U);

            if (span_q16 > 0)
            {
                int64_t num = (int64_t)sample_rate * (int64_t)periods *
                              MEASURE_Q16_ONE * 1000LL;

                /* 频率 = 采样率 * 周期数 / 跨度，单位 0.001 Hz（四舍五入） */
                out->freq_mhz = (int32_t)((num + ((int64_t)span_q16 / 2)) /
                                          (int64_t)span_q16);

                /* 周期 = 跨度 * 1e6 / (采样率 * 周期数)，单位 us */
                out->period_us = (int32_t)(((int64_t)span_q16 * 1000000LL +
                                            ((int64_t)sample_rate * (int64_t)periods *
                                             MEASURE_Q16_ONE / 2)) /
                                           ((int64_t)sample_rate * (int64_t)periods *
                                            MEASURE_Q16_ONE));

                out->flags |= MEASURE_FLAG_FREQ;

                /* 超过采样率 1/4 就提示"接近 Nyquist"，读数可能失真 */
                if (((int64_t)out->freq_mhz * 4LL) > ((int64_t)sample_rate * 1000LL))
                {
                    out->flags |= MEASURE_FLAG_NEAR_NYQ;
                }
            }
        }

        /* 占空比：逐对相邻上升沿，区间内恰好一个下降沿才计入 */
        if ((n_rise >= 2U) && (n_fall >= 1U))
        {
            int64_t high_sum = 0;
            int64_t per_sum  = 0;
            uint16_t k;

            for (k = 1U; k < n_rise; k++)
            {
                int32_t  r0 = rise[k - 1U];
                int32_t  r1 = rise[k];
                int32_t  fall_pos = 0;
                uint16_t n_in = 0U;
                uint16_t f;

                for (f = 0U; f < n_fall; f++)
                {
                    if ((fall[f] > r0) && (fall[f] < r1))
                    {
                        n_in++;
                        fall_pos = fall[f];
                    }
                }

                if ((n_in == 1U) && (r1 > r0) && (fall_pos > r0))
                {
                    high_sum += (int64_t)(fall_pos - r0);
                    per_sum  += (int64_t)(r1 - r0);
                }
            }

            if (per_sum > 0)
            {
                int64_t duty = ((high_sum * 1000LL) + (per_sum / 2)) / per_sum;

                if (duty < 0)
                {
                    duty = 0;
                }
                if (duty > 1000)
                {
                    duty = 1000;
                }

                out->duty_permille = (uint16_t)duty;
                out->flags |= MEASURE_FLAG_DUTY;
            }
        }
    }
}
