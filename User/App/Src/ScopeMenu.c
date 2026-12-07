/**
  * @file    ScopeMenu.c
  * @brief   设置菜单绘制实现
  *
  * 弹窗尺寸：220 x 170，居中覆盖在波形区。菜单共 10 行，一次显示 6 行，
  * 选中行移出窗口时整页滚动；标题右侧显示当前页，例如 "1-6/10"。
  * V/div 按“当前通道”分别设置，行内同时显示两路的值（斜杠前是 CH1、
  * 斜杠后是 CH2）；随后是触发模式/源/边沿/电平、预触发、Holdoff，
  * 再下面是自动设置，最后一行是前端标定：
  *   +--------------------------------------+
  *   | SETTINGS                       1-6/10|
  *   | V/div C1             500m/2.0V       |  <- 选中行红底
  *   | Time/div             1.00ms          |
  *   | Trig mode            AUTO            |
  *   | Trig src             CH1             |
  *   | Trig edge            RISE            |
  *   +--------------------------------------+
  *
  * 触发边沿显示 OFF / RISE / FALL 三个状态；电平带符号显示，
  * 一眼就能看出触发点在零线之上还是之下。
  * Cal 行显示的是“要标定的通道”，KEY4 启动两点标定；KEY1 在菜单里任何一行
  * 都切换“当前通道”（参数栏、触发源、V/div 行与 Cal 行都跟着走）。
  * Auto set 行按 KEY4 执行自动设置：按当前帧自动选 V/div 与 Time/div。
  */

#include "ScopeMenu.h"

#include <stdio.h>

#include "ScopeView.h"

#define MENU_W          220U
#define MENU_H          170U
#define MENU_X          ((uint16_t)((VIEW_W - MENU_W) / 2U))
/* 居中于波形区（y 22~211）：22 + (190-170)/2 = 32 */
#define MENU_Y          32U
#define MENU_PAD        6U
#define MENU_ROW_H      20U
#define MENU_TITLE_Y    ((uint16_t)(MENU_Y + 4U))

/* 行文字基线：第一行顶部 = MENU_Y + 24 */
#define MENU_ROW_Y(i)   ((uint16_t)(MENU_Y + 24U + ((i) * MENU_ROW_H)))

/* 紧凑 V/div："500m" / "1.0V" / "10V"（一行里并排显示两路值，省宽度） */
static void Menu_FormatVdivShort(uint16_t mv, char *buf, size_t n)
{
    if (mv >= 10000U)
    {
        (void)snprintf(buf, n, "%uV", (unsigned)(mv / 1000U));
    }
    else if (mv >= 1000U)
    {
        (void)snprintf(buf, n, "%u.%uV", (unsigned)(mv / 1000U),
                       (unsigned)((mv % 1000U) / 100U));
    }
    else
    {
        (void)snprintf(buf, n, "%um", (unsigned)mv);
    }
}

/* "1.00ms" / "20us" */
static void Menu_FormatTdiv(uint32_t us, char *buf, size_t n)
{
    if (us >= 1000U)
    {
        (void)snprintf(buf, n, "%lu.%02lums", (unsigned long)(us / 1000U),
                       (unsigned long)((us % 1000U) / 10U));
    }
    else
    {
        (void)snprintf(buf, n, "%luus", (unsigned long)us);
    }
}

/* "OFF" / "RISE" / "FALL" */
static void Menu_FormatEdge(Trigger_Edge edge, char *buf, size_t n)
{
    const char *s = "OFF";

    if (edge == TRIGGER_EDGE_RISING)
    {
        s = "RISE";
    }
    else if (edge == TRIGGER_EDGE_FALLING)
    {
        s = "FALL";
    }
    (void)snprintf(buf, n, "%s", s);
}

/* "+500mV" / "-1.20V"：带符号，便于一眼看出在零线上下 */
static void Menu_FormatLevel(int32_t mv, char *buf, size_t n)
{
    char     sign = (mv < 0) ? '-' : '+';
    uint32_t a    = (mv < 0) ? (uint32_t)(-mv) : (uint32_t)mv;

    if (a >= 1000U)
    {
        (void)snprintf(buf, n, "%c%lu.%02luV", sign, (unsigned long)(a / 1000U),
                       (unsigned long)((a % 1000U) / 10U));
    }
    else
    {
        (void)snprintf(buf, n, "%c%lumV", sign, (unsigned long)a);
    }
}

/* 当前选中行对应的首个可见行：前 6 行不滚动，之后一次下移一行 */
static uint8_t Menu_FirstVisible(uint8_t sel)
{
    uint8_t first;

    if (sel < SCOPE_MENU_VISIBLE_ROWS)
    {
        return 0U;
    }

    first = (uint8_t)(sel - (SCOPE_MENU_VISIBLE_ROWS - 1U));
    if (first > (uint8_t)(SCOPE_MENU_ROWS - SCOPE_MENU_VISIBLE_ROWS))
    {
        first = (uint8_t)(SCOPE_MENU_ROWS - SCOPE_MENU_VISIBLE_ROWS);
    }
    return first;
}

/* "AUTO" / "NORMAL" / "SINGLE" */
static void Menu_FormatMode(uint8_t mode, char *buf, size_t n)
{
    const char *s = "AUTO";

    if (mode == 1U)
    {
        s = "NORMAL";
    }
    else if (mode == 2U)
    {
        s = "SINGLE";
    }
    (void)snprintf(buf, n, "%s", s);
}

/* "0%" / "25%" / "50%" */
static void Menu_FormatPre(uint8_t pre, char *buf, size_t n)
{
    (void)snprintf(buf, n, "%u%%", (unsigned)pre);
}

/* "OFF" / "20ms" / "500ms" */
static void Menu_FormatHoldoff(uint16_t ms, char *buf, size_t n)
{
    if (ms == 0U)
    {
        (void)snprintf(buf, n, "OFF");
    }
    else
    {
        (void)snprintf(buf, n, "%ums", (unsigned)ms);
    }
}

void ScopeMenu_Draw(const ScopeMenu_Info *info)
{
    char     text[20];
    char     value[16];
    char     page[12];
    uint16_t v;
    uint16_t y;
    uint8_t  first;
    uint8_t  row;
    uint8_t  sel;

    if (info == 0)
    {
        return;
    }

    sel = info->sel;
    if (sel >= SCOPE_MENU_ROWS)
    {
        sel = (uint8_t)(SCOPE_MENU_ROWS - 1U);
    }
    first = Menu_FirstVisible(sel);

    /* 弹窗底板与边框 */
    Lcd_FillRect(MENU_X, MENU_Y, MENU_W, MENU_H, VIEW_COLOR_BAR_BG);
    Lcd_DrawRect(MENU_X, MENU_Y, MENU_W, MENU_H, VIEW_COLOR_SELECT);

    /* 标题与页码：例如 "1-6/10" */
    (void)Lcd_DrawString((uint16_t)(MENU_X + MENU_PAD), MENU_TITLE_Y, "SETTINGS",
                         FONT_SMALL, VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);
    (void)snprintf(page, sizeof(page), "%u-%u/%u",
                   (unsigned)(first + 1U),
                   (unsigned)(first + SCOPE_MENU_VISIBLE_ROWS),
                   (unsigned)SCOPE_MENU_ROWS);
    (void)Lcd_DrawString((uint16_t)(MENU_X + MENU_W - MENU_PAD -
                                    Lcd_TextWidth(FONT_SMALL, page)),
                         MENU_TITLE_Y, page, FONT_SMALL,
                         VIEW_COLOR_LABEL, VIEW_COLOR_BAR_BG);

    for (v = 0U; v < SCOPE_MENU_VISIBLE_ROWS; v++)
    {
        uint16_t bg;
        uint16_t fg;

        row = (uint8_t)(first + v);
        if (row >= SCOPE_MENU_ROWS)
        {
            break;
        }

        bg = (row == sel) ? VIEW_COLOR_SELECT : VIEW_COLOR_BAR_BG;
        fg = (row == sel) ? VIEW_COLOR_BAR_BG : VIEW_COLOR_TEXT;
        y  = MENU_ROW_Y(v);

        switch (row)
        {
            case SCOPE_MENU_ROW_VDIV:
            {
                char v1[8];
                char v2[8];

                (void)snprintf(text, sizeof(text), "V/div C%u",
                               (unsigned)info->measure_ch);
                Menu_FormatVdivShort(info->vdiv_mv1, v1, sizeof(v1));
                Menu_FormatVdivShort(info->vdiv_mv2, v2, sizeof(v2));
                (void)snprintf(value, sizeof(value), "%s/%s", v1, v2);
                break;
            }

            case SCOPE_MENU_ROW_TIM:
                (void)snprintf(text, sizeof(text), "Time/div");
                Menu_FormatTdiv(info->tdiv_us, value, sizeof(value));
                break;

            case SCOPE_MENU_ROW_TRIG_MODE:
                (void)snprintf(text, sizeof(text), "Trig mode");
                Menu_FormatMode(info->trig_mode, value, sizeof(value));
                break;

            case SCOPE_MENU_ROW_TRIG_SRC:
                (void)snprintf(text, sizeof(text), "Trig src");
                (void)snprintf(value, sizeof(value), "CH%u",
                               (unsigned)info->trig_src);
                break;

            case SCOPE_MENU_ROW_TRIG_EDGE:
                (void)snprintf(text, sizeof(text), "Trig edge");
                Menu_FormatEdge(info->trig_edge, value, sizeof(value));
                break;

            case SCOPE_MENU_ROW_TRIG_LEVEL:
                (void)snprintf(text, sizeof(text), "Trig level");
                Menu_FormatLevel(info->trig_level_mv, value, sizeof(value));
                break;

            case SCOPE_MENU_ROW_PRE:
                (void)snprintf(text, sizeof(text), "Pre-trig");
                Menu_FormatPre(info->trig_pre, value, sizeof(value));
                break;

            case SCOPE_MENU_ROW_HOLDOFF:
                (void)snprintf(text, sizeof(text), "Holdoff");
                Menu_FormatHoldoff(info->holdoff_ms, value, sizeof(value));
                break;

            case SCOPE_MENU_ROW_AUTO:
                (void)snprintf(text, sizeof(text), "Auto set");
                (void)snprintf(value, sizeof(value), "KEY4");
                break;

            case SCOPE_MENU_ROW_CURSORS:
                (void)snprintf(text, sizeof(text), "Cursors");
                (void)snprintf(value, sizeof(value), "KEY4");
                break;

            case SCOPE_MENU_ROW_CAL:
                (void)snprintf(text, sizeof(text), "Cal");
                (void)snprintf(value, sizeof(value), "CH%u",
                               (unsigned)info->measure_ch);
                break;

            default:
                text[0]  = '\0';
                value[0] = '\0';
                break;
        }

        /* 整行底色（选中时红底） */
        Lcd_FillRect((uint16_t)(MENU_X + 2U), (uint16_t)(y - 5U),
                     (uint16_t)(MENU_W - 4U), FONT_SMALL_HEIGHT + 2U, bg);

        (void)Lcd_DrawString((uint16_t)(MENU_X + MENU_PAD), y, text, FONT_SMALL, fg, bg);
        (void)Lcd_DrawString((uint16_t)(MENU_X + MENU_W - MENU_PAD -
                                        Lcd_TextWidth(FONT_SMALL, value)),
                             y, value, FONT_SMALL, fg, bg);
    }

    /* 底部提示 */
    (void)Lcd_DrawString((uint16_t)(MENU_X + MENU_PAD),
                         (uint16_t)(MENU_Y + MENU_H - FONT_SMALL_HEIGHT - 4U),
                         "KEY2: back   ROT: change", FONT_SMALL,
                         VIEW_COLOR_LABEL, VIEW_COLOR_BAR_BG);
}
