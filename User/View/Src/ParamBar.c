/**
  * @file    ParamBar.c
  * @brief   参数栏绘制（320 x 28，两行 2x4，双页）
  *
  * 自动测量页
  * ----------
  *   F 1.00kHz | T 1.00ms  | Vpp 3.30V | Dty 50.0%
  *   Max 1.65V | Min 0.00V | Avg 0.80V | RMS 1.17V
  *
  * 光标页
  * ------
  *   T1 200us  | T2 1.20ms | dT 1.00ms | 1/dT 1.00kHz
  *   V1 512mV  | V2 -512mV | dV 1.02V  | SEL T1
  *
  * 数值全部以整数定点传入（频率 0.001 Hz、周期 us、电压 mV、占空比 0.1%），
  * View 层不需要浮点，也不必打开 printf 的浮点支持。
  *
  * 刷新策略
  * --------
  * 整条底板重画要 320 x 28 x 2 = 17.9 KB，在 21 Mbit/s 的 SPI 上就是 6.8 ms，
  * 而参数栏每帧真正变的通常只有一两个字段。所以这里做字段级增量：
  *   - 每个字段先格式化成字符串，与上一帧比较，相同就整块跳过；
  *   - 内容变了才重画该字段，并把新文字没盖到的尾巴用背景色清干净；
  *   - 换页时整条重画并清空缓存（标签与内容都变了）。
  */

#include "ScopeView.h"

#include <stdio.h>
#include <string.h>

/* 两行文字的 y：28 px 高、字高 9 px，上下各留 2/3 px */
#define PARAM_ROW1_Y    ((uint16_t)(VIEW_PARAM_Y + 2U))   /* 214 */
#define PARAM_ROW2_Y    ((uint16_t)(VIEW_PARAM_Y + 15U))  /* 227 */

/* 4 列：每列 78 px，最后一列到屏幕右边 */
#define PARAM_COL0_X    4U
#define PARAM_COL1_X    82U
#define PARAM_COL2_X    160U
#define PARAM_COL3_X    238U

#define PARAM_TEXT_MAX  20U
#define PARAM_FIELDS    8U
#define PARAM_COLS      4U

/* 频率：mHz 输入 -> "1.00kHz" / "500Hz" / "---" */
static void Param_FormatFreq(int32_t freq_mhz, char *buf, size_t n)
{
    if (freq_mhz <= 0)
    {
        (void)snprintf(buf, n, "---");
    }
    else if (freq_mhz >= 1000000)
    {
        (void)snprintf(buf, n, "%ld.%02ldkHz",
                       (long)(freq_mhz / 1000000),
                       (long)((freq_mhz % 1000000) / 10000));
    }
    else if (freq_mhz >= 1000)
    {
        (void)snprintf(buf, n, "%ldHz", (long)(freq_mhz / 1000));
    }
    else
    {
        (void)snprintf(buf, n, "%ldmHz", (long)freq_mhz);
    }
}

/* 周期：us 输入 -> "1.00ms" / "200us" / "---" */
static void Param_FormatPeriod(int32_t period_us, char *buf, size_t n)
{
    if (period_us <= 0)
    {
        (void)snprintf(buf, n, "---");
    }
    else if (period_us >= 1000)
    {
        (void)snprintf(buf, n, "%ld.%02ldms",
                       (long)(period_us / 1000),
                       (long)((period_us % 1000) / 10));
    }
    else
    {
        (void)snprintf(buf, n, "%ldus", (long)period_us);
    }
}

/* 电压：mV 输入（可带符号） -> "3.30V" / "512mV" / "---" */
static void Param_FormatVolt(int32_t mv, char *buf, size_t n, uint8_t valid)
{
    int32_t mag;
    const char *sign;

    if (valid == 0U)
    {
        (void)snprintf(buf, n, "---");
        return;
    }

    sign = (mv < 0) ? "-" : "";
    mag  = (mv < 0) ? -mv : mv;

    if (mag >= 1000)
    {
        (void)snprintf(buf, n, "%s%ld.%02ldV", sign,
                       (long)(mag / 1000), (long)((mag % 1000) / 10));
    }
    else
    {
        (void)snprintf(buf, n, "%s%ldmV", sign, (long)mag);
    }
}

/* 占空比：0.1% 输入 -> "50.0%" */
static void Param_FormatDuty(uint16_t permille, char *buf, size_t n)
{
    (void)snprintf(buf, n, "%lu.%lu%%",
                   (unsigned long)(permille / 10U),
                   (unsigned long)(permille % 10U));
}

/* ------------------------------------------------------------------ */
/* 字段布局与增量刷新                                                  */
/* ------------------------------------------------------------------ */

static const uint16_t k_field_x[PARAM_COLS] =
{
    PARAM_COL0_X, PARAM_COL1_X, PARAM_COL2_X, PARAM_COL3_X
};

static const uint16_t k_field_w[PARAM_COLS] =
{
    (uint16_t)(PARAM_COL1_X - PARAM_COL0_X),
    (uint16_t)(PARAM_COL2_X - PARAM_COL1_X),
    (uint16_t)(PARAM_COL3_X - PARAM_COL2_X),
    (uint16_t)(VIEW_W - PARAM_COL3_X)
};

static char    s_field_prev[PARAM_FIELDS][PARAM_TEXT_MAX];
static uint8_t s_field_valid;                  /* 1 = 上一次绘制的内容还有效 */
static uint8_t s_page = PARAM_PAGE_AUTO;       /* 当前缓存对应的页面 */

/* 与上一帧内容相同返回 0（跳过），不同则记录并返回 1（需要重画） */
static uint8_t Param_FieldChanged(uint8_t idx, const char *text)
{
    if ((s_field_valid != 0U) &&
        (strncmp(s_field_prev[idx], text, PARAM_TEXT_MAX) == 0))
    {
        return 0U;
    }

    (void)snprintf(s_field_prev[idx], sizeof(s_field_prev[idx]), "%s", text);
    return 1U;
}

/* 画一个字段：标签用 LABEL 色、数值用 TEXT 色，多余部分用背景色清掉 */
static void Param_DrawField(uint8_t idx, const char *label, const char *value)
{
    uint16_t col  = (uint16_t)(idx % PARAM_COLS);
    uint16_t x    = k_field_x[col];
    uint16_t w    = k_field_w[col];
    uint16_t y    = (idx < PARAM_COLS) ? PARAM_ROW1_Y : PARAM_ROW2_Y;
    uint16_t lw   = (uint16_t)(strlen(label) * FONT_SMALL_WIDTH);
    uint16_t used = (uint16_t)(lw + Lcd_TextWidth(FONT_SMALL, value));

    if (used < w)
    {
        Lcd_FillRect((uint16_t)(x + used), y, (uint16_t)(w - used),
                     (uint16_t)FONT_SMALL_HEIGHT, VIEW_COLOR_BAR_BG);
    }

    (void)Lcd_DrawString(x, y, label, FONT_SMALL,
                         VIEW_COLOR_LABEL, VIEW_COLOR_BAR_BG);
    (void)Lcd_DrawString((uint16_t)(x + lw), y, value, FONT_SMALL,
                         VIEW_COLOR_TEXT, VIEW_COLOR_BAR_BG);
}

/* 自动测量页：8 个字段一次格式化 */
static void Param_FormatAuto(const ParamBar_Info *info, char values[PARAM_FIELDS][PARAM_TEXT_MAX])
{
    uint8_t valid = info->valid;
    uint8_t i;

    for (i = 0U; i < PARAM_FIELDS; i++)
    {
        (void)snprintf(values[i], PARAM_TEXT_MAX, "---");
    }

    if (valid == 0U)
    {
        return;
    }

    if (info->near_nyq != 0U)
    {
        (void)snprintf(values[0], PARAM_TEXT_MAX, "OVR");
        (void)snprintf(values[1], PARAM_TEXT_MAX, "OVR");
        (void)snprintf(values[3], PARAM_TEXT_MAX, "OVR");
    }
    else
    {
        if (info->freq_ok != 0U)
        {
            Param_FormatFreq(info->freq_mhz, values[0], PARAM_TEXT_MAX);
            Param_FormatPeriod(info->period_us, values[1], PARAM_TEXT_MAX);
        }
        if (info->duty_ok != 0U)
        {
            Param_FormatDuty(info->duty_permille, values[3], PARAM_TEXT_MAX);
        }
    }

    Param_FormatVolt(info->vpp_mv, values[2], PARAM_TEXT_MAX, valid);
    Param_FormatVolt(info->vmax_mv, values[4], PARAM_TEXT_MAX, valid);
    Param_FormatVolt(info->vmin_mv, values[5], PARAM_TEXT_MAX, valid);
    Param_FormatVolt(info->mean_mv, values[6], PARAM_TEXT_MAX, valid);
    Param_FormatVolt(info->rms_mv, values[7], PARAM_TEXT_MAX, valid);
}

/* 光标页：4 条光标的读数 */
static void Param_FormatCursor(const ParamBar_Info *info, char values[PARAM_FIELDS][PARAM_TEXT_MAX])
{
    static const char *k_sel_name[4] = { "T1", "T2", "V1", "V2" };
    uint8_t i;

    for (i = 0U; i < PARAM_FIELDS; i++)
    {
        (void)snprintf(values[i], PARAM_TEXT_MAX, "---");
    }

    if (info->cur_enabled == 0U)
    {
        return;
    }

    if (info->cur_time_ok != 0U)
    {
        Param_FormatPeriod(info->cur_t1_us, values[0], PARAM_TEXT_MAX);
        Param_FormatPeriod(info->cur_t2_us, values[1], PARAM_TEXT_MAX);
        Param_FormatPeriod(info->cur_dt_us, values[2], PARAM_TEXT_MAX);
        Param_FormatFreq(info->cur_inv_dt_mhz, values[3], PARAM_TEXT_MAX);
    }

    if (info->cur_volt_ok != 0U)
    {
        Param_FormatVolt(info->cur_v1_mv, values[4], PARAM_TEXT_MAX, 1U);
        Param_FormatVolt(info->cur_v2_mv, values[5], PARAM_TEXT_MAX, 1U);
        Param_FormatVolt(info->cur_dv_mv, values[6], PARAM_TEXT_MAX, 1U);
    }

    if (info->cur_sel < 4U)
    {
        (void)snprintf(values[7], PARAM_TEXT_MAX, "%s", k_sel_name[info->cur_sel]);
    }
}

void ParamBar_Draw(const ParamBar_Info *info)
{
    static const char *k_label_auto[PARAM_FIELDS] =
    {
        "F ", "T ", "Vpp ", "Dty ", "Max ", "Min ", "Avg ", "RMS "
    };
    static const char *k_label_cursor[PARAM_FIELDS] =
    {
        "T1 ", "T2 ", "dT ", "1/dT", "V1 ", "V2 ", "dV ", "SEL "
    };

    char         values[PARAM_FIELDS][PARAM_TEXT_MAX];
    const char  *labels[PARAM_FIELDS];
    uint8_t      page;
    uint8_t      full = 0U;
    uint8_t      i;

    if (info == 0)
    {
        return;
    }

    page = (info->page == PARAM_PAGE_CURSOR) ? PARAM_PAGE_CURSOR : PARAM_PAGE_AUTO;

    for (i = 0U; i < PARAM_FIELDS; i++)
    {
        labels[i] = (page == PARAM_PAGE_CURSOR) ? k_label_cursor[i] : k_label_auto[i];
    }

    if (page == PARAM_PAGE_CURSOR)
    {
        Param_FormatCursor(info, values);
    }
    else
    {
        Param_FormatAuto(info, values);
    }

    /* 第一次绘制或换页：铺整条底板并清空字段缓存 */
    if ((s_field_valid == 0U) || (s_page != page))
    {
        full = 1U;
        Lcd_FillRect(0U, VIEW_PARAM_Y, VIEW_W, VIEW_PARAM_H, VIEW_COLOR_BAR_BG);
        (void)memset(s_field_prev, 0, sizeof(s_field_prev));
        s_page = page;
    }

    for (i = 0U; i < PARAM_FIELDS; i++)
    {
        if ((full != 0U) || (Param_FieldChanged(i, values[i]) != 0U))
        {
            Param_DrawField(i, labels[i], values[i]);
        }
    }

    s_field_valid = 1U;
}
