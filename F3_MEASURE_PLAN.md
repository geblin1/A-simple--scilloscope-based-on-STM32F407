# F3 光标与自动测量：可执行实现方案（v1.1）

> 文档性质：实现方案与落地记录（已实现，待上板验收）；v1.1 增补实测数据与证据表状态。
> 依据一：`billion-context-handoff-session-2905d030-0fe5-4e14-9cfb-6694fceb0d05.md`（F2 完成后的软件基线、运行结构、文档同步原则与已知问题）。
> 依据二：`HARDWARE_FEATURE_ROADMAP.md`（F3 条目在第 166–201 行；前端带宽在第 29/41/48 行；阶段计划在第 378–397 行；待确认项在第 457–463 行）。
> 依据三：现有代码（`User/Algorithm/Measure.c|h`、`User/View/*`、`User/App/Src/App_Scope.c`、`User/BSP/Src/Frontend.c`、`User/App/Src/ScopeMenu.c`）。
> 边界：不引入 roadmap / 交接文档之外的硬件改动、外设、第三方库或算法框架。所有实现手段都能在现有代码中找到同类先例（见 §4.7），需要的取舍与信息缺口集中列在 §12。

基线数字（交接文档末段实测，F2 软件 MVP 完成后）：FLASH 73,272 B（6.99%）、RAM 59,704 B（45.55%），构建 0 错误 0 警告；F2 未上板验收。

实现状态（v1.1，2026-12-07）：F3 已按本方案完成软件 MVP（S1–S6），改动 8 个 `User/` 文件，Debug 构建 0 错误 0 警告；FLASH 78,036 B（7.44%）、RAM 59,928 B（45.72%），相对 F2 文档值 +4,952 B / +224 B（按开工前工作区同配置基线 73,272 B 计 +4,764 B）。T1–T7 待上板执行，T8 软件侧已满足；上板记录填入 §11.3。

---

## 0. 摘要

- F3 只做两件事：**把「数格子」变成「读数」** —— 8 项自动测量 + 4 条可移动光标（2 竖 2 横）。
- 纯软件：不改 `.ioc`、不改 ADC/DMA/触发、不加外设、不引入浮点或第三方库；量程/零点换算继续走既有 `Frontend`（已写 flash 0x080E0000 的四套标定）。
- 关键复用：`Measure`（算法层）、`WaveView` 行合成 + FNV-1a 行指纹的增量刷新、`ParamBar` 字段级增量、`ScopeMenu` 弹窗与模态流程（对标 `Cal` 标定）。
- roadmap 的「新增 measure.c/.h」在本工程落地为**扩展现有 `User/Algorithm/Measure.c|h`**：工程里已经有 `Measure_Analyze`，新增同名模块会造成两套测量口径（理由见 §4.1）。
- 预算：Flash 约 +3.5–5.0 KB（roadmap 给 3–5 KB），RAM 约 +120 B；工作量 2.5–3 人日（含文档与上板验收）。
- 最大风险不是算法，而是三件事：320 个显示点带来的量化极限；竖光标移动会触发 190 行整片重画（约 46 ms）；1 kHz 正弦的 Vpp 3% 验收线与前端 RC（3.3/4.9 kHz）及低输入阻抗之间的裕量（见 §2.6、§12 Q1）。

---

## 1. 目标与范围

### 1.1 目标（与 roadmap F3 逐条对齐）

1. 自动测量 Vmax、Vmin、Vpp、Vavg、Vrms、频率、周期、占空比，单位与格式统一，全部整数/定点。
2. 两条水平光标：显示各自电压与 ΔV。
3. 两条垂直光标：显示 Δt、1/Δt（频率）。
4. 频率/周期/占空比用「过阈值 + 迟滞」估算，并给出可测范围提示（超出时 UI 显示 OVR）。
5. 电压一律使用 `Frontend_RawToMv` 已标定的 mV 值，不写死 3.3 V/4095。
6. 1 kHz 正弦频率误差 <5%、Vpp 误差 <3%；方波占空比误差 <5%；光标读数与自动测量一致；两档量程切换后读数正确。

### 1.2 范围（本次要做）

- `Measure` 扩展：`vmax/vmin/vpp/vavg/rms/freq/period/duty` + 有效性与 OVR 旗标；频率/周期/占空比共用一次带插值的穿越扫描。
- `ParamBar` 由 1 行 5 字段改为 2 行 2×4 字段，两个页面：自动测量页、光标页。
- `WaveView` 增加光标图层：竖线/横线进入行合成缓冲，随增量刷新一起输出；光标移动时按影响范围标脏。
- `App_Scope` 增加光标模态：菜单新增 `Cursors` 行进入；KEY1 选光标、编码器1/2 细/粗移动、KEY2 退出、KEY4 仍为 RUN/HOLD。
- `ScopeMenu` 增加 1 行（10 → 11 行），`Cal` 行下标 9 → 10。
- 文档同步：`CONTROLS.md`、`README.md`、`PROJECT_SPEC.md`、`LCD_UI_DESIGN.md`、`INTERVIEW_QA.md`、`TROUBLESHOOTING.md`、`HARDWARE_FEATURE_ROADMAP.md`（F3 状态）。

### 1.3 明确不做（防止范围蔓延）

- 不改触发搜索、Holdoff、预触发与 SINGLE 策略（F2 已交付，F3 只消费 `Scope_Frame`）。
- 不改 ADC 采样率、DMA、ADC 驱动、`Frontend` 标定与 flash 布局。
- 不做 FFT 频域光标、不做频谱自动测量；FFT 模式下参数栏仍显示时域自动测量值。
- 不做「每个通道各一对水平光标」；水平光标只作用于当前通道（`measure_ch`）。
- 不做光标位置掉电保存、不做光标吸附波形/自动找边沿、不做测量统计（min/max/history）。
- 不做 F1（UART 导出）、不做 F4（输入保护）。
- 不使用浮点、`libm`、`malloc`；不在中断里做测量或绘图。

### 1.4 与 F1/F2 的关系

- F2 已交付的 `Scope_Frame` 已经携带两路显示窗 mV 与 `meas[2]`；F3 只扩展 `Measure_Result` 字段，不改帧交接协议与锁。
- F1（UART 导出）未来可以直接复用 F3 的 `Measure_Result` 与显示窗，不影响本方案；本次不预留导出格式。

---

## 2. 现状与约束

### 2.1 运行结构（交接文档 / App_Rtos）

| 任务 | 周期 | 优先级 | 栈 | 职责 |
| :--- | :--- | :--- | :--- | :--- |
| 采集任务 | 20 ms 循环（单帧最长约 640 ms） | idle+4 | 1 KB | `App_Scope_AcqStep`：DMA 采 640 点 → mV → 触发/重采样 → 320 点显示窗 → 两路测量 → 发布帧 |
| 界面任务 | 10 ms | idle+3 | 2.5 KB | `App_Scope_UiStep`：按键/编码器 → 状态机 → 拉帧 → 持 `s_bus_lock` 刷屏 |
| 监控任务 | 500 ms | idle+1 | 0.5 KB | LED 心跳等 |

- `s_lock`（互斥量）保护 `s_frame` 与 `s_have_frame`：采集任务只做内存拷贝，不碰硬件。
- `s_bus_lock` 串行化「SPI 刷屏」与「ADC 采集」（`APP_SERIALIZE_ACQ_DRAW=1`），避免刷屏电流尖峰耦合进采样窗口；界面侧最多等 20 ms（`APP_UI_BUS_WAIT_MS`），拿不到就留到下一轮。
- F3 不新增锁、不新增共享状态：光标状态只属于界面任务（`App_State`），测量结果仍走 `Scope_Frame`。

### 2.2 数据通路（现状，F3 沿用）

```text
ADC DMA 640 点
  → ADC_Drv_WordCh1/2(raw)
  → Frontend_RawToMv(CHx, raw)        // 扣零点 + 补增益，带符号 mV，标定来自 flash 0x080E0000
  → s_mv1[640] / s_mv2[640]
  → Trigger_Find + App_ResampleWindow // 触发锁定时把 320 点窗对齐到穿越时刻（Q16 亚采样插值）
  → win_start 处 320 点显示窗
  → Measure_Analyze(&s_mv1[win_start], 320, sps, &meas[0])   // 两路都测（App_Scope.c:1696 内）
  → App_PublishFrame(meas, sps, win_start, trig_state, trig_x)  // 持 s_lock 拷贝进 s_frame
  → 界面 App_PullFrame 拷到 s_view（s_lock）
  → App_DrawWave / App_DrawBars（持 s_bus_lock）
```

### 2.3 可直接复用的能力

| 能力 | 位置 | F3 怎么用 |
| :--- | :--- | :--- |
| 已标定 mV（带符号，扣零点补增益） | `Frontend_RawToMv`、`s_mv1/s_mv2` | 所有电压测量与光标电压都用它，不再碰 3.3 V/4095 |
| Q16 亚采样穿越位置 | `Trigger_FracQ16`（`Trigger.c:11`）、`Trigger_Point.frac_q16` | 频率/周期/占空比的穿越时刻用同一套整数插值口径 |
| 测量结构体与整数实现 | `Measure.h`（`Measure_Result`）、`Measure.c:49` | 直接扩展字段，不改调用签名 |
| 行合成 + 行指纹增量刷新 | `Wave_FlushRows`（`WaveView.c:348`）、`Wave_HashRow`、`Wave_DirtyRow/Range` | 光标像素在行缓冲里合成，天然随增量刷新一起输出 |
| 触发位置/角标画法 | `WaveView_DrawTriggerPos`（`WaveView.c:560`）、`WaveView_DrawBadge` | 光标画出顺序与「每帧补画」策略参考它 |
| 字段级增量文字 | `ParamBar.c:144` `Param_DrawField`、`ParamBar_Draw`（`ParamBar.c:163`） | 扩成 2 行 2×4，仍按字段比较、只重画变化项 |
| 10 行 6 可见弹窗 + 模态流程 | `ScopeMenu_Draw`、`App_HandleMenu`（`App_Scope.c:1465`）、标定 `App_CalStart/App_CalHandle` | `Cursors` 行按 `Cal` 的先例进入模态 |
| 按键/编码器语义 | `Key_GetNum()` 返回 1..4、`EncoderDrv_ReadDelta()` 返回格数 | 光标模式重映射，不新增驱动 |
| 时基与显示帧一致性 | `App_DisplaySps()`（`App_Scope.c:829`）、`StatusBar_Info.setting_pending` | 光标 Δt 用显示帧 sps，遵守 PEND 原则 |

### 2.4 硬约束

1. 320 列显示点、每列 1 个采样点；横向分辨率就是时间分辨率的下限。
2. 前端 RC 低通：大量程约 3.3 kHz（RC≈48 µs）、小量程约 4.9 kHz（`FRONTEND_BIAS_DESIGN.md:160`）。
3. SPI1 21 Mbit/s（约 2.63 MB/s），整片波形区 121.6 KB ≈ 46 ms；增量刷新是保住帧率的前提。
4. 整数定点：`Measure`、`Trigger`、`ParamBar` 都没有浮点；F3 不破例。
5. 分层：`View`/`Algorithm` 不包含 HAL 头；App 不直接碰 SPI/寄存器。
6. 不碰 `Core/` 生成区；不改 `.ioc`；`User/**` 由根 `CMakeLists.txt` 的 `GLOB_RECURSE ... CONFIGURE_DEPENDS` 自动收集（`CMakeLists.txt:69–123`），新增/修改 User 下文件不需要手工登记。
7. 烧录/调试分开：改代码只构建，验证时先 `stm32_debug_stop` 释放探针再烧；成功证据是 `Programming Finished` + `Verified OK`。F3 不动 `.ioc`，**不运行** `stm32_generate`。

### 2.5 可测范围（由现有公式推导，不是新假设）

采样率由 `sps = 40e6 / tdiv_us` 得到，并钳在 1 kSa/s…1 MSa/s（`App_Timebase`）；一屏 320 点，因此：

- 窗口时长 = 320 / sps；
- 能测到频率的下限 f_min = sps / 320（窗口内至少 2 个上升沿）；
- 可靠上限取 f_max = sps / 4（每周期至少 4 个采样点），超过即判「接近 Nyquist」，UI 显示 `OVR`（阈值是设计取值，见 §12 Q5）。

| Time/div | 实际 sps | 窗口时长 | f_min = sps/320 | f_max = sps/4（OVR 阈值） |
| ---: | ---: | ---: | ---: | ---: |
| 20 µs | 1 MSa/s（钳位） | 320 µs | 3.125 kHz | 250 kHz |
| 50 µs | 800 kSa/s | 400 µs | 2.5 kHz | 200 kHz |
| 100 µs | 400 kSa/s | 800 µs | 1.25 kHz | 100 kHz |
| 200 µs | 200 kSa/s | 1.6 ms | 625 Hz | 50 kHz |
| 500 µs | 80 kSa/s | 4 ms | 250 Hz | 20 kHz |
| 1 ms | 40 kSa/s | 8 ms | 125 Hz | 10 kHz |
| 2 ms | 20 kSa/s | 16 ms | 62.5 Hz | 5 kHz |
| 5 ms | 8 kSa/s | 40 ms | 25 Hz | 2 kHz |
| 10 ms | 4 kSa/s | 80 ms | 12.5 Hz | 1 kHz |
| 20 ms | 2 kSa/s | 160 ms | 6.25 Hz | 500 Hz |
| 50 ms | 1 kSa/s（钳位） | 320 ms | 3.125 Hz | 250 Hz |
| 100 ms | 1 kSa/s（钳位） | 320 ms | 3.125 Hz | 250 Hz |

选档建议（写进文档，不写进代码硬编码）：50 Hz 用 5 ms/div 左右；1 kHz 用 500 µs/div；10 kHz 用 100 µs/div（但前端 3.3/4.9 kHz 会明显衰减）。

### 2.6 精度预算（决定验收线是否可达）

| 项目 | 数值 | 依据 |
| :--- | :--- | :--- |
| ADC 12 bit、3.3 V 基准 | 1 LSB ≈ 0.806 mV（ADC 引脚） | `FRONTEND_RAW_FULL=4095`、`FRONTEND_VREF_MV=3300` |
| 小量程输入分辨率 | ≈ 2.27 mV/LSB（0.806 × 2.82） | 前端增益 1/2.82 |
| 大量程输入分辨率 | ≈ 16.9 mV/LSB（0.806 × 21） | 前端增益 1/21 |
| 1 px 电压（500 mV/div） | 26.3 mV | `VIEW_PX_PER_VDIV=19` |
| 1 px 电压（2.00 V/div） | 105 mV | 同上 |
| 1 采样点时间（80 kSa/s） | 12.5 µs（1 kHz 周期 1 ms 的 1.25%） | 320 点/屏 |
| 前端 1 kHz 衰减（小量程 4.9 kHz 一阶） | ≈ −2.0% | RC 一阶 |
| 前端 1 kHz 衰减（大量程 3.3 kHz 一阶） | ≈ −4.3% | RC 一阶 |
| 信号源 50 Ω 内阻经输入阻抗分压 | 输入阻抗 1.4–10.5 kΩ → 额外 ≈ −0.5%…−3.4% | `INTERVIEW_QA.md:737` |

结论（必须在 §12 Q1 确认验收口径）：

- **1 kHz 正弦 Vpp<3% 的验收应放在小量程**（500 mV/div 档，前端 4.9 kHz，RC 衰减约 2%，量化约 0.2%），否则大量程的 RC 衰减 4.3% 加上信号源内阻分压，天然超过 3%，与固件实现无关。
- 大量程 1 Vpp 时 3% 对应的只有约 1.8 个 LSB，量化本身已接近 1.7%，因此大量程验收应使用 ≥5 Vpp 的信号。
- 光标电压按像素读，1 px 在 500 mV/div 是 26.3 mV（1 Vpp 的 2.6%），因此「光标与自动测量一致」的容差必须按 1 px / 1 采样点定义，不能要求逐位相等。

### 2.7 PEND 原则（F2 修过的坑，F3 必须遵守）

交接文档记录过「SINGLE 下改 Time/div 后状态栏变、波形不变」的 bug，修复原则是：**显示时基跟随当前显示帧 `s_view.sps`，不跟随待生效设置**；冻结帧不伪造时间轴、不强制重采。

F3 的光标 Δt/1/Δt 必须用 `App_DisplaySps()`（即显示帧 sps）换算；HOLD 下改了 Time/div、状态栏显示 `PEND` 时，光标读数仍按冻结帧时基计算，不受待生效设置影响。电压光标用当前 V/div（V/div 是立即生效的，不存在 PEND 语义）。

---

## 3. 需求映射（roadmap → 设计 → 验收）

| roadmap F3 条目（行号） | 本方案落点 | 验收 |
| :--- | :--- | :--- |
| 两条水平光标：ΔV 与各自电压（174 行） | §5.2、§5.3、§6.3、§7.3 | AC4 |
| 两条垂直光标：Δt、1/Δt、频率（175 行） | 同上 | AC4 |
| 自动测量 8 项（176 行） | §5.1、§6.2、§7.1 | AC1、AC2、AC4 |
| 过零/过阈值 + 迟滞（177 行） | §4.6、§7.1 | AC1、AC2 |
| 电压换算用当前档位校准系数（178 行） | 直接使用 `Frontend_RawToMv` 的 mV；不新增标定（§4.1） | AC5 |
| 整数/定点（179 行） | §4.6、§6.2、§7.1（无浮点） | 全项 |
| 新增 measure.c/.h（183 行） | 扩展现有 `Measure.c|h`（§4.1，已存在同名模块） | 构建 |
| LCD UI 增加光标层与测量结果区（184 行） | §4.4、§4.5、§5.5、§6.3 | AC3、AC4 |
| 保存每通道零点与增益（185 行） | 已由 `Frontend` 两点标定 + flash 0x080E0000 完成，F3 不改 | AC5（标定后复测） |
| 约 3–5 KB Flash、少量 RAM（190 行） | §6.8 预算表 | AC8 |
| 精度受 320 点/带宽/噪声限制（191 行） | §2.6、§10 R3 | AC1、AC5 |
| 接近 Nyquist/欠采样要提示超范围（192 行） | §4.6、§5.1（OVR 旗标 + 显示） | AC6 |
| 1 kHz 正弦频率 <5%、Vpp <3%（195 行） | §11.2 T1 | AC1 |
| 方波占空比 <5%（196 行） | §11.2 T2 | AC2 |
| 光标读数与自动测量一致（197 行） | §11.2 T3（同一帧、同一 sps；容差 1 px / 1 点） | AC4 |
| 两档量程切换后读数正确（198 行） | §11.2 T4 | AC5 |

---

## 4. 关键设计决策

### 4.1 测量算法：扩展现有 `Measure`，不新建模块

roadmap 写「新增 measure.c/.h」时假设工程里没有测量模块；实际 `User/Algorithm/Measure.c|h` 已存在并被 `App_Scope_AcqStep` 每帧调用两次（`App_Scope.c:1696` 附近，两路各一次）。因此：

- 在 `Measure_Result` 上增加 `vmax_mv`、`vmin_mv`、`duty_permille`、`flags`；`mean_mv` 语义不变（就是 roadmap 的 Vavg，文档里改叫 Vavg）。
- `Measure_Analyze` 签名不变，调用点不变，帧协议不变；两路测量与波形仍用同一份 320 点显示窗（这是「光标与自动测量一致」的结构保证）。
- 频率路径从「整数下标」升级为「Q16 插值穿越时刻」，与 `Trigger_FracQ16` 同一口径；滞回与边沿计数规则保持不变，只提高时间精度。
- 不新增 `Cursor.c`：光标只涉及位置状态与 4 个换算公式（§7.3），放在 App 层（界面任务私有），绘制仍在 `WaveView`，避免为了 100 多行再开一层。

### 4.2 光标做成「模态测量态」，从菜单进入（对标 `Cal`）

光标模式需要重映射 KEY1/两个编码器，而主界面的 KEY1/编码器1/编码器2 已有固定语义；弹窗又会遮住波形。因此采用与标定一致的模态：

- 菜单新增 `Cursors` 行，`KEY4` 进入（与 `Auto set`/`Cal` 同一交互先例）；进入时关菜单、保留状态栏与参数栏。
- 鼠标模式下：KEY1 选光标、编码器1 细调 1 px、编码器2 粗调 10 px、KEY2 退出、KEY4 仍为 RUN/HOLD。
- 进入/退出各做一次 `WaveView_Invalidate()`，避免残留像素。

被否方案：把 KEY3 显示模式扩成第 5 态进入光标模式。KEY3 是「显示什么」，光标模式是「怎么量」，混在一起会让 KEY1/编码器语义随显示态变化，也与「菜单/标定模态」的既有心智不一致。

### 4.3 光标位置用屏幕坐标；时间换算用显示帧 sps

- 竖光标存列号 x（0…319），横光标存绝对行号 y（22…211）；读数时再换算成 µs / mV。
  - 理由一：屏幕坐标是用户直接操作的量，1 px 就是 1 采样点，移动手感与波形一致；
  - 理由二：Time/div 改变后光标停在原列（常规示波器行为），读数随新时基变化，不需要迁移位置。
- 时间换算用 `App_DisplaySps()`：遵守 §2.7 的 PEND 原则；`sps=0` 或没有帧时不显示读数、不画光标。
- 电压换算用「当前通道的 V/div」与像素映射公式 `mv = (MID_Y − y) × vdiv / 19`：与 `Wave_SampleToY` 完全互逆，保证光标读数与屏幕上的位置一致；V/div 是立即生效的，不存在 PEND。

### 4.4 光标像素进入 `WaveView` 行合成管线（而不是覆盖画）

现状：`Wave_FlushRows`（`WaveView.c:348`）对每个脏行先取「背景/网格模板」，再叠两路曲线、触发电平虚线，算行指纹，变化才推送。任何「直接 `Lcd_DrawLine` 画上去」的覆盖层，都会在下一帧脏行推送时被模板擦掉（触发位置标记就是靠「每帧末尾补画」才活下来的，见 `WaveView.c:560`）。

因此光标采用：

1. `WaveView_SetCursors()` 只保存光标状态，并记录上一帧状态；
2. `WaveView_DrawTrace()` 在 `Wave_DirtyClear()` 之后，把「旧光标位置 ∪ 新光标位置」涉及的行标脏；
3. `Wave_FlushRows()` 在曲线/触发电平之后叠加光标像素（竖线按行做虚线、横线按列做虚线），再计算行指纹推送。

收益：光标随波形增量刷新一起维护，不会在帧刷新时被擦；光标移动时只重画受影响的行。代价与量化见 §7.4：竖光标移动 = 全高 190 行 ≈ 121.6 KB ≈ 46 ms；横光标移动 = 1–2 行 ≈ 0.6 ms。

### 4.5 参数栏改为 2 行 2×4 双页

现状参数栏是 1 行 5 字段（F/T/Vpp/RMS/DC，x=4/66/128/190/252，字高 9 px、栏高 28 px）。F3 要同时容纳 8 项自动测量和 7 项光标读数，一行放不下，故：

- 栏高 28 px 内排两行（9 px 行高，行首 y=215 / 228），列 x=4/82/160/238（每列 78 px，6×9 字体下最多约 12 字符）；
- 两个页面：`PARAM_PAGE_AUTO`（8 项自动测量）与 `PARAM_PAGE_CURSOR`（光标读数）；页面由「是否处于光标模式」决定，不占用任何按键；
- 切换页面时整条参数栏重画一次（17.9 KB ≈ 6.8 ms），之后恢复字段级增量。

被否方案：把 8 项拆到「设置菜单里看」。菜单弹窗 220×170 会盖住波形，无法边调光标边读数；而且菜单是模态，读数不能实时跟随。

### 4.6 频率/周期/占空比：迟滞 + 中点插值 + OVR 旗标

沿用现有迟滞规则（`h = max(幅度/8, 5 mV)`，以均值为中心），保证噪声不会反复触发；但把「边沿时刻」从整数下标升级为：

1. 用迟滞判断出现一次合格穿越（先出过 lo/hi 区间）；
2. 在穿越附近的样本里找**跨过均值**的那一对相邻点，做线性插值得到 Q16 时刻；
3. 上升沿用「均值以下 → 均值以上」、下降沿用「均值以上 → 均值以下」同一门限，因此方波占空比天然以 50% 为基准，不受门限偏置影响。

频率/周期由第一个与最后一个上升沿的 Q16 跨度算出（保留现有「最多 16 个边沿」的上限）；占空比由「上升沿→紧随下降沿」的高电平时间累加，除以对应的周期累加（配对完整才计入），全程整数。

当估计频率 > sps/4 时置 `MEASURE_FLAG_NEAR_NYQ`，参数栏把 F/T/占空比显示为 `OVR`（详见 §5.1、§12 Q5）。

### 4.7 被否/延后的方案（记录理由，避免以后重复讨论）

| 方案 | 结论 | 理由 |
| :--- | :--- | :--- |
| 新建 `Cursor.c/.h` 纯算法模块 | 否 | 只有 4 个换算公式与位置状态，放 App 层足够；多一层会增加接口与文档成本 |
| 光标读数放设置菜单弹窗 | 否 | 弹窗遮波形，无法边看边调；读数需要实时刷新 |
| KEY3 第 5 显示态进入光标模式 | 否 | 见 §4.2，语义混杂 |
| 每通道各一对水平光标 | 否 | 超 F3 范围；参数栏只有 8 个槽位 |
| 直接 `Lcd_DrawLine` 覆盖画光标 | 否 | 会被增量刷新的行模板擦掉（§4.4） |
| 光标位置写 flash 持久化 | 否 | 无需求，增加擦写与布局版本管理 |
| 用浮点算 Δt/ΔV/占空比 | 否 | 违反工程整数定点约定 |
| 光标吸附到最近采样点/波形 | 否 | 增加算法与交互复杂度，F3 不需要 |

---

## 5. 功能规格

### 5.1 自动测量（第 1 页）

| 字段 | 定义 | 单位/格式 | 无效/OVR 显示 |
| :--- | :--- | :--- | :--- |
| Vmax | 窗口内最大值 | mV / V（`Param_FormatVolt`） | 无帧：`--` |
| Vmin | 窗口内最小值 | 同上 | 同上 |
| Vpp | Vmax − Vmin | 同上 | 同上 |
| Vavg | 窗口均值（原 mean/DC） | 同上 | 同上 |
| Vrms | 真有效值（含直流） | 同上 | 同上 |
| F | 由 Q16 上升沿跨度求出的频率 | Hz/kHz/mHz（`Param_FormatFreq`） | 边沿不足：`---`；超 sps/4：`OVR` |
| T | 1/F | µs/ms（`Param_FormatPeriod`） | 同上 |
| Dty | 高电平时间/周期（均值门限） | 0.1%（`%u.%u%%`） | 配对不足：`---`；OVR 时：`OVR` |

- 8 项共用 `Measure_Result.valid` 与 `flags`：`valid=0`（无帧/参数非法）时全部 `--`；电压四项只要求 `count>0`，频率三项额外要求 `rate>0`、`count≥8`、`Vpp≥60 mV`（沿用现有 `MEASURE_MIN_AMP_MV`）。
- 显示通道仍是 `measure_ch`（KEY1 切换），两路结果都随帧发布，HOLD 下切通道立刻显示另一路（沿用 F2 行为）。
- FFT 显示模式下参数栏仍显示时域自动测量（沿用现状）。

### 5.2 光标（4 条，屏幕坐标）

| 光标 | 位置范围 | 读数 | 颜色/线型 |
| :--- | :--- | :--- | :--- |
| T1（竖，左） | x ∈ [1, 318] | 时间 t1（相对窗口起点） | 竖线：品红（`VIEW_COLOR_CURSOR_V`）；1 px 实线 |
| T2（竖，右） | 同上 | t2、Δt、1/Δt | 同 T1，同走向同色 |
| V1（横，上） | y ∈ [23, 209] | 电压 V1 | 横线：绿（`VIEW_COLOR_CURSOR_H`）；1 px 实线 |
| V2（横，下） | 同上 | 电压 V2、ΔV | 同 V1，同走向同色 |

- 进入光标模式时的默认位置（每次进入复位，见 §12 Q8）：T1 = x 80（25%）、T2 = x 240（75%）；V1 = MID_Y − 38（+2 格）、V2 = MID_Y + 38（−2 格），即 `VIEW_WAVE_MID_Y = 117` 时 y=79 / 155。
- 移动：编码器1 ±1 px，编码器2 ±10 px；正向旋转 = 竖光标向右、横光标向上（mV 增大）；到边界钳位不循环。
- 四条线只用两种颜色区分走向：竖线品红、横线绿；当前选中项由参数栏 `SEL` 字段显示（T1/T2/V1/V2），曲线区不再用颜色区分选中。竖线在横线之后绘制，交叉处竖线可见。
- 不画文字标签（避免文字被脏行刷新擦掉）：读数全部放参数栏第 2 页（§5.3），曲线区只有线。

### 5.3 光标页读数（参数栏第 2 页）

| 行 | 列 1 | 列 2 | 列 3 | 列 4 |
| :--- | :--- | :--- | :--- | :--- |
| 第 1 行 | `T1 <时间>` | `T2 <时间>` | `dT <Δt>` | `1/dT <频率>` |
| 第 2 行 | `V1 <电压>` | `V2 <电压>` | `dV <ΔV>` | `SEL <T1/T2/V1/V2>` |

换算公式见 §7.3；`SEL` 显示当前选中光标，告诉用户两个编码器在动哪一条。所有值用现有格式化函数（`Param_FormatFreq/Period/Volt`），符号与单位一致。

### 5.4 交互与状态机

**入口**：设置菜单 `Cursors` 行按 KEY4（与 `Auto set` / `Cal` 一致，行值列显示 `KEY4`）。

**光标模式键位**：

| 输入 | 行为 |
| :--- | :--- |
| KEY1 | 循环选中 T1 → T2 → V1 → V2 |
| KEY2 | 退出光标模式，回主界面；参数栏恢复自动测量页；`WaveView_Invalidate()` |
| KEY3 | 不响应（与菜单/标定一致：KEY3 只在主界面切换显示模式） |
| KEY4 | RUN / HOLD（与主界面一致；建议 HOLD 后放光标） |
| 编码器1 | 选中光标 1 px |
| 编码器2 | 选中光标 10 px |

**约束**：

- 光标模式内 V/div、Time/div 不可调（编码器已改作光标移动）；需要换档位先按 KEY2 退出。这样保证一次测量过程中刻度不变、读数不会「自己跳」。
- 进入时若处于 FFT 显示：记录当前显示模式并切到双通道（FFT 横轴是频率、纵轴是 dB，与 F3 的时域 Δt/ΔV 不同义）；退出时恢复原显示模式。
- 进入不自动暂停采集：运行中光标固定、读数随帧更新；按 KEY4 冻结后再放光标（文档提示）。
- 没有帧（`s_view.seq == 0`）时不画光标，读数显示 `---`。

### 5.5 布局与绘制顺序

```text
y 0–21    状态栏（不变）
y 22–211  波形区：网格 → 两路曲线 → 触发电平虚线 → 4 条光标（行内合成）
          → 触发位置标记（直接写，每帧补画）→ 模式角标（直接写，每帧补画）
y 212–239 参数栏：第 1 页 8 项自动测量 / 第 2 页光标读数（按模式切换）
```

- 参数栏两行：第 1 行文字顶部 y=215，第 2 行 y=228；列起点 x=4/82/160/238。
- 菜单弹窗尺寸与位置不变（220×170，`MENU_X=50`、`MENU_Y=32`），行数 10 → 11，仍 6 行可见、选中行滚动，页码显示如 `1-6/11`。
- 状态栏不改。

### 5.6 显示格式

- 频率：沿用 `Param_FormatFreq`（≥1 MHz 显示 kHz 两位小数、≥1000 显示 Hz、否则 mHz）；OVR 时显示 `OVR`。
- 周期：沿用 `Param_FormatPeriod`（≥1000 µs 显示 ms）。
- 电压：沿用 `Param_FormatVolt`（≥1000 mV 显示 V 两位小数）；Vmax/Vmin 允许负值带 `-`。
- 占空比：`%u.%u%%`（permille / 10），范围 0.0–100.0%。
- `SEL`：固定 2–3 个字符。

---

## 6. 模块、接口与数据流

### 6.1 改动文件清单

| 文件 | 改动 | 说明 |
| :--- | :--- | :--- |
| `User/Algorithm/Inc/Measure.h` | 扩展 `Measure_Result`、新增旗标宏 | 注释补 Vavg/duty 语义 |
| `User/Algorithm/Src/Measure.c` | 重写穿越扫描（Q16 + 迟滞 + 占空比）、补 vmax/vmin/duty/flags | 仍纯整数、无外设 |
| `User/View/Inc/ScopeView.h` | 扩展 `ParamBar_Info`（页面/8 项测量/光标读数）、新增 `WaveView_Cursor` 与 `WaveView_SetCursors` | 布局常量不变 |
| `User/View/Src/ParamBar.c` | 2 行 2×4、双页、切换页整条重画、新增格式化 | 复用字段级增量 |
| `User/View/Src/WaveView.c` | 新增光标状态/标脏/行内叠加；`Wave_FlushRows` 增加光标参数 | 不改行模板与指纹算法 |
| `User/App/Inc/ScopeMenu.h` | 新增 `SCOPE_MENU_ROW_CURSORS=9`，`ROW_CAL` 改 10，`ROWS` 改 11 | 其余行号不变 |
| `User/App/Src/ScopeMenu.c` | 新增 Cursors 行绘制（值列 `KEY4`） | 弹窗尺寸不变 |
| `User/App/Src/App_Scope.c` | 光标状态、模态、键位、读数、参数栏填充、菜单 KEY4 分支、UiStep 顺序、进入/退出 | 不改采集路径 |
| `CMakeLists.txt` | 不改 | `User/**` 自动收集，已含 `CONFIGURE_DEPENDS` |
| `.ioc` | 不改 | F3 不新增引脚/外设 |

### 6.2 `Measure.h` 接口

```c
#define MEASURE_FLAG_FREQ      0x01U  /* 频率/周期有效（边沿足够） */
#define MEASURE_FLAG_DUTY      0x02U  /* 占空比有效（配对完整） */
#define MEASURE_FLAG_NEAR_NYQ  0x04U  /* 估计频率 > sps/4，UI 显示 OVR */

typedef struct
{
    uint8_t  valid;          /* 1 = 电压四项可用 */
    uint8_t  flags;          /* MEASURE_FLAG_xxx */
    int32_t  vmax_mv;        /* 最大值，mV */
    int32_t  vmin_mv;        /* 最小值，mV */
    int32_t  vpp_mv;         /* 峰峰值，mV */
    int32_t  rms_mv;         /* 真有效值（含直流），mV */
    int32_t  mean_mv;        /* 直流分量（= Vavg），mV */
    int32_t  freq_mhz;       /* 频率，0.001 Hz；0 = 不可测 */
    int32_t  period_us;      /* 周期，us；0 = 不可测 */
    int32_t  duty_permille;  /* 高电平占比，0.1%；仅 FLAG_DUTY 有效 */
} Measure_Result;

void Measure_Analyze(const int32_t *samples, uint16_t count,
                     uint32_t sample_rate, Measure_Result *out);
```

- 签名与调用点不变（`App_Scope.c:1696` 内两路各一次）。
- 结构体从约 24 B 增到约 36 B：`Scope_Frame` 两份副本 + 采集栈上一份，合计约 +72 B RAM。

### 6.3 `ScopeView.h` 接口

```c
typedef enum { PARAM_PAGE_AUTO = 0U, PARAM_PAGE_CURSOR = 1U } ParamBar_Page;

typedef struct
{
    uint8_t  valid;          /* 0 = 无帧，全部画 -- */
    uint8_t  channel;        /* 1 / 2 */
    uint8_t  page;           /* PARAM_PAGE_xxx */
    uint8_t  meas_flags;     /* Measure flags：OVR 等 */
    int32_t  freq_mhz, period_us, vpp_mv, rms_mv, mean_mv;
    int32_t  vmax_mv, vmin_mv, duty_permille;
    int32_t  cur_t1_us, cur_t2_us, cur_dt_us, cur_f_mhz;
    int32_t  cur_v1_mv, cur_v2_mv, cur_dv_mv;
    uint8_t  cur_valid;      /* 1 = 有帧，可换算 */
    uint8_t  cur_sel;        /* 0=T1 1=T2 2=V1 3=V2 */
} ParamBar_Info;

typedef struct
{
    uint8_t  enabled;        /* 0 = 不画（同时擦掉上一次） */
    uint8_t  sel;            /* 0=T1 1=T2 2=V1 3=V2 */
    uint16_t x1, x2;         /* 竖光标列 1..318 */
    uint16_t y1, y2;         /* 横光标绝对行 23..209 */
} WaveView_Cursor;

void WaveView_SetCursors(const WaveView_Cursor *c);
```

- `WaveView_Data` 与 `WaveView_DrawTrace` 签名不变；光标状态由 `WaveView_SetCursors` 单独设置，`App_DrawWave` 在 `WaveView_DrawTrace` 之前调用一次（无论开关，保证退出时能擦旧线）。
- `ParamBar_Info` 从约 28 B 增到约 84 B，只做栈上临时量，不常驻。

### 6.4 `ScopeMenu.h` 接口

```c
#define SCOPE_MENU_ROWS           11U
#define SCOPE_MENU_ROW_HOLDOFF    7U
#define SCOPE_MENU_ROW_AUTO       8U   /* 不变 */
#define SCOPE_MENU_ROW_CURSORS    9U   /* 新增：KEY4 进入光标模式 */
#define SCOPE_MENU_ROW_CAL        10U  /* 由 9 改为 10 */
```

- `ScopeMenu_Info` 不新增字段：`Cursors` 行的值列固定显示 `KEY4`，与 `Auto set` 一致；行数变 11 后，`Menu_FirstVisible` 与页码自动适配（`SCOPE_MENU_ROWS - VISIBLE_ROWS`）。

### 6.5 `App_Scope.c` 内部改动

`App_State` 追加（只属于界面任务）：

```c
uint8_t  cursor_mode;      /* 1 = 光标模态 */
uint8_t  cursor_sel;       /* 0=T1 1=T2 2=V1 3=V2 */
uint8_t  cursor_prev_show; /* 进入前的显示模式（FFT 恢复用） */
uint16_t cursor_x[2];      /* T1/T2 列 */
uint16_t cursor_y[2];      /* V1/V2 绝对行 */
```

新增静态函数（`User/App/Src/App_Scope.c`）：

```c
static void    App_CursorDefaults(void);
static void    App_CursorEnter(void);
static void    App_CursorExit(void);
static uint8_t App_HandleCursor(int16_t d1, int16_t d2, uint8_t key);
static int32_t App_CursorVoltMv(uint16_t y, uint16_t vdiv_mv);
static void    App_CursorFill(ParamBar_Info *pi);
```

改动点：

1. `App_HandleMenu`（`App_Scope.c:1465`）：新增 `case SCOPE_MENU_ROW_CURSORS` 的 KEY4 分支 → `App_CursorEnter()`，返回 1。
2. `App_Scope_UiStep`（`App_Scope.c:1786`）：模态优先级改为 `标定 > 光标 > 菜单 > 主界面`；光标分支调 `App_HandleCursor`，仍走公共的 `App_PullFrame`/`App_PhaseChanged`/`App_UiDrawFrame` 收尾。
3. `App_DrawWave`（`App_Scope.c:987`）：进入 FFT 分支前先按 `cursor_mode` 组装 `WaveView_Cursor` 并 `WaveView_SetCursors`（光标模式强制非 FFT 显示）。
4. `App_DrawBars`（`App_Scope.c:838`）：按页面填 `ParamBar_Info`；光标页填 `App_CursorFill` 的结果。
5. `App_Scope_Init`（`App_Scope.c:1595`）：初始化 `cursor_mode=0`、默认位置。

### 6.6 数据流（F3 后）

```text
采集任务                              界面任务
--------                              --------
ADC 640 点 → mV×2 → 触发/重采样 → 320 点窗
  → Measure_Analyze ×2（vmax/vmin/vpp/vavg/rms/freq/period/duty）
  → s_frame{ mv1[320], mv2[320], meas[2], sps, seq, trig, trig_x }
                     ── s_lock ──►  s_view（App_PullFrame）
                                      │
                                      ├─ App_DrawBars → ParamBar_Info
                                      │    ├─ 自动页：meas[measure_ch] 8 项
                                      │    └─ 光标页：App_CursorFill()（用 s_view.sps + 当前 V/div）
                                      │
                                      └─ App_DrawWave → WaveView_Data + WaveView_Cursor
                                           → WaveView_DrawTrace（行合成含光标）
                                           → WaveView_DrawTriggerPos / DrawBadge
```

- 光标位置（`cursor_x/y`）只在界面任务读写，不进 `Scope_Frame`，因此不需要新锁。
- 读数与自动测量共用 `s_view` 的同一份 320 点窗与同一 `sps`，这是验收「一致」的结构保证。

### 6.7 并发与锁

- 不变：`s_lock`（帧交接）、`s_bus_lock`（刷屏/采集互斥）。
- 光标绘制发生在 `App_UiDrawFrame` 持 `s_bus_lock` 期间，与现有刷屏路径同锁，无新增临界区。
- 测量仍在采集任务里完成（与现状相同），不在 ISR、不在界面任务做长计算。

### 6.8 资源预算

| 模块 | Flash 估计 | RAM 估计 | 说明 |
| :--- | ---: | ---: | :--- |
| `Measure` 扩展 | +0.6–0.9 KB | +72 B | 穿越扫描 + 插值 + 占空比统计 |
| `ParamBar` 2×4/双页 | +1.0–1.4 KB | ~0（栈） | 新增格式化与布局代码 |
| `WaveView` 光标层 | +0.8–1.2 KB | +16 B | 状态、标脏、行内叠加 |
| `App_Scope` 光标模态 | +1.0–1.4 KB | +12 B（`App_State`） | 模态、键位、读数、页面 |
| `ScopeMenu` 新增行 | +0.1 KB | 0 | 一行绘制 |
| **合计** | **+3.5–5.0 KB** | **≈ +120 B** | 预算 3–5 KB；RAM 余量充足 |

- 预估不确定度约 ±20%，S6 用构建输出的 FLASH/RAM 实测替换本表；若超过 5 KB，先砍「占空比配对统计」的重复格式化与光标线型分支（不影响功能）。
- 内存余量：RAM 59,704 B（45.55%）→ +120 B 可忽略；FLASH 73,272 B（6.99%）→ +5 KB 仍 <8%。

### 6.8.1 实测（S6，2026-12-07，Debug）

| 指标 | F2 基线（文档值） | F3 实测 | 增量 | 预算 | 结论 |
| :--- | ---: | ---: | ---: | ---: | :--- |
| FLASH | 73,084 B | 78,036 B（text 77,800 + data 236） | +4,952 B | ≤ +5 KB | 符合 |
| RAM | 59,704 B | 59,928 B（bss 59,692 + data 236） | +224 B | ≤ +512 B | 符合 |
| CCMRAM | 0 | 0 | 0 | — | 符合 |
| 构建告警 | 0 | 0 错误 / 0 警告 | — | 0/0 | 符合 |

- 百分比：FLASH 7.44%、RAM 45.72%。按开工前工作区同配置基线 73,272 B 计，FLASH 增量为 +4,764 B（其余 188 B 为非 F3 的工作区差异）。
- 编译期发现 64 位除法会引入 `__aeabi_uldivmod`/`__aeabi_ldivmod`，光标读数与频率计算改用 32 位整数后 FLASH 从 78,692 B 降到 78,104 B（省 588 B）；随后光标配色去掉选中色分支，再省 68 B 至 78,036 B。

---

## 7. 关键流程

### 7.1 自动测量流程（伪代码）

```c
/* 基本统计（沿用现有循环） */
sum, sum_sq, vmin, vmax, mean
valid = 1

/* 频率/占空比前置条件 */
if (rate == 0 || count < 8 || (vmax - vmin) < 60) return;

hyst = max((vmax - vmin) / 8, 5)
lo = mean - hyst; hi = mean + hyst

state = (s[0] > mean) ? ABOVE : BELOW
first_rise = -1; last_rise = -1; rises = 0
prev_rise = -1; pending_high = -1
high_sum = 0; period_sum = 0

for (i = 1; i < count; i++) {
    if (state == BELOW && s[i] > hi) {
        q = REFINE_RISE(i);            /* 找跨 mean 的一对点，Q16 */
        last_rise = q; rises++;
        if (first_rise < 0) first_rise = q;
        if (prev_rise >= 0 && pending_high >= 0) {
            high_sum += pending_high;
            period_sum += q - prev_rise;
            pending_high = -1;
        }
        prev_rise = q;
        state = ABOVE;
        if (rises >= 16) break;
    } else if (state == ABOVE && s[i] < lo) {
        q = REFINE_FALL(i);
        if (prev_rise >= 0) pending_high = q - prev_rise;
        state = BELOW;
    }
}

if (rises >= 2) {
    span = last_rise - first_rise;          /* Q16 */
    freq_mhz  = sps * (rises - 1) * 65536 * 1000 / span;
    period_us = span * 1000000 / (sps * (rises - 1) * 65536);
    if (freq_mhz * 4 > sps * 1000) flags |= NEAR_NYQ;
}
if (period_sum > 0) {
    duty_permille = high_sum * 1000 / period_sum;
    flags |= DUTY;
}
```

`REFINE_RISE(i)`：从 i 向前退到「最后一个 ≤ mean 的样本」k−1，取 k（> mean），
`frac = (mean − s[k−1]) * 65536 / (s[k] − s[k−1])`，返回 `(k−1) * 65536 + frac`；
`REFINE_FALL(i)` 对称（最后一个 ≥ mean，再取 < mean）。两个分母都不为 0（一侧 ≤ mean、一侧 > mean）。

### 7.2 占空比与「配对完整」

- 只有「上升沿 → 紧随下降沿」的一对计入 `high_sum`；
- 只有「上升沿 → 下一次上升沿」的一对计入 `period_sum`，且该周期内必须有配对的高电平段（否则不计，避免把缺边沿的周期算成 0%）；
- 至少要有一个完整周期，`period_sum > 0` 才置 `MEASURE_FLAG_DUTY`；否则字段显示 `---`；
- 极端占空比（如 1%）在 80 采样点/周期时只有 0.8 个采样点宽：插值仍能给出数值，但精度受量化限制，文档提示用更慢时基或更快采样。

### 7.3 光标读数换算

```c
sps = App_DisplaySps();                    /* 显示帧时基，0 = 无帧 */
if (sps == 0 || s_view.seq == 0) { 全部 --- }

t1_us  = (int64_t)x1 * 1000000 / sps;      /* 相对窗口起点 */
t2_us  = (int64_t)x2 * 1000000 / sps;
dt_us  = (int64_t)abs(x2 - x1) * 1000000 / sps;
f_mhz  = (dt_us > 0) ? (int32_t)(1000000000LL / dt_us) : 0;  /* 1/Δt */

/* 电压：与 Wave_SampleToY 互逆；四舍五入按符号处理，避免负数舍入偏差 */
v1_mv = SIGNED_ROUND((int64_t)(VIEW_WAVE_MID_Y - y1) * vdiv_mv, 19);
v2_mv = SIGNED_ROUND((int64_t)(VIEW_WAVE_MID_Y - y2) * vdiv_mv, 19);
dv_mv = v1_mv - v2_mv;
```

`SIGNED_ROUND(n, d)`：`n >= 0` 时 `(n + d/2) / d`，`n < 0` 时 `-((-n + d/2) / d)`。

### 7.4 光标绘制与增量刷新

1. `WaveView` 静态保存 `s_cursor`（画出来的状态）与 `s_cursor_prev`（上一次）。
2. `WaveView_SetCursors(c)`：保存到 `s_cursor`，不直接写屏；若与 `s_cursor_prev` 不同，置 `s_cursor_changed`。
3. `WaveView_DrawTrace()`：`Wave_DirtyClear()` 之后，若 `s_cursor_changed`：
   - 竖光标（x 变化或开关）：标脏全部 190 行；
   - 横光标（y 变化或开关）：标脏旧行 + 新行（1–2 行）；
   - `s_cursor_prev = s_cursor`，清 `s_cursor_changed`。
4. `Wave_FlushRows()`：在曲线与触发电平之后调用 `Wave_OverlayCursor(buf, y)`：
   - 竖线：对每条启用的竖光标，若 `y` 满足该光标的虚线相位，则 `buf[x] = color`；
   - 横线：若 `y` 等于横光标行，则按虚线相位把整行点亮；
   - 先画未选中（灰），再画选中（白），保证选中压在最上。
5. 行指纹照旧参与：光标移动会改变对应行的哈希，自然推送；没有变化的行不发。

代价（21 Mbit/s，320×190）：

| 操作 | 标脏行数 | 数据量 | 时间 |
| :--- | ---: | ---: | ---: |
| 竖光标移动 1 格 | 190 | 121.6 KB | ≈ 46 ms |
| 横光标移动 1 格 | 1–2 | 0.64–1.28 KB | ≈ 0.3–0.6 ms |
| 光标模式开关 | 190 | 121.6 KB | ≈ 46 ms |
| 帧刷新（无光标） | 原有脏行 | 原有 | 不变 |

竖光标调整时的观感约 20 fps；编码器是用户节拍（不会每 10 ms 连续转），且 `s_draw_pending` 已把同一 UI 周期的多次输入合并成一次重画。若上板实测不可接受，再考虑「只推光标列附近的窄窗口」优化（列入 §10 R1 的后备方案，不在本期范围）。

### 7.5 边界情况

| 情况 | 行为 |
| :--- | :--- |
| 无帧（`seq=0`） | 不画光标；参数栏全 `--`；进入光标模式允许，但两个编码器操作无读数 |
| `sps=0` | 读数保护，不除零 |
| FFT 显示 | 进入光标模式时记住并切双通道；退出恢复；光标模式内不画频谱 |
| HOLD + 改 Time/div（PEND） | 状态栏 `PEND`；光标 Δt 仍按冻结帧 `s_view.sps`，读数不变 |
| SINGLE DONE | 冻结帧 + 光标可用；KEY4 重新武装后光标读数随新帧更新 |
| 两光标重合 | Δt=0 → `1/dT` 显示 `---`；ΔV=0 正常显示 0 |
| 光标 x 越界 | 进模态时钳到 [1,318]，编码器继续钳位 |
| 横光标与触发电平线/触发位置标记重叠 | 光标在行缓冲里合成，优先显示；触发位置标记是直接写，可能覆盖 1–2 个像素，下一帧恢复（上板目检确认） |
| 菜单 11 行滚动 | `Menu_FirstVisible` 自动适配；页码 `1-6/11` |
| 标定流程中 | 标定优先于光标，光标模态不可进入（菜单 KEY4 仍走 Cal 分支） |

---
## 8. 实施步骤（S1–S6，每步可独立构建与回滚）

每个步骤的门禁都包含：`stm32_build` 0 错误 0 警告；只改 `User/` 下文件，不碰 `Core/`；不运行 `stm32_generate`；需要上板时先 `stm32_debug_stop` 释放探针，烧录成功以 `Programming Finished` + `Verified OK` 为准。

### S1（0.5 天）扩展 `Measure`

- 改 `Measure.h`：`Measure_Result` 增 `vmax_mv/vmin_mv/duty_permille/flags`；补 `MEASURE_FLAG_*` 与字段注释（Vavg 即 mean）。
- 改 `Measure.c`：统计循环补 vmax/vmin；把频率段重构为 Q16 穿越扫描（§7.1），同时得到 freq/period/duty；超 sps/4 置 NEAR_NYQ；保留 `MEASURE_MAX_EDGES=16`、`MEASURE_MIN_AMP_MV=60`、`MEASURE_HYST_MIN_MV=5` 语义。
- 调用点不动（`App_Scope.c:1696` 内两路 `Measure_Analyze`）。
- 门禁：构建 0/0；代码审查确认（a）无浮点/无除法零风险（REFINE 的分母恒 >0）；（b）int64 中间量上界校验：`sps×(edges−1)×65536×1000` ≤ 1e6×15×6.55e7 ≈ 9.8e14 < 9.2e18；（c）旧字段语义不变（Vpp/RMS/mean 完全同值；freq/period 允许因插值小幅改善）。
- 回滚：单文件 + 头文件，git 还原；此步不改行为可见项（参数栏仍 5 字段）。

### S2（0.5 天）参数栏 2 行 2×4 + 自动测量页

- 改 `ScopeView.h`（`ParamBar_Info` 增字段与 `page`）与 `ParamBar.c`（两行布局、8 字段、页切换整条重画、`Param_FormatDuty` 等格式化）。
- 改 `App_DrawBars`（`App_Scope.c:838`）：填 8 项；`page` 暂时固定 `PARAM_PAGE_AUTO`；光标字段填 0，等 S4 接入。
- 门禁：烧录上板，目检 8 项不重叠、不串行、不残字；改 V/div 或换信号后字段只重画变化项（观察不闪烁）；菜单/FFT/HOLD 下参数栏正常；构建 0/0。
- 风险：布局与现有截图/文档不一致 → 记入附录 C，S6 统一同步。

### S3（0.5 天）`WaveView` 光标图层

- 改 `ScopeView.h`（`WaveView_Cursor`、`WaveView_SetCursors` 声明）与 `WaveView.c`（状态、旧/新位置标脏、行内叠加、选中高亮）。
- `App_DrawWave`（`App_Scope.c:987`）在 `WaveView_DrawTrace` 之前调用 `WaveView_SetCursors`；S3 阶段可用固定值（T1=80、T2=240、V1=79、V2=155、`enabled=1`）验证绘制，不接输入。
- 门禁：烧录上板；固定光标在连续帧刷新（RUN）下不被擦掉；光标随 V/div、显示模式切换正确重画；触发位置标记与角标仍正常；竖光标移动 1 格的重画耗时目测可接受（记录观感）。
- 回滚：`WaveView.c` 与头文件；`App_DrawWave` 的调用可单独去掉。

### S4（1 天）光标模态与读数

- `ScopeMenu.h/.c`：新增 `Cursors` 行（值列 `KEY4`），`ROWS=11`、`CAL=10`。
- `App_Scope.c`：`App_State` 字段、`App_CursorDefaults/Enter/Exit/HandleCursor/CursorVoltMv/CursorFill`；`App_HandleMenu` 的 KEY4 分支；`UiStep` 模态优先级；`App_DrawBars` 按页面填充；`App_DrawWave` 组装 `WaveView_Cursor`；进入时 FFT 处理。
- `ParamBar_Info.page` 接 `cursor_mode`，切换页整条重画一次。
- 门禁：烧录上板；进入/退出、KEY1 选择、两个编码器步进、边界钳位、读数与手算一致（例：sps=80 kSa/s、x2−x1=80 → Δt=1.000 ms、1/Δt=1000.0 Hz；V/div=500 mV、y 差 38 行 → ΔV≈1.00 V）；HOLD/RUN、无帧、菜单返回路径正常。
- 回滚：本步改动集中在菜单与 App，单独还原即回到 S3 的固定光标状态。

### S5（0.25 天）边界与 OVR

- 参数栏：`flags` 驱动的 `OVR`/`---` 显示；光标重合、无帧、PEND、SINGLE DONE 的处理；量程切换后复测。
- 门禁：§11.2 的 T5、T6、T7 通过；构建 0/0。

### S6（0.5–1 天）文档同步与上板验收

- 按附录 C 更新 7 份文档；把本文件 §6.8 的估算替换为构建实测值；更新 `HARDWARE_FEATURE_ROADMAP.md` 中 F3 的状态（完成软件 MVP / 待上板验收，与 F2 的表述口径一致）。
- 执行 §11.2 全矩阵，按 §11.3 记录证据；不通过项写偏差原因，不静默改验收口径。
- 门禁：全部 AC 通过，或偏差项经确认并记录。

### 工作量汇总

| 步骤 | 内容 | 人日 |
| :--- | :--- | ---: |
| S1 | Measure 扩展 | 0.5 |
| S2 | 参数栏 2×4/自动页 | 0.5 |
| S3 | WaveView 光标层 | 0.5 |
| S4 | 光标模态与读数 | 1.0 |
| S5 | 边界与 OVR | 0.25 |
| S6 | 文档与验收 | 0.75 |
| **合计** |  | **2.75–3.5** |

与 roadmap 的 2–3 天基本吻合（上板调试与文档同步通常是超支项，按 3.5 天上限排期更稳）。

---

## 9. 依赖与前置条件

1. **F2 基线**：当前工作区已含 F2 的触发/预触发/Holdoff（FLASH 73,272 B），F3 在其上增量开发；若 F2 代码有未提交改动，先确认基线再开工。
2. **前端标定已完成**：两通道 × 两量程的四套零点/增益必须用菜单 `Cal` 行在设备上实测并 `Frontend_CalSave()` 写入 flash 0x080E0000；否则 F3 的电压读数与 AC5 不成立（这是「不写死 3.3 V/4095」的前提）。
3. **跳线与档位一致**：状态栏 `S`/`W` 必须与实际跳线乙位置一致；不一致时读数无意义（软件无法检测跳线）。
4. **构建与烧录环境**：cmake/ninja/arm-none-eabi-gcc 可用；探针（ST-Link / DAPLink）空闲；烧录前释放调试会话。
5. **验收仪器**：信号发生器（1 kHz 正弦、可调占空比方波），可选万用表/示波器用于核对探头端实际幅度（见 §12 Q1）。
6. **文档基线**：F2 后已同步 `CONTROLS.md`、`README.md`、`PROJECT_SPEC.md`、`LCD_UI_DESIGN.md`、`INTERVIEW_QA.md`、`TROUBLESHOOTING.md`，F3 在其上追加。
7. **不需要**：`.ioc` 事务/CubeMX 生成、ADC/DMA 改动、新外设、CMake 登记（`User/**` 自动收集）。

---

## 10. 风险与应对

| 编号 | 风险 | 触发条件 | 影响 | 应对 | 阶段 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| R1 | 竖光标移动触发 190 行重画（约 46 ms） | 光标模式下转编码器1/2 调竖光标 | 调整手感约 20 fps，快速连转时滞后 | `s_draw_pending` 已合并同周期输入；实测可接受则保留；不可接受再做「只推光标列附近窄窗口」优化（后备，不在本期） | S3/S4 |
| R2 | 参数栏 2×4 改版引入串行/残字/闪屏 | 任意数值变化、页切换 | 读数不可读 | 页切换整条重画；字段缓存按页失效；上板逐项目检（T7） | S2 |
| R3 | Vpp 3% 验收线受前端 RC/输入阻抗限制 | 1 kHz 正弦、大量程或高阻源 | 与固件无关的「超标」 | 验收放在小量程（RC −2%）；大量程用 ≥5 Vpp；核对探头端实际幅度；口径需确认（Q1） | 验收 |
| R4 | 频率接近 Nyquist 时读数失真 | 信号频率 > sps/4 | 显示错误频率 | `NEAR_NYQ` 旗标 + `OVR` 显示；测试 T5；阈值可调（Q5） | S5 |
| R5 | 低采样率下占空比精度不足 | sps 低、占空比极端 | 占空比误差 >5% | 用 Q16 插值；测试 25/50/75%；文档提示选更慢时基（周期点数更多） | S1/S5 |
| R6 | 光标读数与自动测量「看起来不一致」 | 按像素读 vs 按采样算 | 用户质疑 | 同帧同 sps；容差定义为 1 px / 1 采样点并在文档写清；验收按容差判定 | 验收 |
| R7 | 菜单行号变化（CAL 9→10）引入回归 | 改 `ScopeMenu.h` | Auto/Cal 行错位 | 常量集中定义；回归 T7 覆盖所有行 | S4 |
| R8 | FFT 与光标模态互相干扰 | 在 FFT 下进入光标模式 | 显示错乱/读数无意义 | 进入时记录并切双通道，退出恢复；测试覆盖 | S4 |
| R9 | 冻结帧（PEND）时间轴错位 | HOLD 下改 Time/div 后看光标 | Δt 错 | 用 `App_DisplaySps()`（显示帧 sps）；T6 专门验证 | S4/S5 |
| R10 | Flash 超 5 KB 预算 | 实现膨胀 | 违背 roadmap 预算 | S6 实测；超限先删重复格式化/线型分支（不影响功能） | S6 |
| R11 | 无帧时画光标/除零 | 上电即进光标模式 | 崩溃或假读数 | `seq==0`/`sps==0` 提前返回；读数 `---` | S4/S5 |
| R12 | 文档与实现再次漂移 | 只改代码 | 交接成本上升 | 附录 C 清单逐项勾；roadmap 状态同步 | S6 |

---

## 11. 验证方式与验收标准

### 11.1 构建与资源门禁

1. `stm32_build`：0 error、0 warning（项目既有基线就是 0/0）。
2. 资源：记录 build 报告的 FLASH/RAM 绝对值与相对基线（73,272 B / 59,704 B）的增量；AC8 要求 Flash 增量 ≤5 KB、RAM 增量 ≤512 B。
3. 烧录：`stm32_flash` 成功证据 `Programming Finished` + `Verified OK`；失败先 `stm32_doctor`（探针/端口/残留进程），不改代码掩盖。
4. 不改 `.ioc`：无需 `stm32_ioc_plan/apply`，也无需 `stm32_generate`；若实现中意外需要引脚，停止并回到方案评审（不在本方案范围）。

### 11.2 测试矩阵

统一条件：CH1、AUTO 触发、上升沿、电平 0 mV、预触发 50%、Holdoff OFF；前端已标定；跳线与状态栏 S/W 一致。

| 编号 | 激励 | 设置 | 期望 | 容差 | 对应 AC |
| :--- | :--- | :--- | :--- | :--- | :--- |
| T1 | 1 kHz 正弦，1 Vpp | 500 mV/div（小量程）、500 µs/div | F≈1000 Hz；Vpp≈1000 mV；Vmax≈+500、Vmin≈−500 | F <5%；Vpp <3%（30 mV） | AC1 |
| T2 | 1 kHz 方波 0–1 V，占空比 25% / 50% / 75% | 500 mV/div、500 µs/div | Dty≈25.0 / 50.0 / 75.0% | ≤5 个百分点 | AC2 |
| T3 | 同 T1 | HOLD；T1=上升沿、T2=下一个上升沿；V1=波峰、V2=波谷 | Δt≈1.000 ms；1/Δt≈1.000 kHz；ΔV≈Vpp | Δt ≤1 采样点（12.5 µs）；ΔV ≤1 px（26 mV）+ 目测 | AC4 |
| T4 | 5 Vpp 1 kHz 方波 / 1 Vpp 1 kHz 正弦 | 2.00 V/div（大量程）/ 500 mV/div（小量程），切换跳线乙 | 两档 Vpp、F、Dty 均在容差内；状态栏 S/W 与跳线一致 | 同 T1/T2 | AC5 |
| T5 | 300 Hz 正弦（幅度经前端后 >60 mV） | 50 ms/div（1 kSa/s，f/fs=0.3） | F/T/Dty 显示 `OVR`；Vmax/Vmin/Vpp 正常 | 文案与旗标正确 | AC6 |
| T6 | 1 kHz 正弦 | HOLD→500 µs/div 记录 Δt→改 200 µs/div（显示 PEND）→进入光标模式 | Δt 仍按冻结帧 80 kSa/s 计算（≈1.000 ms），不随待生效 200 kSa/s 变化 | 1 采样点 | AC7 |
| T7 | 回归套件 | 菜单 11 行/6 可见滚动；Auto/Cal 行；F2 三模式 + SINGLE + Holdoff + 预触发；FFT 进出；标定流程；20 分钟 RUN | 全部与 F2 行为一致；无残影/卡死/复位 | 无可见回归 | AC8 |
| T8 | 构建产物 | 最终固件 | Flash/RAM 增量在预算内；0/0 | ≤5 KB / ≤512 B | AC8 |

补充说明：

- T1 的 1 Vpp 幅度是「信号源设定值」，如果源内阻 50 Ω 且大量程输入阻抗低，探头端会再低 3% 左右；小量程下约为 0.5%，仍在 3% 内。若源幅度不可信，用万用表量探头端。
- OVR 用例选 300 Hz 是因为它落在「3.3 个采样点/周期」，迟滞检测已不可靠但信号确实存在；这只是演示 OVR 的判定，不代表测量该频率的推荐设置。
- 所有测试必须在 `Frontend` 标定有效后进行；换跳线后要等新帧（状态栏不再 PEND）再读数。

### 11.3 证据记录表（S6 填写）

| 测试项 | 固件版本/日期 | 设置 | 激励 | 期望 | 实测 | 判定 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| T1 | v1.1 / 2026-12-07 | 已实现，待上板 | 1 kHz 正弦 1 Vpp | F≈1000 Hz（<5%）、Vpp≈1000 mV（<3%） | 待上板 | 待定 | 按 §11.1 小量程设置 |
| T2 | v1.1 / 2026-12-07 | 已实现，待上板 | 1 kHz 方波 25/50/75% | Dty 误差 ≤5 个百分点 | 待上板 | 待定 | 按 §11.1 |
| T3 | v1.1 / 2026-12-07 | 已实现，待上板 | HOLD 后光标卡沿/峰谷 | Δt≈1.000 ms、1/Δt≈1.000 kHz、ΔV≈Vpp | 待上板 | 待定 | 与自动测量对读 |
| T4 | v1.1 / 2026-12-07 | 已实现，待上板 | 5 Vpp 方波大量程 / 1 Vpp 正弦小量程 | 两档 Vpp/F/Dty 在容差内 | 待上板 | 待定 | 检查标定分母一致 |
| T5 | v1.1 / 2026-12-07 | 已实现，待上板 | 300 Hz 正弦，1 kSa/s | F/T/Dty 显示 `OVR`，电压项正常 | 待上板 | 待定 | 判定 sps/4 |
| T6 | v1.1 / 2026-12-07 | 已实现，待上板 | HOLD 后改时基到 PEND，进光标 | Δt 按冻结帧 sps 计算 | 待上板 | 待定 | 冻结帧一致性 |
| T7 | v1.1 / 2026-12-07 | 已实现，待上板 | 菜单/Auto/Cal/F2 触发/FFT/标定/20 min RUN | 无可见回归 | 待上板 | 待定 | 回归套件 |
| T8 | v1.1 / 2026-12-07 | Debug 构建 | 最终固件 | Flash/RAM 增量在预算内；0/0 | FLASH 78,036 B / RAM 59,928 B；相对 F2 +4,952 B / +224 B；0/0 | 通过（软件侧） | 上板确认无回归 |

构建证据：FLASH 78,036 B（7.44%）、RAM 59,928 B（45.72%）、增量 +4,952 / +224（按开工前基线 +4,764）；烧录日志待上板（`Programming Finished` / `Verified OK`）。

### 11.4 验收标准（AC → roadmap）

| AC | 标准 | roadmap 对应 |
| :--- | :--- | :--- |
| AC1 | 1 kHz 正弦频率误差 <5%、Vpp 误差 <3%（小量程 1 Vpp，T1） | 195 行 |
| AC2 | 方波占空比误差 <5 个百分点（T2） | 196 行 |
| AC3 | 8 项自动测量同屏可读、无重叠/残字（T7 目检） | 176/184 行 |
| AC4 | 光标读数与自动测量一致（1 px / 1 采样点容差，T3） | 197 行 |
| AC5 | 两档量程切换后读数正确（T4） | 198 行 |
| AC6 | 接近 Nyquist/欠采样显示 OVR（T5） | 192 行 |
| AC7 | 冻结帧（PEND）下光标时基正确（T6） | F2 修复原则 |
| AC8 | 构建 0/0；Flash 增量 ≤5 KB、RAM ≤512 B；无 F2 回归（T7/T8） | 190 行 |

---

## 12. 需要确认的问题（信息不足或需要决策）

> 实现状态（v1.1）：Q2 已由用户确认（现场有可调占空比 PWM 设备）；Q1 按「小量程 1 Vpp」口径执行并在 §2.6/T1 固定；Q3–Q11 均按本方案默认值落地（键位、双页、OVR、锁档、单通道横光标、默认位置不持久化、高有效占空比、Cursors 第 10 行）。以下保留原问题供追溯与后续改版决策。

1. **Vpp 3% 的基准与测试档位**：按 §2.6 的推导，1 kHz 正弦在大量程会被前端 RC 衰减约 4.3%，低阻源还会额外分压；3% 只在**小量程**且源幅度可信时可达。请确认验收口径：小量程 1 Vpp（推荐）、还是允许 1 kHz 用 5%、或用 500 Hz？
2. **验收仪器**：现场是否有信号发生器（正弦 + 可调占空比方波）？若没有，是否接受用开发板自身的 PWM/定时器输出作为替代激励（这会引入新的测试方案，需要单独立项确认）。
3. **光标入口与键位**：菜单新增 `Cursors` 行 + KEY4 进入、KEY1 选光标、编码器1 细/2 粗、KEY2 退出、KEY4 保持 RUN/HOLD，是否符合操作习惯？
4. **参数栏改版**：由 1 行 5 字段改为 2 行 2×4 双页（自动测量页 / 光标页）是否可接受？这会改变现有界面截图与文档描述。
5. **OVR 判定**：阈值取 sps/4（每周期 4 点）是否合适？显示文案用 `OVR` 还是 `---`/`>NYQ`？
6. **光标模式内的档位锁定**：进入光标模式后 V/div、Time/div 不可调（编码器改作光标移动），是否接受？若希望可调，需要额外约定「改档位时光标读数如何更新」。
7. **水平光标的作用范围**：只对当前通道（`measure_ch`）做一对水平光标，是否符合 F3 范围？是否需要「每通道各一对」（会超出 8 个参数字段与 F3 预算）。
8. **光标位置策略**：每次进入复位到 25%/75% 与 ±2 格、且不做掉电保存，是否接受？
9. **占空比定义**：按「高电平时间/周期、以均值为门限」显示；对低有效信号（如 3.3 V→0 V 的负脉冲）仍显示高占比，用户需自行换算，是否需要在界面上加反转提示？
10. **菜单行位置**：`Cursors` 放在 `Auto set` 之后、`Cal` 之前（11 行、6 行可见滚动），是否接受？
11. **双路自动测量**：参数栏只显示当前通道的 8 项（沿用 F2 的 KEY1 切换语义），是否足够？若要求两路同屏，需要重新排布参数栏（范围与工作量增加）。

以上 1、2 影响验收结论，3–11 影响交互与范围，建议在 S1 开工前一次性确认；未确认项按本方案默认值实现，并在文档中标注「待确认」。

---

## 13. 结论

- F3 在现有代码与约束下**可执行**：测量、光标、UI 都有可复用的落点；不改硬件、不改 `.ioc`、不引入新依赖。
- 主要工程量在 UI（参数栏改版、光标图层与模态），算法部分因为 `Measure` 已存在而比 roadmap 预计的小。
- 建议顺序：先 S1+S2（测量数值与布局上板确认），再 S3+S4（光标绘制与交互），最后 S5+S6（边界、文档、验收）。这样即使 S3 的重画代价需要调整，也不影响自动测量的交付。
- 两个需要先拍板的外部条件：验收口径（Q1）与仪器（Q2）；其余交互项按本方案默认值推进，改动成本低。

---

## 附录 A　设计取值清单（区分「文档既有事实」与「本方案选择」）

**A.1 来自现有文档/代码的事实（不可改）**

- 320×240 横屏；状态栏 22 px、波形区 190 px、参数栏 28 px；8×10 网格、每格 40×19 px、中轴 y=117（`ScopeView.h`）。
- `sps = 40e6 / tdiv_us`，钳 1 kSa/s…1 MSa/s；每帧 640 点，显示窗 320 点（`App_Scope.c`、`LCD_UI_DESIGN.md` §7.3）。
- 前端 RC：大量程约 3.3 kHz、小量程约 4.9 kHz（`FRONTEND_BIAS_DESIGN.md:160`）；输入阻抗 1.4–10.5 kΩ（`INTERVIEW_QA.md:737`）。
- 8 项测量、迟滞、整数定点、校准系数、3–5 KB 预算：roadmap 第 166–201 行。
- Q16 插值、行指纹增量刷新、字段级文字增量、模态流程：`Trigger.c`、`WaveView.c`、`ParamBar.c`、`App_Scope.c` 现有实现。
- PEND 原则：显示时基跟随显示帧（交接文档 F2 修复记录）。

**A.2 本方案的设计选择（需按 §12 确认）**

- OVR 阈值 `f > sps/4`；OVR 文案 `OVR`。
- 参数栏 2 行 2×4、两个页面、列宽 78 px。
- 光标默认位置 25%/75%、±2 格；步进 1 px / 10 px；不持久化。
- 光标模态入口（菜单 `Cursors` 行 + KEY4）、键位映射、进入不自动暂停。
- 水平光标只对当前通道。
- 光标模式内锁定 V/div 与 Time/div。
- 频率/周期/占空比统一用「均值门限 + Q16 插值」，边沿计数上限沿用 16。

## 附录 B　常量与公式速查

| 项 | 值/公式 | 出处/说明 |
| :--- | :--- | :--- |
| 波形中心线 | `VIEW_WAVE_MID_Y = 117` | `ScopeView.h` |
| 每格像素 | `VIEW_PX_PER_VDIV = 19` | 同上 |
| 电压↔像素 | `y = 117 − mv×19/vdiv`；`mv = (117−y)×vdiv/19` | `Wave_SampleToY` 的逆 |
| 采样率 | `sps = 40e6/tdiv_us`，钳 [1e3, 1e6] | `App_Timebase` |
| 窗口时长 | `320/sps` | 设计推导 |
| f_min | `sps/320` | 至少 2 个上升沿 |
| f_max（OVR） | `sps/4` | 本方案取值 |
| 频率 | `f(mHz) = sps×(N−1)×65536×1000 / span_q16` | §7.1 |
| 周期 | `T(us) = span_q16×1e6 / (sps×(N−1)×65536)` | §7.1 |
| 占空比 | `duty(0.1%) = high_sum×1000 / period_sum` | §7.1/§7.2 |
| 光标 Δt | `Δt(us) = |x2−x1|×1e6/sps` | §7.3 |
| 光标 1/Δt | `f(mHz) = 1e9/Δt(us)` | §7.3 |
| 光标 ΔV | `ΔV = V1 − V2`，`V = (117−y)×vdiv/19` | §7.3 |
| 测量下限幅度 | 60 mV（`MEASURE_MIN_AMP_MV`） | `Measure.c` |
| 迟滞下限 | 5 mV（`MEASURE_HYST_MIN_MV`） | 同上 |
| 最大边沿数 | 16 | 同上 |

## 附录 C　文档同步清单（S6）

| 文件 | 需要更新的内容 |
| :--- | :--- |
| `CONTROLS.md` | 主界面/菜单/光标模式三张键位表；`Cursors` 行；参数栏两页说明；光标步进与边界 |
| `README.md` | 功能清单加「光标 + 8 项自动测量」；主界面操作表补 KEY 进入方式 |
| `PROJECT_SPEC.md` | 测量章节（8 项 + OVR + 可测范围表）；交互章节（光标模态）；分层图加光标层 |
| `LCD_UI_DESIGN.md` | 参数栏改为 2 行 2×4 双页；菜单 11 行/6 可见；交互表补光标模式；架构图 WaveView 光标 |
| `INTERVIEW_QA.md` | 新增/改写问答：怎么测频率、光标怎么用、为什么接近 Nyquist 显示 OVR、精度受什么限制 |
| `TROUBLESHOOTING.md` | 读数 `---`/`OVR` 的排查（时基选择、幅度 <60 mV、跳线档位不一致） |
| `HARDWARE_FEATURE_ROADMAP.md` | F3 状态改为「软件 MVP 完成 / 待上板验收」，与 F2 表述一致；资源数字更新 |

执行状态（2026-12-07）：上表 7 份文档均已同步（CONTROLS、README、PROJECT_SPEC、LCD_UI_DESIGN、INTERVIEW_QA、TROUBLESHOOTING、HARDWARE_FEATURE_ROADMAP），并在 TROUBLESHOOTING §15.15 单列实现记录；T1–T7 仍待上板，T8 软件侧已满足。

## 附录 D　变更影响与回滚

- 每一步只动 `User/` 下文件；不涉及 `Core/`、`.ioc`、链接脚本、启动文件、CMake 配置，回滚只需 `git checkout` 对应文件。
- `Scope_Frame` 结构随 `Measure_Result` 变大，但只在本工程内部使用，不涉及 flash 存储布局或外部协议。
- 光标不写 flash，不改变 `Frontend` 的 0x080E0000 标定扇区布局，不存在兼容性问题。
- 若 S2 的参数栏改版被否，可退回「1 行 5 字段 + 菜单弹窗看扩展项」的临时方案，但需重新评估 §12 Q4。

