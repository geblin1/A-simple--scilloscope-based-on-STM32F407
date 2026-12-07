/**
  * @file    ScopeView.h
  * @brief   视图层：屏幕布局、配色与三个绘制模块的接口
  *
  * 分层说明
  * --------
  *   App 层   —— 采集、状态机、按键/编码器处理，决定"显示什么"
  *   View 层  —— 本文件。只负责"怎么画"，不采集、不读按键、不持有全局状态
  *   BSP 层   —— Lcd / Font 提供像素与字符
  *
  * 三个横条
  * --------
  *   y   0 ~  21  状态栏  22 px  通道、两路 V/div、Time/div、量程字母、运行状态
  *   y  22 ~ 211  波形区 190 px  8 x 10 网格，每格 40 x 19 px
  *   y 212 ~ 239  参数栏  28 px  两行 2x4：自动测量页 / 光标读数页
  *
  * 所有坐标均为横屏 320x240 下的绝对坐标。
  */

#ifndef __SCOPE_VIEW_H
#define __SCOPE_VIEW_H

#include <stdint.h>

#include "Font.h"
#include "Lcd.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ================================================================== */
/* 布局                                                                */
/* ================================================================== */
#define VIEW_W              ((uint16_t)LCD_WIDTH)    /* 320 */
#define VIEW_H              ((uint16_t)LCD_HEIGHT)   /* 240 */

#define VIEW_STATUS_Y       0U
#define VIEW_STATUS_H       22U

#define VIEW_WAVE_Y         22U
#define VIEW_WAVE_H         190U

#define VIEW_PARAM_Y        212U
#define VIEW_PARAM_H        28U

/* 波形区网格：8 列 x 10 行 */
#define VIEW_GRID_COLS      8U
#define VIEW_GRID_ROWS      10U
#define VIEW_CELL_W         (VIEW_W / VIEW_GRID_COLS)     /* 40 px */
#define VIEW_CELL_H         (VIEW_WAVE_H / VIEW_GRID_ROWS) /* 19 px */

/* 波形区中心线（0 V 所在的 y） */
#define VIEW_WAVE_MID_Y     ((int16_t)(VIEW_WAVE_Y + (VIEW_WAVE_H / 2U)))

/* 垂直方向每格像素数（V/div 换算用这个） */
#define VIEW_PX_PER_VDIV    ((int32_t)VIEW_CELL_H)

/* ================================================================== */
/* 配色（RGB565）                                                      */
/* ================================================================== */
#define VIEW_COLOR_BG       0x0841U   /* 近黑背景 */
#define VIEW_COLOR_GRID     0x2124U   /* 网格线   */
#define VIEW_COLOR_AXIS     0x4208U   /* 中心轴   */
#define VIEW_COLOR_TEXT     0xFFFFU   /* 正文白   */
#define VIEW_COLOR_LABEL    0x8410U   /* 灰标签   */
#define VIEW_COLOR_CH1      0xFFE0U   /* 通道1：配置为黄，实际面板显示偏蓝 */
#define VIEW_COLOR_CH2      0x07FFU   /* 通道2：配置为青，实际面板显示偏红 */
#define VIEW_COLOR_RUN      0x07E0U   /* 运行 绿  */
#define VIEW_COLOR_HOLD     0xFD20U   /* 停止 琥珀 */
#define VIEW_COLOR_SELECT   0xF800U   /* 选中 红  */
#define VIEW_COLOR_BAR_BG   0x0000U   /* 条带背景 */

/* 光标颜色：未选中灰、选中白 */
#define VIEW_COLOR_CURSOR_V     0xF81FU   /* 竖光标 T1/T2：品红（R/B 交换后仍是品红） */
#define VIEW_COLOR_CURSOR_H     0x07E0U   /* 横光标 V1/V2：绿 */

/* ================================================================== */
/* 视图数据                                                            */
/* ================================================================== */

/**
  * @brief  状态栏要显示的信息
  * @note   全部是"已经算好的显示量"，View 不再做单位换算之外的逻辑
  */
typedef struct
{
    uint8_t  channel;       /* 当前选中通道：1 / 2 */
    uint16_t vdiv_mv1;      /* CH1 的 V/div，单位 mV（100~10000） */
    uint16_t vdiv_mv2;      /* CH2 的 V/div（两路可以不同） */
    uint32_t tdiv_us;       /* Time/div，单位 us */
    uint32_t sample_rate;   /* 实际采样率，单位 Sa/s */
    uint8_t  range1;        /* CH1 前端量程：0 = 大量程(W)，1 = 小量程(S) */
    uint8_t  range2;        /* CH2 前端量程：0 = 大量程(W)，1 = 小量程(S) */
    uint8_t  running;       /* 1 = RUN，0 = HOLD */
    uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */
    uint8_t  setting_pending; /* 1 = 有新时基待生效，显示 PEND */
    uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */
} StatusBar_Info;

/**
  * @brief  参数栏的页面
  * @note   自动测量页显示 8 项自动测量；光标页显示 4 条光标的读数
  */
typedef enum
{
    PARAM_PAGE_AUTO = 0,    /* F / T / Vpp / Dty + Max / Min / Avg / RMS */
    PARAM_PAGE_CURSOR = 1   /* T1 / T2 / dT / 1/dT + V1 / V2 / dV / SEL */
} ParamBar_Page;

/**
  * @brief  参数栏要显示的信息
  * @note   数值用整数定点表示，避免浮点运算与 %f（本工程未开 printf 浮点）
  */
typedef struct
{
    uint8_t  valid;         /* 0 = 数据不足，画 "---" */
    uint8_t  channel;       /* 测量对应的通道 */
    uint8_t  page;          /* ParamBar_Page */
    uint8_t  freq_ok;       /* 1 = 频率/周期可信（MEASURE_FLAG_FREQ） */
    uint8_t  duty_ok;       /* 1 = 占空比可信（MEASURE_FLAG_DUTY） */
    uint8_t  near_nyq;      /* 1 = 接近 Nyquist，频率/周期/占空比显示 OVR */
    int32_t  freq_mhz;      /* 频率，单位 0.001 Hz */
    int32_t  period_us;     /* 周期，单位 us */
    int32_t  vpp_mv;        /* 峰峰值 mV */
    int32_t  rms_mv;        /* 有效值 mV */
    int32_t  mean_mv;       /* 直流分量 mV */
    int32_t  vmax_mv;       /* 最大值 mV */
    int32_t  vmin_mv;       /* 最小值 mV */
    uint16_t duty_permille; /* 占空比，0.1% 为单位 */

    /* ---- 光标页（page = PARAM_PAGE_CURSOR） ---- */
    uint8_t  cur_enabled;   /* 1 = 光标模式有效 */
    uint8_t  cur_sel;       /* 当前选中：0 = T1，1 = T2，2 = V1，3 = V2 */
    uint8_t  cur_time_ok;   /* 1 = 时间读数有效（有帧且 sps != 0） */
    uint8_t  cur_volt_ok;   /* 1 = 电压读数有效 */
    int32_t  cur_t1_us;     /* 竖光标 1 的时间，us */
    int32_t  cur_t2_us;     /* 竖光标 2 的时间，us */
    int32_t  cur_dt_us;     /* |t2 - t1|，us */
    int32_t  cur_inv_dt_mhz;/* 1 / dt，0.001 Hz */
    int32_t  cur_v1_mv;     /* 横光标 1 的电压，mV */
    int32_t  cur_v2_mv;     /* 横光标 2 的电压，mV */
    int32_t  cur_dv_mv;     /* v1 - v2，mV */
} ParamBar_Info;

/**
  * @brief  波形绘制所需的数据
  * @note   样本已经是"探头看到的输入电压（mV，带符号）"，由 App 层用
  *         Frontend_RawToMv() 换算好再传进来；View 不做任何标定，只按
  *         V/div 把 mV 映射成像素。负电压自然落在中轴线以下。
  */
typedef struct
{
    const int32_t *ch1;     /* 通道1 样本（mV），可为 0 */
    const int32_t *ch2;     /* 通道2 样本（mV），可为 0 */
    uint16_t        count;  /* 每通道样本数，最多 320 */
    uint16_t        vdiv_mv1;
    uint16_t        vdiv_mv2;
    uint16_t        vdiv_mv_trig; /* 触发电平线的 y 用触发通道的 V/div 映射 */
    uint8_t         show1;
    uint8_t         show2;
    int32_t         trig_mv;    /* 触发电平（mV）；trig_state = 0 时不画 */
    uint8_t         trig_state; /* 0 = 触发关闭，1 = 已锁定，2 = 未找到触发点 */
    uint16_t        trig_x;     /* 触发点显示横坐标 0..319；trig_x_valid=0 时无效 */
    uint8_t         trig_x_valid; /* 1 = 画顶部触发位置标记 */
} WaveView_Data;

/**
  * @brief  光标层数据
  * @note   x 为屏幕列（0..319），y 为波形区内的行（0..189，屏幕 y = VIEW_WAVE_Y + y）。
  *         光标像素在 WaveView 的行合成里绘制，这样才不会在增量刷新时被行模板擦掉。
  */
typedef struct
{
    uint8_t  enabled;       /* 1 = 画光标 */
    uint8_t  sel;           /* 当前选中：0 = T1，1 = T2，2 = V1，3 = V2 */
    uint16_t x1;            /* 竖光标 1 的列，0..319 */
    uint16_t x2;            /* 竖光标 2 的列，0..319 */
    uint16_t y1;            /* 横光标 1 的行，0..189 */
    uint16_t y2;            /* 横光标 2 的行，0..189 */
} WaveView_Cursor;

/* ================================================================== */
/* 绘制接口                                                            */
/* ================================================================== */

/**
  * @brief  清屏并画状态栏/参数栏的底板与波形区网格
  * @note   只在进入主界面、切换页面或需要整屏重画时调用一次
  */
void View_DrawFrame(void);

/**
  * @brief  重画状态栏（22 px 高）
  */
void StatusBar_Draw(const StatusBar_Info *info);

/**
  * @brief  重画参数栏（28 px 高，两行 2x4，按 info->page 切换内容）
  * @note   页切换时整条重画；同页内做字段级增量刷新
  */
void ParamBar_Draw(const ParamBar_Info *info);

/**
  * @brief  只重画波形区背景（网格），用于清除旧波形
  */
void WaveView_DrawGrid(void);

/**
  * @brief  作废"屏幕上已有曲线"的假设
  * @note   波形区被别的东西盖过（弹出菜单、提示文字等）之后调用，
  *         下一次 WaveView_DrawTrace() 会整片重画而不是只补脏行。
  */
void WaveView_Invalidate(void);

/**
  * @brief  在网格上画两个通道的波形（不清背景）
  * @note   ch1/ch2 传 0 表示不画该通道
  */
void WaveView_DrawTrace(const WaveView_Data *data);

/**
  * @brief  设置光标层（在下一帧的 WaveView_DrawTrace 中合成）
  * @param  cursor 光标数据；传 0 等价于 enabled = 0
  */
void WaveView_SetCursors(const WaveView_Cursor *cursor);

/**
  * @brief  在波形区正中显示一条提示文字（如 "WAIT..." / "NO SIGNAL"）
  * @param  text 以 '\0' 结尾的字符串
  */
void WaveView_DrawMessage(const char *text);

/**
  * @brief  在波形区左上角画一行小字（用于 HOLD/触发等角标）
  * @note   固定 74x10 区域，先铺背景再画字；不置 s_valid=0。
  */
void WaveView_DrawBadge(const char *text, uint16_t fg);

/**
  * @brief  画/清触发位置标记（顶部 1 px 竖线 + 5 px 横线）
  * @param  x     0..319；valid=0 时忽略
  * @param  valid 1 = 画，0 = 清掉上一次标记
  * @note   位置/有效位变化时先清旧标记并作废屏幕缓存，下一帧整片重画；
  *         有效标记每帧补画一次，避免整片重画把标记擦掉。
  */
void WaveView_DrawTriggerPos(uint16_t x, uint8_t valid);

#ifdef __cplusplus
}
#endif

#endif /* __SCOPE_VIEW_H */
