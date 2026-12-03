# F2 单次触发 / 预触发 / Holdoff 实现方案

| 项目 | 内容 |
|---|---|
| 文档版本 | v1.1（软件 MVP 已实现，待上板验收） |
| 日期 | 2026-12-03 |
| 适用工程 | `D:\基于STM32F407ZGT6的简易示波器` |
| 目标特性 | F2：单次触发、预触发比例、Holdoff |
| 当前状态 | 软件 MVP 已实现；构建 0 错误/0 警告；未上板实测 |
| 实现结果 | 见 §0.1；资源、差异与验证状态以该节为准 |
| 关联文档 | `README.md`、`PROJECT_SPEC.md`、`HARDWARE_FEATURE_ROADMAP.md`、`TROUBLESHOOTING.md` |

> 本文原为**实现方案**，v1.1 补充了实际实施结果与差异；文中接口签名只表达契约，不包含函数体。
> 具体代码以 `User/` 下已落地的 5 个文件为准，资源与验证状态见 §0.1。

---

## 0. 结论摘要

1. **F2 采用“保留 640 点帧式采集 + 采后软件触发判定”的 MVP 路线**，不把 ADC 改成连续环形 DMA。这样可以在不碰 `.ioc`、不改 ADC 驱动、不增加大缓冲的前提下，交付单次、常规、自动三种触发模式，0/25/50% 预触发和 Holdoff。
2. **核心状态机放在 `User/App/Src/App_Scope.c`**；菜单扩展放在 `ScopeMenu.c/.h`；触发位置标记和模式角标放在 `WaveView.c/.h`。不新增源文件，根 `CMakeLists.txt` 已自动收集 `User/` 下的源文件，无需改构建脚本。
3. **默认值保持现状**：AUTO、预触发 50%、Holdoff 0、上升沿、CH1 触发。上电仍是 HOLD，按 KEY4 启动。这样 F2 合入后，原有使用习惯和 AUTO 自由运行行为不变。
4. **明确的能力边界**：触发判定发生在整帧采完之后，因此单次触发的“冻结时刻”最多比真实触发点晚一帧；Holdoff 以 1 ms tick 计时、按帧粒度生效，最快档位下最小有效值约 20 ms，慢时基下可能被一帧时长（例如 1 kSa/s 时 640 ms）吞掉。若要求“采样点级 Holdoff”或“触发后立即停采”，需要第二阶段改用环形 DMA，见 §3.1 和 §13。
5. **推荐按 MVP 实施**：预计 5–6 个开发日；分 M1 核心状态机、M2 菜单/显示、M3 验收与加固三个里程碑。验收以“单次只更新一帧、NORMAL 未触发保持、预触发位置正确、Holdoff 生效、旧功能不回归”为准。

### 0.1 实施结果与差异（v1.1，2026-12-03）

- **状态**：软件 MVP 已实现，5 个文件已落盘；`cmake --build build/Debug` 0 错误、0 警告；**未上板实测**。
- **改动文件**：`User/App/Inc/ScopeMenu.h`、`User/App/Src/App_Scope.c`、`User/App/Src/ScopeMenu.c`、
  `User/View/Inc/ScopeView.h`、`User/View/Src/WaveView.c`；未改 `Core/`、`Drivers/`、`.ioc` 或根 `CMakeLists.txt`。
- **资源**：FLASH 73 084 B（6.97 %，text 72 928 + data 156），RAM 59 704 B（45.55 %，bss 59 548 + data 156），
  CCMRAM 0；比 F2 前 70 092 B / 59 688 B 增加 **+2 992 B / +16 B**，在 +3 KB / +512 B 预算内。
- **模式**：AUTO / NORMAL / SINGLE 已实现；SINGLE 抓到一帧后 `running=0`、`single_done=1`，主界面 KEY4 重武装；
  NORMAL 未命中不发布、保持上一帧；AUTO 保留自动电平与自由滚动；Edge=OFF 三模式自由运行且 SINGLE 不停。
- **预触发**：P=0/80/160 点，`Q=320−P`，搜索 `k∈[max(P,1), 639−Q]`，重采样第 P 列为触发点；默认 50%。
- **Holdoff**：0/20/50/100/200/500 ms，1 ms tick、帧级量化，最快档实际约 20 ms；慢时基会被帧长吞掉。
- **菜单**：从 v1.0 基线 7 行扩为 **10 行、6 行可见、滚动页码**；新增 `Trig mode`、`Trig pre`、`Holdoff` 三行。
- **界面**：新增 `trig_x` 发布字段与绿色触发位置标记；左上角固定 74×10 角标，10 种状态；
  角标改为先清底再写字、**不置 `s_valid=0`**，避免每帧整片重画。
- **未做/第二阶段**：没有边采边判、没有环形 DMA、没有加大缓冲；单次触发最多晚一帧，Holdoff 不能做到采样点级。
- **验收状态**：只完成 ARM 构建与静态审查；§14 的 AC1–AC15 中，硬件相关项（尤其单次停采、预触发位置、
  Holdoff 间隔、长跑）仍需上板逐条勾。

---

## 1. 目标、功能与场景

### 1.1 要解决的问题

F2 之前，固件的触发是“每帧 640 点采完后，在整段里找第一个满足电平/迟滞/边沿的穿越点”，然后固定以第 160 点作为触发点重采样出 320 点显示。它已经具备：

- 上升/下降沿、触发电平、迟滞（1/20 格，最小 1 mV）；
- 固定 50% 预触发（160 点预、160 点后）；
- 未触发时 AUTO 自由运行 + 自动电平回退；
- 触发源可选 CH1/CH2。

但它**没有**（F2 已补齐，见 §0.1）：

- SINGLE：单次捕获后停住，不再被后续触发覆盖；
- NORMAL：没有有效触发时保持上一帧，而不是自由滚动；
- 可调预触发比例：始终 50%，不能看“触发点左侧更多/更少”；
- Holdoff：不能抑制振铃/ burst 造成的连续重触发；
- 明确的模式/状态提示：用户分不清“正在等触发”“已触发”“已停止”。

### 1.2 F2 的目标

F2 要交付一套**用户可感知、可验证、可回退**的触发控制：

1. 三种触发模式：`AUTO`、`NORMAL`、`SINGLE`。
2. 预触发比例：`0%`、`25%`、`50%`，对应 0/80/160 个预触发采样点。
3. Holdoff：`0 / 20 / 50 / 100 / 200 / 500 ms`，用于抑制重复触发。
4. 单次触发后自动停止采集并保持画面；再次按 KEY4 重新武装。
5. 波形区显示触发模式与当前状态角标，并显示触发位置标记。
6. 不改变现有采样率、垂直档位、测量、FFT、标定、菜单基本操作方式。

### 1.3 适用场景

| 场景 | 推荐模式 | F2 提供的能力 |
|---|---|---|
| 观察连续周期信号 | AUTO | 与现在一致；无触发时自由运行 |
| 捕获一次按键抖动、上电毛刺、单脉冲 | SINGLE | 只接受第一次触发，随后冻结，便于读数/拍照 |
| 观察偶发脉冲但不想每次手动重开 | NORMAL | 有触发才更新，无触发保持上一帧 |
| 看触发点之前的波形 | NORMAL/SINGLE + 预触发 25/50% | 显示触发点左侧 80/160 点 |
| 触发点必须在屏幕最左侧 | NORMAL/SINGLE + 预触发 0% | 触发点对齐 x=0，右侧 320 点全是触发后数据 |
| 振铃导致一帧内/连续帧重复触发 | AUTO/NORMAL + Holdoff | 在设定时间内忽略后续触发 |
| 低频信号（1 kSa/s） | AUTO/NORMAL | 保留现有 640 ms/帧能力；注意 Holdoff 量化 |

### 1.4 输入与输出

**输入**

- 模拟输入：CH1、CH2（现有前端，量程/标定不变）。
- 触发设置：模式、源（CH1/CH2）、边沿（OFF/RISE/FALL）、电平（mV）、迟滞（内部固定 1/20 格，最小 1 mV）。
- 预触发比例：0/25/50%。
- Holdoff：0/20/50/100/200/500 ms。
- 运行控制：KEY4（主界面 RUN/HOLD；SINGLE 完成后重新武装）。
- 采样率/时基：现有 `k_tdiv_us` 与 `App_Timebase()`，F2 不改。

**输出**

- 每帧 320 点、已按触发时刻对齐的 CH1/CH2 mV 波形（单次/常规未触发时不发布新帧，画面保持上一帧）。
- 当前帧的触发状态：OFF / LOCKED / MISSING。
- 当前帧的触发位置 `trig_x`（0..319；未锁定时无效）。
- 状态角标：AUTO FREE、NORMAL WAIT、SINGLE ARMED、SINGLE DONE、HOLDOFF、ACQ ERROR 等。
- 两侧条带与参数栏：沿用现有 `StatusBar`、`ParamBar`，只把 `running` 和角标语义对齐。

**明确不做**

- 不把数据写到 SD 卡、U 盘、串口或上位机（F1/F3 的范围）。
- 不做协议解码、数字通道、外触发（F5 的范围）。
- 不做采样点级触发停采、触发延迟（Trigger Delay）、双时基、数学通道。
- 不改前端模拟带宽、量程、标定算法。
- 不改 `.ioc`，不重新生成 CubeMX 代码。

### 1.5 预期结果（用户视角）

- 按 KEY4 后，AUTO 仍然像现在一样自由运行/自动找电平；用户不配置也能看到波形。
- 切到 NORMAL 后，没有触发时画面保持，角标显示 `NORMAL WAIT`；一旦满足电平/边沿，画面更新一次并显示 `NORMAL TRIG`，随后继续等待下一次。
- 切到 SINGLE 并按 KEY4 后，角标 `SINGLE ARMED`；第一次满足触发时画面更新一次并立即停住，角标 `SINGLE DONE`，状态栏变 HOLD；再按 KEY4 重新武装。
- 预触发 0/25/50% 改变触发点在屏幕上的水平位置（x=0/80/160），触发点左侧保留相应数量的“触发前”数据。
- Holdoff 调到 100 ms 后，连续振铃不会每帧都刷新触发；触发更新间隔明显拉长。

---

## 2. 现状与约束（方案依据）

### 2.1 采集链路

- ADC1/ADC2 双 ADC 同步，DMA2_Stream0 普通模式，一帧 `APP_CAP_RAW = 640` 个 32 位字；低 16 位 ADC1、高 16 位 ADC2。
- 采样率由 TIM2 TRGO 决定，`ADC_Drv_SetSampleRate()` 的实际速率为 `1 MHz / (ARR + 1)`，范围 1 kSa/s–1 MSa/s。
- `ADC_Drv_CaptureStart()` 启动一帧，`ADC_Drv_CaptureWait()` 等待完成，`ADC_Drv_CaptureStop()` 停 TIM2/ADC 并记录 NDTR；DMA 普通模式，采满即停。
- 采集任务与 LCD 刷屏通过 `s_bus_lock` 串行化，避免 SPI 电流尖峰耦合进采样窗口。

### 2.2 当前帧处理

当前 `App_Scope_AcqStep()` 的路径：

1. 取 `sps`；
2. 持 `s_bus_lock`；
3. `App_Capture()`：启动 640 点 DMA、等待、停止、全部转 mV；
4. 若触发边沿非 OFF：`Trigger_Find()` 在 640 点里找第一个穿越；
5. 找不到时，AUTO 电平回退到整段 min/max 中点再找一次；
6. 找到则用 `App_ResampleWindow()` 以 index/frac 把两路就地重采样为 320 点，触发点固定落在第 160 点；找不到则取整段中间 320 点自由显示；
7. 释放总线锁，`Measure_Analyze()` 测 320 点，`App_PublishFrame()` 发布；
8. 无论是否触发都发布一帧。

### 2.3 触发算法

`User/Algorithm/Src/Trigger.c` 的 `Trigger_Find()`：

- 参数 `pre_samples`、`post_samples`；
- 搜索范围 `first = (pre >= 1) ? pre : 1`，`last = count - 1 - post`；
- 上升沿：`mv[k] <= level - hyst && mv[k+1] >= level + hyst`；下降沿相反；
- 返回第一个满足条件的 `index` 与 `frac_q16`，index 表示穿越在 `index` 与 `index+1` 之间。

因此**算法本身已经支持运行时改变 pre/post**，F2 主要改调用方；但必须满足：

- `pre + post = 320`（显示窗口 320 点）；
- `pre + post < 640`（原始缓冲 640 点）；
- 锁定后源窗口满足 `index - pre >= 0`、`index - pre + 320 <= 639`。

### 2.4 RTOS 与 UI 时序

- 采集任务优先级 `tskIDLE_PRIORITY + 4`，周期 20 ms，栈 1 KB；
- UI 任务优先级 `+3`，周期 10 ms，栈 2.5 KB；
- 监视任务 `+1`，周期 500 ms；
- `configTICK_RATE_HZ = 1000`（1 ms/tick）；
- 采集帧后若 `App_Scope_AcqStep() != 0` 会 `vTaskDelay(1)`，让 UI 抢 `s_bus_lock`；然后 `vTaskDelayUntil` 20 ms。

**含义**：F2 的 Holdoff 最小分辨率是 1 ms，但实际触发判定每帧一次，所以**有效分辨率由帧周期决定**，不是由 tick 决定。快速档位（≥40 kSa/s）帧周期约 20 ms；慢速档位（1 kSa/s）一帧 640 ms。

### 2.5 现有 UI 与资源

- F2 前菜单 7 行，弹窗 220×170，行高 20，首行 y=56；F2 实施为 **10 行、6 行可见、滚动页码**。
- 波形区 y=22..211，高 190；状态栏 22 px，参数栏 28 px。
- `WaveView` 以“脏行 + 行指纹”增量刷新；弹窗/提示会置 `s_valid=0` 触发下一帧整片重画。
- F2 前 `WaveView_DrawBadge()` 会置 `s_valid=0`，当时未被调用；F2 已改为固定 74×10 区域、
  先清底色再写字、不置 `s_valid=0`，并接入 10 种状态角标。
- F2 前构建基线：FLASH 70 092 B、RAM 59 688 B；F2 预算：FLASH +≤3 KB、RAM +≤512 B、栈不增加。
  实际：FLASH 73 084 B（+2 992 B）、RAM 59 704 B（+16 B）、栈不变，见 §0.1。

### 2.6 关键约束

1. **不能假设有环形缓冲**。F2 MVP 必须基于 640 点普通模式 DMA。
2. **不能在采集中途安全停 DMA 到“刚好触发点”**。普通模式要等 640 点采完；触发索引只有采完后才知道。
3. **UI 与采集共享总线锁**，任何新增绘制/等待都不能长时间持有 `s_bus_lock`。
4. **跨任务字段必须单写者/原子访问**。现有 `s_st.running` 由 UI 写；F2 单次触发需要采集任务把运行状态置 0，必须定义清楚并用短临界区保护状态迁移。
5. **不能改 `.ioc`/CubeMX 生成区**。所有改动限制在 `User/` 下。
6. **不能引入浮点 printf、动态内存或大数组**。

---

## 3. 方案选择与关键决策

### 3.1 D1：保留帧式采集，不改为连续环形 DMA（MVP）

**选择**：保留 `ADC_Drv_CaptureStart/Wait/Stop` 的 640 点单帧流程；触发判定仍在整帧采完后进行。

**理由**：

- 当前 ADC 驱动、总线锁、超时、错误处理都围绕单帧设计；改环形 DMA 需要重写驱动状态机、缓冲管理、半满/全满中断、与 UI 的互斥策略，风险和工期都显著上升。
- 现有 50% 预触发已经能显示触发点前 160 点；F2 的核心用户价值（单次、常规、0/25% 预触发、Holdoff）不要求采样点级停采。
- 640 点缓冲已经存在，F2 不需要增加大数组；RAM/栈预算安全。
- 失败可回退：所有新增行为由模式/预触发/Holdoff 默认值控制，默认 AUTO/50%/0 与现状一致。

**代价**：

- 单次触发后要等整帧采完才冻结；真实触发点到冻结时刻最多差 `(640 - index)/sps`，50% 预触发时最坏约 `480/sps`。
- Holdoff 只能按帧粒度生效；慢时基下配置值可能小于帧周期。
- 不能做到“触发后立即停止 DMA，只保留刚好 320 点”。

**与 Roadmap 的偏差**：Roadmap 写的是“从整帧采完再处理改为边采边判触发”。本方案在 MVP 中**不实现边采边判**，而是保留采后判定，并用状态机实现用户可见的单次/常规/Holdoff。要在方案评审时明确接受这一点；若不可接受，走 §3.1.1 的第二阶段。

#### 3.1.1 第二阶段（可选，不列入 F2 MVP）

若后续要求：

- 触发后立即停采；
- 采样点级 Holdoff；
- 预触发比例可连续调（如 10% 步进）；
- 捕获窗口不固定 640 点；

则升级为环形 DMA + 双缓冲/半满中断 + 实时触发搜索。需要：

- ADC 驱动增加 circular 模式、半满/全满回调、写指针/采样计数；
- 触发搜索按块进行，维护“触发前历史窗口”；
- 采集与 UI 的锁策略重做（不能在 UI 刷屏时丢采样，或明确允许丢）；
- RAM 增加至少 2×1024 点原始缓冲 + mV 历史，预算重新评估。

该阶段工期至少再 3–5 天，且风险显著高于 MVP；本文只在风险/后续项中保留，不展开实现。

### 3.2 D2：预触发映射与窗口不变量

保留 640 点原始缓冲、320 点显示窗口。预触发比例与采样点映射：

| 预触发比例 | `pre_samples` | `post_samples` | 触发点显示位置 x | 说明 |
|---:|---:|---:|---:|---|
| 0% | 0 | 320 | 0 | 触发点在最左；右侧 320 点全是触发后 |
| 25% | 80 | 240 | 80 | 左侧 80 点预触发 |
| 50% | 160 | 160 | 160 | 与当前行为一致 |

不变量：

- `pre + post = 320`；
- `Trigger_Find()` 的 `last = 639 - post = 319 + pre`；
- 锁定后输出第 i 点源下标 `a = index - pre + i`，最后一点 `a+1 = index - pre + 320 <= 639`，与 `last` 等价；
- 预触发 0% 时 `first = 1`（算法要求），因此触发点最早只能落在源 index=1；显示第 0 点由 index=1/2 插值得到，语义上仍是“触发时刻”。

### 3.3 D3：三种模式的语义

| 模式 | 有有效触发 | 无有效触发 | 显示行为 | 运行状态 |
|---|---|---|---|---|
| AUTO | 发布锁定帧 | 发布自由运行帧 | 无触发也持续滚动；Holdoff 期间保持上一帧 | 保持 RUN |
| NORMAL | 发布锁定帧 | 不发布新帧 | 保持上一帧；首次无帧则空白 | 保持 RUN（等待） |
| SINGLE | 发布锁定帧后停止 | 不发布新帧 | 保持上一帧/空白，等待 | 触发后 `running=0`，HOLD |

补充规则：

- **触发边沿 = OFF**：触发功能关闭，三种模式都退化为 AUTO 自由运行；不因 SINGLE 停采。角标显示 `TRIG OFF`。这是为了避免“关了触发后 SINGLE 永远黑屏”。
- **触发源**：沿用现有 `trig_src`（CH1/CH2），与 `measure_ch` 的联动保持现状（菜单 KEY1 切换当前通道时同步触发源）。F2 不新增独立触发源选择逻辑。
- **AUTO 的自动电平**：只在 AUTO 模式保留现有 `App_AutoLevel()` 回退；NORMAL/SINGLE **严格按用户设定的电平**，不再偷偷改电平。原因：单次触发必须可预测，自动改电平会让“为什么它触发了”不可解释。代价：默认 0 mV 对单极性信号可能不触发，用户需调电平或按 AUTO 的 Auto set。此行为变化必须在文档/角标中提示。
- **AUTO 的“无触发”定义**：边沿非 OFF、未找到满足条件的穿越，或找到但 Holdoff 未到期。前者自由运行；后者保持上一帧（Holdoff 的目的是抑制刷新，不能在 Holdoff 期间继续自由滚动，否则用户看不出效果）。

### 3.4 D4：Holdoff 语义与量化

**选择**：Holdoff 是“上一次被接受的触发被发布之后，至少等待 H ms，才接受下一次触发”的**接受门限**，不是重新启动采集的延时。

- 时基：`xTaskGetTickCount()`，1 ms/tick；用有符号差值判断回绕。
- 值：0/20/50/100/200/500 ms，默认 0。
- 计时起点：触发被**接受并发布**的那一帧的检测完成时刻（不是真实触发时刻）。
- 生效方式：每帧仍然采集 640 点并搜索触发；若找到触发但 `now < holdoff_until`，丢弃该触发：
  - AUTO：不发布自由运行帧，保持上一帧；
  - NORMAL：不发布，保持上一帧；
  - SINGLE：不会进入此分支（首次触发即停止）。
- 到期后：下一次找到的触发才被接受；如果一直找不到，AUTO 在到期后恢复自由运行，NORMAL 继续等待。
- 修改 Holdoff 值时清空 `holdoff_until`，新值从下一次触发开始生效。

**量化说明**：

- 快速档位：帧周期约 20 ms，最小有效 Holdoff 约 20 ms；配置 20 ms 实际可能是 20–40 ms（取决于帧边界）。
- 慢速档位：帧周期 = 640/sps（如 1 kSa/s 时 640 ms）。若 H < 帧周期，下一帧到来时 Holdoff 早已到期，**配置不产生额外效果**；这是“按帧判定”的必然结果，不是 bug。
- 验收时必须按“检测时刻”测量间隔，允许 +1 帧的量化误差；不能按“真实触发时刻”要求 ±1 ms。

### 3.5 D5：单次触发的停止与重新武装

- SINGLE 模式按 KEY4 启动：`running=1`，`single_done=0`，`holdoff_until=0`，phase=ARMED。
- 第一次被接受的触发：发布锁定帧，然后：
  - `running=0`；
  - `single_done=1`；
  - phase=DONE；
  - 不再启动新的 DMA。
- 再按 KEY4：从 HOLD 启动，清 `single_done`，重新 ARM；不会自动重触发。
- 手动在 SINGLE 等待期间按 KEY4：停止（HOLD），下次按 KEY4 重新 ARM。
- SINGLE 完成后切换模式（菜单）不会自动启动；仍保持 HOLD，需 KEY4。这样“单次冻结”不会被菜单操作意外解除。

### 3.6 D6：不新增源文件，不改构建

- 状态机、捕获、发布都在 `App_Scope.c` 内，用 static 函数分层；不新增 `.c`。
- 菜单只在 `ScopeMenu.c/.h` 扩展；视图只在 `WaveView.c` + `ScopeView.h` 扩展。
- 根 `CMakeLists.txt` 已用 `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` 收集 `User/` 下源文件和头文件目录；即使后续决定拆文件，也不需要手改 CMake。
- 不改 `.ioc`、`Core/`、`Drivers/`、`cmake/stm32cubemx/`。

### 3.7 D7：默认值保持兼容

| 设置 | 默认值 | 与现状关系 |
|---|---|---|
| 触发模式 | AUTO | 现状等价 |
| 预触发 | 50%（160 点） | 现状固定 50% |
| Holdoff | 0 ms | 现状无 Holdoff |
| 触发边沿 | RISE | 现状 |
| 触发源 | CH1 | 现状 |
| 触发电平 | 0 mV | 现状 |
| 上电运行 | HOLD | 现状 |

唯一的默认行为差异是：NORMAL/SINGLE 下不再自动改电平；但默认模式是 AUTO，所以开箱行为不变。

---

## 4. 功能规格

### 4.1 触发模式

| 编号 | 模式 | 菜单显示 | 角标（无触发） | 角标（有触发） | 关键行为 |
|---|---|---|---|---|---|
| M0 | AUTO | `AUTO` | `AUTO FREE` | `AUTO TRIG` | 无触发自由运行；有触发锁定；Holdoff 期间保持 |
| M1 | NORMAL | `NORMAL` | `NORMAL WAIT` | `NORMAL TRIG` | 无触发保持；有触发更新 |
| M2 | SINGLE | `SINGLE` | `SINGLE ARMED` | `SINGLE DONE` | 第一次触发后停止 |

模式切换：

- 菜单 `Trig mode` 行，编码器 2 循环 AUTO→NORMAL→SINGLE→AUTO。
- 切换时调用 `App_TriggerRearm()`：清 `single_done`、`holdoff_until`；若 `running=1` 则 phase=ARMED，否则 phase=HOLD。
- 切换不会自动把 `running` 从 0 改 1；HOLD 状态需要 KEY4 启动。
- 从 SINGLE 切走时，若之前已 DONE（running=0），保持 HOLD；若仍在等待（running=1），切到 AUTO/NORMAL 后下一帧按新模式处理。

### 4.2 预触发

| 编号 | 百分比 | pre | post | 触发点 x | 适用 |
|---|---|---|---:|---:|---|
| P0 | 0% | 0 | 320 | 0 | 只看触发后 |
| P1 | 25% | 80 | 240 | 80 | 兼顾前后 |
| P2 | 50% | 160 | 160 | 160 | 默认，与现状一致 |

- 菜单 `Pre-trig` 行循环 P0→P1→P2→P0。
- 修改后下一帧生效；SINGLE DONE 状态下不会改变已冻结帧，重新 ARM 后使用新值。
- 未锁定/触发关闭时，显示窗口仍取整段中间 320 点（源起点 160），触发位置标记不画；这与现有自由运行窗口一致。
- 触发点标记 x = `pre`（锁定帧）；无触发时无效。
- 测量/FFT 仍对 320 点显示窗做，不额外扩大窗口；因此预触发比例会改变测量窗的相位组成，测试时必须覆盖 0/25/50%。

### 4.3 Holdoff

| 编号 | 值 | 说明 |
|---|---:|---|
| H0 | 0 ms | 关闭 |
| H1 | 20 ms | 快速档最小有效档 |
| H2 | 50 ms | |
| H3 | 100 ms | 常用抑制振铃 |
| H4 | 200 ms | |
| H5 | 500 ms | 慢速/长抑制 |

- 菜单 `Holdoff` 行循环 H0→H1→…→H5→H0。
- 显示 `OFF` 或 `20ms`/`50ms`/…；0 显示 `OFF` 更直观。
- 只影响“是否接受下一次触发”，不影响采集/显示的自由运行逻辑（AUTO 在 Holdoff 到期后恢复自由运行）。
- 修改时清空 `holdoff_until`；下一次触发按新值计时。
- 计时用 tick，不用采样计数；原因是帧式采集没有全局采样时间戳，且 Holdoff 的需求是“至少等多久”，tick 足够。

### 4.4 触发关闭（Edge = OFF）

- 三种模式都自由运行，每帧发布未锁定帧，`trig_state = OFF`。
- 不画触发位置标记；触发电平线也不画（现有 `App_DrawWave` 对 OFF 的处理）。
- SINGLE 不因 OFF 停采；角标 `TRIG OFF`。
- 从 OFF 切回 RISE/FALL：下一帧恢复触发判定；若当前 SINGLE 且 running=1，继续等待。

### 4.5 单次触发的用户流程

1. 主界面按 KEY2 进菜单，`Trig mode` 调到 `SINGLE`；
2. KEY2 退出菜单；
3. 按 KEY4：`running=1`，角标 `SINGLE ARMED`；
4. 信号满足触发：画面更新一次，`running=0`，角标 `SINGLE DONE`，状态栏 HOLD；
5. 读数/截图/记录；
6. 再按 KEY4：重新 ARM，等待下一次触发。

异常路径：

- 一直不触发：保持 `SINGLE ARMED`，按 KEY4 可取消（HOLD），再按可重新 ARM。
- 采集中断/超时：角标 `ACQ ERROR`，保持上一帧，不误发布；下一帧自动重试。
- 菜单打开期间触发：采集任务仍运行，单次可能完成并停止；菜单关闭后看到 `SINGLE DONE`。这是可接受行为，测试需覆盖。

### 4.6 UI 交互规格

| 操作 | 主界面 | 菜单内 |
|---|---|---|
| KEY1 | 切换当前通道，并同步触发源（现状） | 切换当前通道，并同步触发源（现状） |
| KEY2 | 进菜单 | 退出菜单；`WaveView_Invalidate()` |
| KEY3 | 显示模式循环（现状） | 不处理（现状） |
| KEY4 | RUN/HOLD；SINGLE 时重新 ARM | AUTO 行执行自动设置；CAL 行启动标定（现状） |
| 编码器 1 | 当前通道 V/div（现状） | 上下选行（10 行循环） |
| 编码器 2 | Time/div（现状） | 修改当前行值 |

菜单新增行不改变现有按键语义；不新增物理按键。

### 4.7 边界与异常

| 情况 | 行为 |
|---|---|
| 触发边沿 OFF | 三模式自由运行，不画触发标记，不因 SINGLE 停采 |
| 触发源 CH1/CH2 切换 | 下一帧生效；电平限制按新通道的 V/div 重新夹紧 |
| 触发电平超出屏幕 ±5 格 | 现有 `App_ClampLevel()` 继续限制 |
| 信号为直流/无穿越 | AUTO 自由运行；NORMAL 保持等待；SINGLE 保持 ARMED |
| 信号有噪声 | 迟滞 1/20 格、最小 1 mV；必要时用 Holdoff 抑制重复 |
| 采集超时/OVR | 不发布新帧，phase=ERROR，角标 `ACQ ERROR`；下一帧重试 |
| 慢时基（1 kSa/s） | 一帧 640 ms；UI 每 10 ms 仍可响应按键；Holdoff 量化到帧 |
| 菜单打开时采集继续 | 允许；单次可能完成；退出菜单后重画并显示状态 |
| KEY4 与单次停止竞争 | `App_ToggleRun()` 与采集任务的停止迁移用短临界区，保证不出现“running=1 但 single_done=1 永久卡死” |
| 帧内触发索引越界 | `Trigger_Find`/`App_ResampleWindow` 的边界条件已在 §3.2 证明；仍建议加 `configASSERT`/运行时钳位 |

---

## 5. 模块划分与职责

### 5.1 模块表

| 模块 | 文件 | 职责 | F2 改动 |
|---|---|---|---|
| 触发算法 | `User/Algorithm/Src/Trigger.c`、`Inc/Trigger.h` | 电平/迟滞/边沿搜索，返回 index/frac | 不改；验证 pre=0/80/160 |
| 采集驱动 | `User/BSP/Src/ADC_Drv.c`、`Inc/ADC_Drv.h` | 单帧 DMA、超时、错误 | 不改 |
| 采集编排 | `User/App/Src/App_Scope.c` | 捕获、mV 换算、触发调用、重采样、测量、发布 | 主要改动 |
| 触发策略/状态机 | `User/App/Src/App_Scope.c`（static） | 模式、phase、Holdoff、单次停止/重武装 | 新增 |
| 设置菜单 | `User/App/Inc/ScopeMenu.h`、`User/App/Src/ScopeMenu.c` | 10 行菜单、6 行滚动、新增行 | 扩展 |
| 视图 | `User/View/Inc/ScopeView.h`、`User/View/Src/WaveView.c` | 触发位置标记、模式角标 | 扩展 |
| RTOS | `User/App/Src/App_Rtos.c` | 任务优先级/周期/栈 | 不改；仅测栈高水位 |
| 构建 | 根 `CMakeLists.txt` | 自动收集 User/ | 不改 |

### 5.2 分层调用关系

```
UI 任务
  App_Scope_UiStep()
    -> App_HandleMain() / App_HandleMenu()
    -> App_PullFrame()
    -> App_UiDrawFrame()
         -> App_DrawWave() -> WaveView_DrawTrace()
                          -> WaveView_DrawTriggerPos()
                          -> WaveView_DrawBadge()
         -> App_DrawBars()
         -> App_DrawMenu() -> ScopeMenu_Draw()

采集任务
  App_Scope_AcqStep()
    -> App_Capture() -> ADC_Drv_CaptureStart/Wait/Stop
                     -> Trigger_Find()
                     -> App_ResampleWindow()
    -> App_TriggerPolicyStep()
    -> Measure_Analyze()
    -> App_PublishFrame() -> s_frame
```

> 说明：`App_TriggerPolicyStep()` 是逻辑名，落地时为 static 函数；不要求新增文件。

### 5.3 文件级改动清单

| 文件 | 改动 | 风险 |
|---|---|---|
| `User/App/Inc/ScopeMenu.h` | `SCOPE_MENU_ROWS=10`；新增 `SCOPE_MENU_VISIBLE_ROWS=6`；重排 ROW_*；`ScopeMenu_Info` 加 `trig_mode`、`trig_pre`、`holdoff_ms` | 旧 ROW 索引引用全部要更新，漏改会导致错行 |
| `User/App/Src/ScopeMenu.c` | 滚动窗口（first/top row）、新增 3 行绘制/格式化、标题页码 | 行高/底部提示重叠；10 行直接画会超出弹窗 |
| `User/App/Src/App_Scope.c` | 常量/枚举/状态字段；`App_TriggerConfig` 加 pre；`App_ResampleWindow` 加 pre；`App_Capture` 输出 trig_x；新增策略/重武装/切换运行；`App_PublishFrame`/Pull 加 trig_x；`App_DrawWave` 加角标/标记；`App_DrawMenu` 填新字段；`App_HandleMenu` 新行；`App_HandleMain` KEY4；`App_Scope_Init` 默认值；`App_Scope_AcqStep`/UiStep 状态机与相位重绘 | 主改动文件；跨任务竞争、默认行为回归 |
| `User/View/Inc/ScopeView.h` | `WaveView_Data` 加 `trig_x`/`trig_x_valid`；新增 `WaveView_DrawTriggerPos()` 声明 | 结构体加字段影响所有初始化点；必须 memset/赋值 |
| `User/View/Src/WaveView.c` | 标记绘制/清除；`WaveView_DrawBadge()` 改为固定区域自清理，不置 `s_valid=0` | 角标覆盖波形；每帧绘制带宽 |
| `README.md` / `PROJECT_SPEC.md` / `TROUBLESHOOTING.md` | 触发模式、预触发、Holdoff 的操作与限制 | 文档与实现不一致会误导验收 |
| `HARDWARE_FEATURE_ROADMAP.md` | 可选：把 F2 状态从“建议”改为“已实施/实施中” | 非功能必需 |

**不改**：`Core/`、`Drivers/`、`.ioc`、`cmake/stm32cubemx/`、`ADC_Drv.c`、`Trigger.c`、`Measure.c`、`Fft.c`。

---

## 6. 数据结构与接口定义

### 6.1 `App_State` 新增字段

| 字段 | 类型 | 取值 | 写者 | 读者 | 说明 |
|---|---|---|---|---|---|
| `trig_mode` | `uint8_t` | 0/1/2 = AUTO/NORMAL/SINGLE | UI（菜单） | 采集、UI | 当前模式；采集每帧取本地快照 |
| `trig_pre_idx` | `uint8_t` | 0/1/2 = 0/25/50% | UI | 采集、UI | 预触发索引 |
| `holdoff_idx` | `uint8_t` | 0..5 | UI | 采集、UI | Holdoff 档位 |
| `acq_phase` | `uint8_t` | 见 §6.4 | 采集（主要）、UI（迁移） | UI、采集 | 角标/状态机 |
| `single_done` | `uint8_t` | 0/1 | 采集、UI（重武装） | 采集、UI | 单次已完成 |
| `holdoff_until` | `uint32_t` (tick) | 0 或到期 tick | 采集、UI（清空） | 采集 | 0 表示无 Holdoff |
| `acq_error` | `uint8_t` | 0/1 | 采集 | UI | 最近一帧采集失败 |

> 编码建议：`trig_mode`、`trig_pre_idx`、`holdoff_idx` 等跨任务标量用 `volatile` 或统一访问器；不要在 UI 与采集任务同时对同一字段做“读-改-写”。

### 6.2 `Scope_Frame` 新增字段

| 字段 | 类型 | 说明 |
|---|---|---|
| `trig_x` | `uint16_t` | 锁定帧的触发点显示 x（0..319）；未锁定/无触发设为 `0xFFFF` |
| 可选 `trig_mode` | `uint8_t` | 若希望帧自带模式快照；MVP 可直接读 `s_st.trig_mode`，不强制 |

同步改动：

- `App_PublishFrame(..., uint16_t trig_x)` 写入 `s_frame.trig_x`；
- `App_PullFrame()` 增加 `s_view.trig_x = s_frame.trig_x`；
- `s_frame`/`s_view` 初始化 `memset` 后，未发布前 `trig_x=0` 但 `trig_state=OFF`，不会画标记；发布时显式赋值。

### 6.3 `ScopeMenu_Info` 新增字段

| 字段 | 类型 | 说明 |
|---|---|---|
| `trig_mode` | `uint8_t` | 0/1/2；菜单显示 AUTO/NORMAL/SINGLE |
| `trig_pre` | `uint8_t` | 0/1/2 或百分比；建议直接传 0/25/50 便于显示 |
| `holdoff_ms` | `uint16_t` | 0/20/50/100/200/500；0 显示 OFF |

### 6.4 枚举与常量

| 名称 | 值 | 说明 |
|---|---|---|
| `APP_TRIG_MODE_AUTO` | 0 | 自动 |
| `APP_TRIG_MODE_NORMAL` | 1 | 常规 |
| `APP_TRIG_MODE_SINGLE` | 2 | 单次 |
| `APP_PHASE_HOLD` | 0 | 停止/未运行 |
| `APP_PHASE_ARMED` | 1 | 运行，等待第一帧/触发 |
| `APP_PHASE_WAIT` | 2 | 运行，等触发（NORMAL/SINGLE）或 AUTO 自由运行 |
| `APP_PHASE_LOCKED` | 3 | 刚接受触发（瞬态） |
| `APP_PHASE_HOLDOFF` | 4 | 触发后 Holdoff 等待 |
| `APP_PHASE_DONE` | 5 | SINGLE 已完成/停止 |
| `APP_PHASE_ERROR` | 6 | 采集错误，保持上一帧 |

常量：

| 名称 | 值 | 说明 |
|---|---:|---|
| `APP_PRE_COUNT` | 3 | 预触发档数 |
| `k_pre_samples[3]` | {0, 80, 160} | 采样点 |
| `k_pre_pct[3]` | {0, 25, 50} | 显示百分比 |
| `APP_HOLDOFF_COUNT` | 6 | Holdoff 档数 |
| `k_holdoff_ms[6]` | {0, 20, 50, 100, 200, 500} | ms |
| `APP_TRIG_X_INVALID` | 0xFFFF | 无标记 |

> `APP_CAP_RAW=640`、`APP_CAP_LEN=320` 保持不变；**不要**把 `APP_TRIG_PRE/POST` 继续作为固定宏使用，改为运行时由 `k_pre_samples` 派生。

### 6.5 接口契约

以下只列签名/语义，不写实现。

| 接口 | 输入 | 输出 | 责任 |
|---|---|---|---|
| `static uint16_t App_PreSamples(void)` | 无 | 0/80/160 | 由 `trig_pre_idx` 查表并夹紧 |
| `static uint16_t App_HoldoffMs(void)` | 无 | 0/20/.../500 | 由 `holdoff_idx` 查表 |
| `static void App_TriggerConfig(Trigger_Config *cfg, uint16_t pre)` | cfg、pre | 填 level/hyst/edge/pre/post | `post = APP_CAP_LEN - pre` |
| `static void App_ResampleWindow(int32_t *buf, uint16_t index, uint16_t frac_q16, uint16_t pre)` | buf/index/frac/pre | 就地 320 点 | 输出第 i 点 = 源 `index-pre+i` 的线性插值；第 `pre` 点对齐触发 |
| `static uint8_t App_Capture(uint32_t sps, uint16_t pre, uint16_t *win_start, uint8_t *trig_state, uint16_t *trig_x)` | sps/pre | 1=采集 OK；win_start/trig_state/trig_x | 完成一帧；仅在锁定帧设置 trig_x=pre，否则 0xFFFF |
| `static void App_TriggerRearm(void)` | 无 | 清 single_done/holdoff_until，phase=ARMED/HOLD | 模式切换/启动时调用；不改 running |
| `static void App_ToggleRun(void)` | 无 | 切换 running；启动时重武装 | 短临界区；KEY4 调用 |
| `static uint8_t App_TriggerPolicyStep(uint8_t found, uint16_t trig_x, uint32_t now, uint8_t *publish_state, uint16_t *publish_x)` | found/trig_x/now | 1=发布本帧；publish_state/publish_x | 实现 §7.2 决策表；不改采集缓冲 |
| `static void App_PublishFrame(const Measure_Result meas[2], uint32_t sps, uint16_t win_start, uint8_t trig_state, uint16_t trig_x)` | 测量/参数 | 写入 s_frame | 互斥量保护；只拷贝 320 点 |
| `void WaveView_DrawTriggerPos(uint16_t x, uint8_t valid)` | x/valid | 屏幕标记 | 记录上次 x/valid，先清旧再画新；不动 `s_valid` |
| `void WaveView_DrawBadge(const char *text, uint16_t fg)` | text/fg | 角标 | 固定区域自清理，**不**置 `s_valid=0` |

### 6.6 不变量与断言

开发时在 `App_Capture`/重采样入口加断言（或运行时钳位）：

1. `pre <= APP_CAP_LEN`，`post = APP_CAP_LEN - pre >= 1`；
2. `pre + post == APP_CAP_LEN`；
3. `index >= pre` 且 `index + (APP_CAP_LEN - pre) <= APP_CAP_RAW - 1`；
4. `trig_x == pre` 当且仅当 `trig_state == LOCKED`；
5. `single_done == 1` 时 `running == 0`（SINGLE）；除非用户已重新启动；
6. `acq_phase == DONE` 时 `trig_mode == SINGLE`；
7. `holdoff_until != 0` 时 `holdoff_idx != 0`（允许为 0 表示无）。

断言在发布构建可关闭，但边界钳位必须保留，避免越界读。

---

## 7. 关键流程

### 7.1 捕获与触发搜索流程（每帧）

1. 采集任务读取 `running`；为 0 则直接返回（HOLD）。
2. 读取本帧快照：`sps`、`trig_mode`、`pre`、`edge`、`holdoff`、`trig_src`、`trig_level`。保证同一帧内不被 UI 改值。
3. 若 `trig_mode == SINGLE && single_done`：phase=DONE，返回 0，不采集。
4. 持 `s_bus_lock`：
   - `ADC_Drv_CaptureStart(s_raw, 640)`；
   - 成功则 `ADC_Drv_CaptureWait(App_CaptureTimeoutMs(sps))`；
   - 无条件 `ADC_Drv_CaptureStop()`；
   - 释放锁。
5. 若采集失败（Start/Wait 非 OK）：`acq_error=1`，phase=ERROR，保持上一帧，返回 0；不要用旧缓冲发布“假新帧”。
6. 将 640 点全部转成 `s_mv1/s_mv2`（与现状一致）。
7. 若 `edge == OFF`：`state=OFF`，`win_start=160`，`trig_x=INVALID`；跳到第 11 步（自由运行发布由策略决定）。
8. 若 `edge != OFF`：
   - `App_TriggerConfig(&cfg, pre)`；
   - 选触发通道，`Trigger_Find(ch, 640, &cfg)`；
   - 若 `index < 0` 且 `trig_mode == AUTO`：调用 `App_AutoLevel()`，若新电平不同则改 `cfg.level_mv` 再找一次；成功时把 `s_st.trig_level_mv` 写回（仅 AUTO）；
   - NORMAL/SINGLE **不**调用 `App_AutoLevel()`。
9. 若找到：
   - 校验 `index >= pre` 且 `index - pre + 320 <= 639`；不满足则按“未找到”处理并置错误标记（理论上不应发生）；
   - 对两路执行 `App_ResampleWindow(..., pre)`；
   - `win_start=0`，`state=LOCKED`，`trig_x=pre`。
10. 若未找到：`win_start=160`，`state=MISSING`，`trig_x=INVALID`。
11. 返回 1（采集正常），把 `win_start/state/trig_x` 交给策略层；**是否发布由策略决定**。

### 7.2 策略决策表（每帧）

输入：`mode`、`edge`、`found`（state==LOCKED）、`holdoff_active`（now < holdoff_until）、`single_done`。

| 模式 | Edge | found | holdoff_active | 动作 | 发布状态 |
|---|---|---|---|---|---|
| AUTO | OFF | — | — | 发布自由运行 | OFF |
| AUTO | RISE/FALL | 否 | 否 | 发布自由运行 | MISSING |
| AUTO | RISE/FALL | 否 | 是 | 保持，不发布 | — |
| AUTO | RISE/FALL | 是 | 否 | 接受，发布锁定 | LOCKED |
| AUTO | RISE/FALL | 是 | 是 | 丢弃触发，保持 | — |
| NORMAL | OFF | — | — | 发布自由运行 | OFF |
| NORMAL | RISE/FALL | 否 | 任意 | 保持，不发布 | — |
| NORMAL | RISE/FALL | 是 | 否 | 接受，发布锁定 | LOCKED |
| NORMAL | RISE/FALL | 是 | 是 | 丢弃触发，保持 | — |
| SINGLE | OFF | — | — | 发布自由运行（不停止） | OFF |
| SINGLE | RISE/FALL | 否 | 任意 | 保持，不发布 | — |
| SINGLE | RISE/FALL | 是 | 否 | 接受，发布锁定，然后停止 | LOCKED |

发布后的状态迁移：

- 接受触发：
  - 若 `mode == SINGLE`：`running=0`、`single_done=1`、phase=DONE；**不再**设置 holdoff。
  - 否则：`holdoff_until = now + holdoff_ms`；phase = `holdoff_ms > 0 ? HOLDOFF : WAIT`；AUTO 下一帧若仍无触发则恢复自由运行。
- 未接受：
  - AUTO：若 holdoff 到期且无触发，发布自由运行，phase=WAIT；
  - NORMAL/SINGLE：phase = `holdoff_active ? HOLDOFF : WAIT`；不发布。
- 采集错误：phase=ERROR；不发布。

### 7.3 `App_Scope_AcqStep()` 新流程

1. 若 `running == 0`：
   - 若 `acq_phase == DONE`（SINGLE 已完成）：保持 DONE，返回 0；
   - 否则 phase=HOLD，返回 0。
2. 若 `trig_mode == SINGLE && single_done`：phase=DONE，返回 0。
3. 调用 `App_Capture(...)` 得到 `ok/win_start/state/trig_x`。
4. 若 `!ok`：phase=ERROR，返回 0。
5. 用 `win_start` 对两路做 `Measure_Analyze(320)`（与现状一样，波形/测量同窗）。
6. 调 `App_TriggerPolicyStep(found, trig_x, now, &pub_state, &pub_x)`：
   - 若返回 1：`App_PublishFrame(meas, sps, win_start, pub_state, pub_x)`；
   - 若返回 0：不发布，保持上一帧。
7. 若本帧接受了 SINGLE 触发：在临界区内设置 `running=0/single_done=1/phase=DONE`（或由策略函数完成）。
8. 返回“是否发布了新帧”（用于采集任务让出 1 tick）。未发布也返回 0 让 UI 运行；`vTaskDelayUntil` 仍保证 20 ms 节拍。

> 注意：测量必须用与发布相同的 `win_start`。NORMAL 未触发时不发布，但仍可测量（丢弃结果）或跳过测量；建议**跳过测量**以省 CPU，只有发布时才测。若跳过，需保证 HOLD 时切通道仍显示上一帧结果（它已在 s_view 中）。实现时二选一，但必须保证“发布的波形和测量同窗”。

### 7.4 单次重武装流程

`App_ToggleRun()`：

1. 进入短临界区（`taskENTER_CRITICAL`/退出）。
2. 若 `running != 0`：
   - `running=0`；
   - `single_done=0`；
   - `holdoff_until=0`；
   - phase=HOLD。
3. 否则：
   - `running=1`；
   - `single_done=0`；
   - `holdoff_until=0`；
   - phase=ARMED。
4. 退出临界区；UI 置 `redraw=1`。

采集任务在 SINGLE 接受触发时也进入短临界区写 `running=0/single_done=1/phase=DONE`；两边都只做标量赋值，不调用可能阻塞的函数。

### 7.5 UI 重绘与相位变化

当前 `App_Scope_UiStep()` 只在 `App_PullFrame()` 拿到新帧或按键输入时重画。NORMAL 等待/Holdoff 没有新帧，角标变化不会自动出现。新增：

1. 静态 `s_phase_last`（UI 任务私有）。
2. 每次 UiStep 末尾读取 `s_st.acq_phase`；若与 `s_phase_last` 不同：
   - `s_phase_last = phase`；
   - `redraw = 1`；
   - `s_draw_pending = 1`。
3. `App_DrawWave()` 在画完曲线后调用：
   - `WaveView_DrawTriggerPos(...)`；
   - `WaveView_DrawBadge(...)`。
4. 菜单打开时弹窗覆盖波形区，角标不可见；退出菜单的 `WaveView_Invalidate()` 会整片重画，角标随下一帧出现。

### 7.6 菜单滚动流程

`ScopeMenu_Draw()`：

1. 计算 `first`：
   - 若 `sel < VISIBLE`，`first=0`；
   - 否则 `first = sel - (VISIBLE - 1)`；
   - 再夹到 `0 .. ROWS - VISIBLE`（10-6=4）。
2. 标题左侧 `SETTINGS`，右侧页码 `first+1 - first+VISIBLE / ROWS`（如 `1-6/10`）。
3. 循环 `v=0..VISIBLE-1`，行号 `row=first+v`，屏幕 y 用 `MENU_ROW_Y(v)`；选中判断用 `row == sel`。
4. 每行按 `row` 的 switch 绘制；新增 3 行的文本/值见 §9.1。
5. 底部提示保留 `KEY2: back   ROT: change`。
6. 不改弹窗尺寸 220×170；6 行 ×20 = 120，首行 y=56，最后一行 y=156，底部提示 y=190，间距足够。

### 7.7 Holdoff 时间线示例

**快速档（40 kSa/s，帧周期约 20 ms，Holdoff=100 ms）**

- t=0：接受触发，发布，`holdoff_until=100`；
- t=20/40/60/80 ms：即使找到触发也丢弃；AUTO 保持上一帧；
- t=100 ms：到期；下一帧（约 t=100–120 ms）找到的触发才被接受。

**慢速档（1 kSa/s，一帧 640 ms，Holdoff=100 ms）**

- t=0：接受触发；
- 下一帧在 t=640 ms 才采完，此时 `now >= 100`，Holdoff 早已到期，**不产生额外抑制**；
- 结论：配置值小于帧周期时，实际最小间隔 = 帧周期；文档必须写明。

### 7.8 触发位置映射

`WaveView` 当前每个采样点对应 1 个 x 像素（`count=320`、`VIEW_W=320`）。因此：

- 预触发 0%：`trig_x=0`，标记在屏幕最左；
- 25%：`trig_x=80`；
- 50%：`trig_x=160`；
- 标记只画在波形区顶部约 8 px + 5 px 横线，避免与触发电平虚线混淆；
- 标记颜色建议绿色（锁定），无触发不画。

---

## 8. 状态机

### 8.1 状态定义

| 状态 | 含义 | `running` | 允许采集 | 角标 |
|---|---|---:|---:|---|
| HOLD | 手动停止/上电 | 0 | 否 | `HOLD` |
| ARMED | 已启动，等待第一帧/触发 | 1 | 是 | `... ARMED`/AUTO |
| WAIT | 等触发/自由运行中 | 1 | 是 | `... WAIT`/FREE |
| LOCKED | 刚接受触发（瞬态） | 1（SINGLE 即将 0） | 是 | `... TRIG` |
| HOLDOFF | 触发后抑制窗口 | 1 | 是（但丢弃触发） | `HOLDOFF` |
| DONE | SINGLE 已完成 | 0 | 否 | `SINGLE DONE` |
| ERROR | 采集错误 | 1 | 是（重试） | `ACQ ERROR` |

### 8.2 迁移表

| 当前 | 事件 | 条件 | 下一状态 | 动作 |
|---|---|---|---|---|
| HOLD | KEY4 | — | ARMED | `App_ToggleRun()` 启动；清 single/holdoff |
| ARMED | 采集无触发 | AUTO | WAIT | 发布自由运行 |
| ARMED | 采集无触发 | NORMAL/SINGLE | WAIT | 保持 |
| ARMED | 触发接受 | 非 SINGLE | HOLDOFF/WAIT | 发布锁定；按 holdoff 设置 |
| ARMED | 触发接受 | SINGLE | DONE | 发布锁定；running=0；single_done=1 |
| WAIT | 触发接受 | 非 SINGLE | HOLDOFF/WAIT | 发布锁定 |
| WAIT | 触发接受 | SINGLE | DONE | 同上 |
| WAIT | 采集无触发 | AUTO | WAIT | 发布自由运行 |
| WAIT | 采集无触发 | NORMAL/SINGLE | WAIT | 保持 |
| WAIT | 采集错误 | 任意 | ERROR | 不发布；下一帧重试 |
| HOLDOFF | now < until | 任意 | HOLDOFF | 丢弃触发；不发布 |
| HOLDOFF | now >= until，无触发 | AUTO | WAIT | 发布自由运行 |
| HOLDOFF | now >= until，无触发 | NORMAL | WAIT | 保持 |
| HOLDOFF | now >= until，触发接受 | 非 SINGLE | HOLDOFF/WAIT | 发布锁定；重置计时 |
| HOLDOFF | 采集错误 | 任意 | ERROR | 不发布；重试 |
| ERROR | 下一帧采集成功 | 任意 | ARMED/WAIT | 按当前模式继续 |
| ERROR | 下一帧仍失败 | 任意 | ERROR | 保持 |
| DONE | KEY4 | — | ARMED | 重新武装 |
| DONE | 切模式 | — | HOLD | 不自动启动；若 running=0 |
| ARMED/WAIT/HOLDOFF | KEY4 | — | HOLD | 手动停止；清 single/holdoff |
| 任意 | Edge=OFF | — | WAIT | 自由运行；不因 SINGLE 停止 |

### 8.3 状态机约束

- `DONE` 只能由 SINGLE 进入；
- `ERROR` 不改变 `running`；是否重试由下一帧决定；
- 任何状态在 `running=0` 时都视为 HOLD（DONE 例外，用于显示单次完成）；
- 模式切换只在 UI 任务发生；采集任务每帧读取快照，不会在一帧中途切换；
- Holdoff 计时到期不要求立即发布，等下一帧即可。

---

## 9. 菜单与交互规格

### 9.1 菜单行（10 行）

| 行号 | 宏 | 显示文本 | 值示例 | 编码器 2 | KEY4 |
|---:|---|---|---|---|---|
| 0 | `ROW_VDIV` | `V/div C1` | `500m/2.0V` | 调当前通道 V/div | — |
| 1 | `ROW_TIM` | `Time/div` | `1.00ms` | 调时基 | — |
| 2 | `ROW_TRIG_MODE` | `Trig mode` | `AUTO/NORMAL/SINGLE` | 循环模式 | 可在 SINGLE 下重新武装（可选；MVP 可只靠主界面 KEY4） |
| 3 | `ROW_TRIG_SRC` | `Trig src` | `CH1/CH2` | 切换 | — |
| 4 | `ROW_TRIG_EDGE` | `Trig edge` | `OFF/RISE/FALL` | 循环 | — |
| 5 | `ROW_TRIG_LEVEL` | `Trig level` | `+0mV` | 1/10 格步进 | — |
| 6 | `ROW_PRE` | `Pre-trig` | `0/25/50%` | 循环 | — |
| 7 | `ROW_HOLDOFF` | `Holdoff` | `OFF/20ms/...` | 循环 | — |
| 8 | `ROW_AUTO` | `Auto set` | `KEY4` | — | 现有自动设置 |
| 9 | `ROW_CAL` | `Cal` | `CH1` | — | 现有标定 |

说明：

- 旧代码的 `ROW_AUTO=5`、`ROW_CAL=6` 必须更新为 8/9；所有引用（`App_HandleMenu`、`ScopeMenu.c`）统一替换，避免错行。
- `Trig src` 与 KEY1 的联动保持现状：KEY1 切当前通道时同步 `trig_src`；用户仍可在该行单独切触发源。这是现有设计的一个“隐式联动”，F2 不扩大改动。
- `Trig mode` 行按 KEY4 重新武装是可选优化；如果保留 KEY4 给 Auto/Cal，则 SINGLE 重武装只在主界面 KEY4。建议 MVP 不做菜单内重武装，减少按键语义冲突。
- 新行值格式化复用现有 `snprintf` 风格；不要引入浮点。

### 9.2 滚动窗口

- `SCOPE_MENU_ROWS = 10`；
- `SCOPE_MENU_VISIBLE_ROWS = 6`；
- `first = clamp(sel - (VISIBLE-1), 0, ROWS-VISIBLE)`；当 `sel < VISIBLE` 时 `first=0`；
- 可见行屏幕 y 用 `MENU_ROW_Y(v) = MENU_Y + 24 + v*20`，`v=0..5`；
- 选中行仍用红底；不可见行不绘制；
- 标题右侧显示 `first+1-first+VISIBLE/ROWS`，例如 `1-6/10`、`5-10/10`；
- 编码器 1 到边界时循环（现有 `App_HandleMenu` 的 while/mod 逻辑已支持，只需改成 10）。

### 9.3 角标

固定绘制在波形区左上角 `(4, VIEW_WAVE_Y+3)`，固定矩形约 88×10：

| 条件 | 文本 | 颜色建议 |
|---|---|---|
| AUTO 自由运行 | `AUTO FREE` | 灰/白 |
| AUTO 已锁定 | `AUTO TRIG` | 绿 |
| NORMAL 等待 | `NORMAL WAIT` | 琥珀 |
| NORMAL 已锁定 | `NORMAL TRIG` | 绿 |
| NORMAL Holdoff | `NORMAL HOLD` | 琥珀 |
| SINGLE 等待 | `SINGLE ARMED` | 琥珀 |
| SINGLE 完成 | `SINGLE DONE` | 绿/灰 |
| 触发关闭 | `TRIG OFF` | 灰 |
| 采集错误 | `ACQ ERROR` | 红 |

绘制要求：

- 文本最长 12 字符（`SINGLE ARMED` = 12），6 px/字符 = 72 px；矩形 88 px 足够；
- 每次整帧绘制都先填背景再画字，避免旧文本残留；
- **不调用 `WaveView_Invalidate()`**，否则每帧整片重画，帧率会掉；
- 角标区域会盖住极少量的波形，属于可接受折中；若验收认为不可接受，改为状态栏扩展（但状态栏空间更紧）。

### 9.4 触发位置标记

- 新增 `WaveView_DrawTriggerPos(x, valid)`；
- 静态记录上次 `x/valid`；先清旧位置（顶部约 3×9 像素），再画新位置；
- 画法：1 px 垂直线（`VIEW_WAVE_Y` 到 `+8`）+ 5 px 水平短线，颜色绿；
- 不置 `s_valid=0`；不参与行指纹；不改变波形/电平线的绘制；
- 只在 `trig_state == LOCKED` 且 `trig_x < 320` 时有效；
- 预触发 0% 时 x=0，清旧区域注意不要擦到边框。

### 9.5 状态栏与菜单的关系

- 状态栏 `RUN/HOLD` 仍由 `s_st.running` 决定；SINGLE 完成后 running=0，显示 HOLD，与角标 `SINGLE DONE` 一致。
- 状态栏空间不新增字段；模式/状态全部靠角标，避免挤压 `LIMIT` 与量程字母。
- 参数栏不变；FFT 模式仍按现有逻辑，角标可显示 `FFT`（可选；不影响验收）。

---

## 10. 依赖关系

### 10.1 内部依赖

| 依赖 | 被依赖 | 说明 |
|---|---|---|
| `Trigger_Find` | `App_Capture` | 算法已支持 pre/post，只需调用方传对 |
| `ADC_Drv_CaptureStart/Wait/Stop` | `App_Capture` | 不改接口；CaptureWait 返回后必须 Stop |
| `App_TriggerConfig` | `App_Capture` | 新增 pre 参数 |
| `App_ResampleWindow` | `App_Capture` | 新增 pre 参数 |
| `Scope_Frame` | `App_PublishFrame`/`App_PullFrame` | 新增 trig_x，必须同步拷贝 |
| `ScopeMenu_Info` | `App_DrawMenu`/`ScopeMenu_Draw` | 新增字段，初始化必须 memset |
| `WaveView_Data` | `App_DrawWave`/`WaveView_DrawTrace` | 新增 trig_x/valid；所有填充点必须赋值 |
| `App_ToggleRun` | `App_HandleMain`、SINGLE 停止 | 共享 running/phase；短临界区 |
| `App_Phase` | `App_Scope_UiStep` | 相位变化触发重绘 |

### 10.2 外部依赖

- FreeRTOS tick（1 ms）：Holdoff 计时；
- HAL/ADC/DMA：不变；
- LCD/ST7789：新增少量像素绘制；
- 无新增库、无动态内存、无 `.ioc`、无 CubeMX 生成。

### 10.3 实施顺序依赖

```
S0 基线
  -> S1 数据模型/常量
    -> S2 捕获/重采样（默认 50%）
      -> S3 状态机/策略（单次/常规/Holdoff）
        -> S4 菜单
          -> S5 角标/标记
            -> S6 验收/加固/文档
```

S2 完成前不要动菜单，否则无法判断回归来自捕获还是 UI；S3 完成前不要做角标，否则状态频繁变化会干扰测试。

---

## 11. 实施步骤（可直接排期）

### S0 基线冻结与测量（0.5 天）

- 用当前固件构建一次，记录：
  - FLASH/RAM 占用；
  - 默认 1 ms/div、40 kSa/s 下 AUTO 的触发稳定性；
  - 触发锁定/未锁定的波形表现；
  - 菜单 7 行现状截图（v1.0 基线；实施后为 10 行/6 行可见）。
- 可选：临时增加 `volatile uint32_t g_f2_pub_count`（发布帧计数）、`g_f2_trig_count`（接受触发计数），仅调试用，验收后删除或保留在监视任务。
- 产出：基线记录（可写入本文附录或单独测试记录）。

**退出条件**：能复现“AUTO 自由运行 + 自动电平 + 50% 预触发”的现状；构建 0 错误/0 警告。

### S1 数据模型与常量（0.5 天）

- `ScopeMenu.h`：行数/可见行/ROW 重排/Info 字段；
- `App_Scope.c`：`App_State` 新字段、模式/phase 枚举、`k_pre_samples`、`k_holdoff_ms`、`APP_TRIG_X_INVALID`；
- `Scope_Frame` 加 `trig_x`；`App_PublishFrame`/`PullFrame` 签名同步（可先传 0xFFFF）；
- `App_Scope_Init` 默认值：AUTO、pre_idx=2、holdoff_idx=0、phase=HOLD、single_done=0；
- `App_DrawMenu` 填新字段（菜单绘制暂不改，先保证编译）。

**退出条件**（v1.0 计划）：编译 0/0；默认行为与 S0 一致。实际实施后菜单为 10 行/6 行可见，
新字段已启用；该条按 §0.1 的结果理解。

### S2 捕获/重采样改造（1 天）

- `App_PreSamples()`、`App_TriggerConfig(cfg, pre)`、`App_ResampleWindow(..., pre)`；
- `App_Capture(..., pre, ..., trig_x)`：按 §7.1 改造；默认 pre=160；
- 锁定帧 `trig_x=pre`；未锁定 `0xFFFF`；
- 先不改发布策略：仍每帧发布，验证 AUTO 与现状一致；
- 逐项回归：CH1/CH2、RISE/FALL、电平、时基 20 µs–100 ms、FFT、测量。

**退出条件**：默认 50% 下与 S0 的波形/测量一致（允许微小相位插值差异）；构建 0/0；无越界断言。

### S3 状态机与策略（1.5 天）

- 新增 `App_TriggerRearm()`、`App_ToggleRun()`、`App_TriggerPolicyStep()`；
- `App_Scope_AcqStep()` 按 §7.3 改造；
- SINGLE 停止、NORMAL 保持、AUTO 自由运行、Holdoff 门限；
- `App_Scope_UiStep()` 相位变化重绘；
- 暂时用菜单固定值/调试变量切换模式，先验证状态机，再接菜单。

**退出条件**：

- SINGLE 只发布一帧并停止；KEY4 重新武装；
- NORMAL 无触发不发布；有触发发布；
- AUTO 默认与现状一致；
- Holdoff 0/100 ms 在 40 kSa/s 下可观测差异；
- 10 分钟长跑无死锁/无栈溢出。

### S4 菜单扩展（1 天）

- `ScopeMenu.c` 滚动窗口 + 3 个新行；
- `App_DrawMenu` 填 `trig_mode/trig_pre/holdoff_ms`；
- `App_HandleMenu` 处理新行；KEY1/KEY2/KEY4 语义不变；
- 菜单 10 行循环、6 行可见、页码正确。

**退出条件**：10 行全部可选/可改；退出菜单后主界面状态正确；无越界/重叠；构建 0/0。

### S5 角标与触发标记（0.5–1 天）

- `WaveView_DrawTriggerPos()`；`WaveView_DrawBadge()` 改为固定区域自清理、不置 `s_valid=0`；
- `App_DrawWave()` 在曲线后调用两者；生成文本/颜色；
- 测量 SPI 占用/帧率，确认没有明显下降。

**退出条件**：预触发 0/25/50% 标记位置正确；角标随模式/相位变化；无整片重画导致的帧率下降（相对 S0 下降 ≤10%）。

### S6 验收、加固与文档（1 天）

- 执行 §14 全部测试；
- 长跑 30 min；栈高水位/堆余量；
- 更新 `README.md` 操作说明、`PROJECT_SPEC.md` 触发章节、`TROUBLESHOOTING.md` 常见问题；
- 可选更新 `HARDWARE_FEATURE_ROADMAP.md` 的 F2 状态；
- 代码审查：边界、竞争、默认值、错误路径。

**退出条件**：§14 验收标准全部通过；构建 0/0；资源在预算内；文档与实现一致。

---

## 12. 里程碑

| 里程碑 | 范围 | 预计 | 交付物 | 退出标准 |
|---|---|---|---|---|
| M0 基线 | S0 | 0.5 天 | 基线记录 | 能复现现状 |
| M1 核心 | S1–S3 | 2.5 天 | 可用的 AUTO/NORMAL/SINGLE + 预触发 + Holdoff（固定菜单值/调试变量） | 状态机验收通过 |
| M2 界面 | S4–S5 | 1.5 天 | 10 行菜单、角标、触发标记 | 菜单/显示验收通过 |
| M3 发布 | S6 | 1 天 | 全量测试、文档、构建 | AC 全部通过 |

总计约 5.5 人日（按 1 名熟悉工程的开发者估算）；不含第二阶段环形 DMA。若只做 M1（先不做菜单/角标，用默认 AUTO/50/0 和调试变量），约 2.5–3 天可验证核心逻辑。

---

## 13. 风险与应对

| ID | 风险 | 概率/影响 | 触发信号 | 应对 | 兜底 |
|---|---|---|---|---|---|
| R1 | Holdoff 量化到帧，慢时基下无效 | 高/中 | 1 kSa/s 下调 Holdoff 无变化 | 文档写明“按帧生效”；验收按帧周期测量；UI 显示实际档位 | 若必须采样点级，转第二阶段环形 DMA |
| R2 | SINGLE 冻结延迟（最多近一帧） | 高/低 | 触发后画面要等数百 ms（慢时基） | 验收定义“≤1 帧 + UI 帧”；角标 ARMED/DONE 明确 | 第二阶段边采边判/停采 |
| R3 | 跨任务 running/phase 竞争 | 中/高 | 单次后 KEY4 偶发无效；状态卡死 | `App_ToggleRun`/单次停止用短临界区；单写者规则；长跑测试 | 用事件组/队列替代共享标量（增加复杂度） |
| R4 | NORMAL/SINGLE 默认 0 mV 对单极性信号不触发 | 高/中 | 用户切模式后一直 WAIT | 角标提示；文档写“先调电平或 Auto set”；保留 AUTO 自动电平 | 增加显式 “Auto level” 菜单项（F2 不做） |
| R5 | 预触发 0% 边界/重采样越界 | 中/高 | 断言/花屏/死机 | 不变量检查；pre=0 用 first=1；单元测试三种 pre | 钳位 index；失败回退 50% |
| R6 | 菜单 10 行滚动/旧 ROW 索引漏改 | 中/中 | 选错行/设置不生效 | 全量搜索 `SCOPE_MENU_ROW_`；逐行手测 | 临时改回 7 行 + 二级页（备选） |
| R7 | 角标每帧绘制拖慢帧率 | 中/中 | 帧率下降、SPI 占用上升 | 固定 88×10 区域；只填小块；测量 SPI 时间 | 改为仅变化时重画 + 小区域失效 |
| R8 | 触发标记覆盖波形/旧标记残留 | 中/低 | 顶部花屏/双标记 | 静态记录旧 x，先清后画；仅 5×9 像素 | 去掉标记，仅保留角标 |
| R9 | NORMAL 无新帧导致 UI 不重绘 | 中/中 | 角标不更新、像死机 | UiStep 比较 phase 变化置 `s_draw_pending` | 周期 500 ms 强制重画一次 |
| R10 | 慢时基 CaptureWait 超时 | 中/高 | ACQ ERROR、画面不更新 | 现有超时按 640/sps+100 ms；不改；测试 1 kSa/s | 增大上限到 2000 ms（需评估 UI 响应） |
| R11 | 触发噪声/抖动 | 中/中 | 波形左右跳、重复触发 | 迟滞 1/20 格；Holdoff；建议屏蔽/滤波 | 增加触发滤波/数字迟滞（F2 不做） |
| R12 | 资源超预算 | 低/中 | FLASH/RAM 超限 | 预算 +3 KB/+512 B；构建后检查；避免大数组 | 去掉角标/标记或压缩菜单 |
| R13 | 默认行为回归 | 中/高 | AUTO 波形/测量变化 | 默认 AUTO/50/0；S2 逐项回归；保留旧路径 | 用编译开关关闭 F2 新策略（仅回退用） |
| R14 | 菜单打开时单次完成，状态意外 | 低/低 | 退出菜单看到 HOLD/DONE | 文档说明；退出菜单重画；测试覆盖 | 菜单打开时暂停 SINGLE 触发（需额外状态） |

---

## 14. 测试与验收

### 14.1 测试环境

- STM32F407ZGT6 板 + 现有前端 + ST7789 LCD；
- 信号源：函数发生器（正弦/方波/脉冲），或可调直流 + 手动脉冲；
- 示波器/逻辑分析仪（可选）：测触发输出/GPIO 翻转，用于 Holdoff 时间；
- 调试器：STM32CubeIDE/OpenOCD + GDB，观察 `s_st`、`s_frame.seq`、`g_f2_*` 计数、栈高水位；
- 秒表/逻辑分析仪：验证 SINGLE 冻结延迟、Holdoff 间隔。

### 14.2 测试矩阵

> 触发测试前先把触发电平调到信号幅度中点（或使用以 0 V 为中心的双极性信号）。默认 0 mV 对 0–3.3 V 单极性方波不会形成“先低于下限、再高于上限”的上升沿条件；这是现有算法 + 迟滞的预期行为，不是 F2 故障。

| ID | 场景 | 设置 | 步骤 | 预期 |
|---|---|---|---|---|
| F2-T01 | AUTO 基线 | AUTO/50%/0/Holdoff 0，1 kHz 正弦 1 Vpp | 上电、KEY4 | 与 S0 波形/测量一致；无触发时自由运行 |
| F2-T02 | 预触发 0% | NORMAL，pre=0，1 kHz 方波 | 触发一次 | 触发点 x=0；左侧无预触发；右侧 320 点有效 |
| F2-T03 | 预触发 25% | NORMAL，pre=25 | 触发一次 | 标记 x≈80；左侧约 80 点触发前数据 |
| F2-T04 | 预触发 50% | NORMAL，pre=50 | 触发一次 | 标记 x≈160；前后各 160 点 |
| F2-T05 | SINGLE 单次 | SINGLE，pre=50，单脉冲 | KEY4，发一次脉冲 | 只更新一帧；running=0；角标 DONE；后续脉冲不更新 |
| F2-T06 | SINGLE 重武装 | 接 T05 | 再按 KEY4，再发脉冲 | 重新 ARMED；新脉冲更新一帧；再次 DONE |
| F2-T07 | NORMAL 等待 | NORMAL，电平超出信号 | KEY4，观察 5 s | 不发布新帧；角标 WAIT；画面保持 |
| F2-T08 | NORMAL 触发 | NORMAL，电平调回信号内 | 观察 | 每次有效触发更新；无触发保持 |
| F2-T09 | Holdoff 0 vs 100 ms | AUTO/NORMAL，1 kHz 带振铃方波 | 分别设 0/100 ms，测触发间隔 | 100 ms 下触发更新明显减少；无 UI 卡死 |
| F2-T10 | 慢时基 Holdoff | 100 ms/div（1 kSa/s），Holdoff 100 ms | 观察 | 帧周期 640 ms；Holdoff 不额外抑制；无超时 |
| F2-T11 | 触发源/边沿/电平 | CH1/CH2，RISE/FALL，电平 ± | 逐项切换 | 正确触发；电平线/标记同步；无越界 |
| F2-T12 | 触发关闭 | OFF | 三模式切换 | 均自由运行；SINGLE 不停；角标 TRIG OFF |
| F2-T13 | 运行中停止 | AUTO/NORMAL | 采集帧中按 KEY4 | 最多一帧延迟后 HOLD；无花屏/死机 |
| F2-T14 | 菜单滚动 | 菜单 | 编码器 1 走 10 行 | 6 行窗口滚动；页码正确；选中行红底；无重叠 |
| F2-T15 | 菜单改值 | 菜单 | 改模式/预触发/Holdoff | 值循环正确；退出后生效；默认值正确 |
| F2-T16 | 角标/标记 | 各模式 | 切换模式/触发/停止 | 角标文本/颜色正确；标记位置正确；无残留 |
| F2-T17 | 长跑 | AUTO，1 kHz，30 min | 连续运行 | 无死锁/复位；帧计数持续；栈高水位安全 |
| F2-T18 | 资源/回归 | 构建 + 全套功能 | 构建、测量、FFT、标定 | 0/0；FLASH +≤3 KB、RAM +≤512 B；无功能回归 |

### 14.3 验收标准（必须全部满足）

**功能**

1. SINGLE：一次 ARM 只发布一帧；发布后 `running=0`；后续触发不更新；KEY4 可重新 ARM 并再次捕获。
2. NORMAL：无有效触发时 `Scope_Frame.seq` 不增加（至少 5 s），画面保持；有触发时 seq 增加。
3. AUTO：无触发时持续发布（自由运行）；有触发时锁定；默认行为与基线一致。
4. 预触发：0/25/50% 的触发标记 x 分别为 0/80/160（±1 px）；对应预/后点数符合 §3.2。
5. Holdoff：在快速档位（≥40 kSa/s）下，Holdoff=100 ms 时两次被接受的触发检测间隔 ≥100 ms（允许 +1 帧）；Holdoff=0 时无额外抑制。
6. 触发 OFF：三模式均自由运行；SINGLE 不停止。
7. 触发源/边沿/电平：CH1/CH2、RISE/FALL、电平调整均正确；迟滞有效。
8. 采集错误：不发布假新帧；角标 ACQ ERROR；恢复后继续。

**显示/交互**

9. 菜单 10 行、6 行可见、滚动/页码/选中正确；新行可改；旧行功能不变。
10. 角标随模式和 phase 更新；触发位置标记正确、无残留；不影响帧率（相对基线下降 ≤10%）。
11. 状态栏 RUN/HOLD 与 SINGLE DONE 一致；参数栏/FFT/标定不回归。

**工程**

12. 构建 0 错误、0 警告；FLASH +≤3 KB、RAM +≤512 B；任务栈高水位 ≥20 words 余量；堆不耗尽。
13. 30 min 长跑无死锁/复位/花屏；KEY4、菜单、编码器响应正常。
14. 不修改 `.ioc`/`Core/`/`Drivers/`；不新增动态内存/浮点 printf。
15. 文档更新：操作说明、限制（Holdoff 帧量化、SINGLE 冻结延迟）、故障排查。

### 14.4 验收记录模板

| 测试 | 固件版本 | 结果 | 证据（截图/日志/测量值） | 备注 |
|---|---|---|---|---|
| F2-T01 | | | | |
| ... | | | | |

验收人：______  日期：______  结论：通过 / 有条件通过 / 不通过

---

## 15. 待确认问题与假设

> 以下问题不影响本文方案成立；先按“假设”实施，评审时确认。若关键假设被否决，需调整范围/工期。

| 编号 | 问题 | 本文假设 | 影响 |
|---|---|---|---|
| Q1 | Holdoff 是否必须“采样点级”而不是帧级？ | 帧级可接受；最小有效约 20 ms | 若必须采样点级，转第二阶段环形 DMA，工期 +3–5 天 |
| Q2 | SINGLE 完成后如何重新武装？ | 主界面 KEY4 手动重武装，不自动 | 若要求自动连续单次，需增加“自动重武装”选项 |
| Q3 | NORMAL/SINGLE 是否保留自动电平？ | 只在 AUTO 保留；NORMAL/SINGLE 严格按用户电平 | 若用户强烈依赖自动电平，可加显式 “Auto level” 菜单项 |
| Q4 | 预触发只做 0/25/50% 是否够？ | 够；不做 75/100% 和连续调节 | 若需要 75%，增加一档（pre=240, post=80），成本低 |
| Q5 | Holdoff 档位/默认值是否合适？ | 0/20/50/100/200/500 ms，默认 0 | 可按用户习惯调整；不影响架构 |
| Q6 | 是否必须“边采边判/触发后立即停采”？ | MVP 不做；接受一帧延迟 | 若必须，转第二阶段 |
| Q7 | 角标/标记的位置/颜色是否有品牌/面板要求？ | 左上角、绿色标记、文本见 §9.3 | 纯显示调整，成本低 |
| Q8 | 菜单打开时是否允许 SINGLE 完成并停止？ | 允许；退出菜单后显示 DONE | 若不允许，需在菜单打开时暂停触发（增加状态） |
| Q9 | 是否要求 F2 同时支持 FFT 单次冻结？ | 是；FFT 随 s_view.seq 冻结，现有逻辑可复用 | 若 FFT 需要独立触发，范围扩大 |
| Q10 | 现有测试仪器/信号源是否具备？ | 具备函数发生器/调试器；若无，用按键/GPIO 模拟脉冲 | 影响验收排期，不影响设计 |

**还需检查/测量的项**（若信息不足）：

1. 实机在 1 kSa/s、640 ms/帧下，CaptureWait 是否稳定不超时（现有超时 740 ms）。
2. 菜单 10 行/6 行窗口在 320×240 屏上的实际字宽/行高，是否与底部提示重叠。
3. `WaveView` 角标/标记每帧绘制的 SPI 时间（用 GPIO 翻转或示波器测）。
4. 当前 `s_st` 跨任务读写的编译器优化行为（是否需要 volatile/临界区）。
5. 前端在预触发 0% 时，触发点贴近屏幕左边缘，是否有视觉截断/网格干扰。
6. 现有 `App_Capture` 在失败时用旧缓冲转换的行为是否被其他功能依赖（F2 改为不发布，需要确认无副作用）。
7. 当前测量/FFT 在 0/25% 预触发窗下的稳定性（尤其低频/非整周期信号）。
8. 任务栈高水位（采集 1 KB、UI 2.5 KB）在新增菜单/字符串格式化后的余量。

---

## 16. 推荐结论

### 16.1 推荐方案

**按本文 MVP 实施：保留 640 点帧式采集，新增 AUTO/NORMAL/SINGLE 状态机、0/25/50% 预触发、0–500 ms 帧级 Holdoff、单次停止/重武装、10 行滚动菜单、角标与触发位置标记。**

理由：

- 与现有 ADC 驱动、总线锁、内存布局兼容，风险最低；
- 默认 AUTO/50%/0 保持现状，回归面小；
- 覆盖 F2 的用户价值，不引入环形 DMA 的复杂性；
- 工期 5–6 天，符合 Roadmap 的 P0 优先级；
- 失败可局部回退（模式默认 AUTO、Holdoff 默认 0）。

### 16.2 不推荐的做法

- **直接改连续环形 DMA + 边采边判**作为 F2 第一步：风险/工期过高，且当前 50% 预触发已能满足多数观察需求；应作为第二阶段。
- **在 NORMAL/SINGLE 保留自动电平**：会让单次触发不可预测；应显式化。
- **用每帧整片重画来显示角标**：会显著拖慢帧率；必须固定小区域自清理。
- **把 Holdoff 做成采样点级但继续用普通模式 DMA**：做不到，会误导验收；要么接受帧级，要么改架构。

### 16.3 下一步

1. 评审本文，确认 §15 的 Q1/Q3/Q6（Holdoff 粒度、自动电平、边采边判）三项关键假设。
2. 按 S0→S1→S2 先做默认 50% 的捕获重构，确保 AUTO 无回归。
3. 再合入状态机与菜单；每步构建 0/0 并跑对应测试。
4. 最后做角标/标记和 30 min 长跑，更新文档。

---

## 附录 A：预触发窗口数学

设：

- 原始帧长 `N=640`；
- 显示窗长 `L=320`；
- 预触发 `P ∈ {0,80,160}`；
- 后触发 `Q=L-P`；
- 触发索引 `k`，满足 `P ≤ k ≤ N-1-Q`。

则：

- `Trigger_Find` 的搜索上界 `last = N-1-Q = 639-(320-P)=319+P`；
- 显示第 i 点源下标 `a=k-P+i`，i=0..319；
- 最后一点 `a+1=k-P+320 ≤ 639`，等价于 `k ≤ 319+P`，与上界一致；
- 触发点显示位置 `i=P`（第 P 点对齐触发时刻）。

例子：

| P | Q | k 范围 | 显示窗口源范围 | 触发点 x |
|---:|---:|---|---|---:|
| 0 | 320 | 1..319 | k..k+320 | 0 |
| 80 | 240 | 80..399 | k-80..k+240 | 80 |
| 160 | 160 | 160..479 | k-160..k+160 | 160 |

## 附录 B：模式/发布决策速查

| 模式 | 无触发 | 有触发（Holdoff 到期） | 有触发（Holdoff 中） |
|---|---|---|---|
| AUTO | 发布自由运行 | 发布锁定 | 保持 |
| NORMAL | 保持 | 发布锁定 | 保持 |
| SINGLE | 保持/ARMED | 发布锁定后停止 | 不适用（首次即停止） |

## 附录 C：文件改动检查表

- [ ] `ScopeMenu.h`：10 行、6 可见、ROW 重排、Info 字段
- [ ] `ScopeMenu.c`：滚动、页码、3 新行
- [ ] `App_Scope.c`：State/Frame 字段、常量、pre 参数、capture 输出、策略、publish/pull、draw、menu、KEY4、init、AcqStep/UiStep
- [ ] `ScopeView.h`：WaveView_Data trig_x/valid、DrawTriggerPos 声明
- [ ] `WaveView.c`：标记、角标自清理
- [ ] 文档：README/PROJECT_SPEC/TROUBLESHOOTING
- [ ] 构建 0/0；FLASH/RAM 记录；长跑记录

## 附录 D：术语

| 术语 | 含义 |
|---|---|
| 预触发（Pre-trigger） | 触发点之前显示/保留的采样点比例 |
| 后触发（Post-trigger） | 触发点之后显示/保留的采样点 |
| Holdoff | 一次触发后，强制忽略后续触发的时间窗 |
| ARM | 已启动、等待触发 |
| 锁定（LOCKED） | 找到满足条件的触发点并发布对应帧 |
| 帧周期 | 两次 640 点采集开始之间的时间；快速档约 20 ms，慢速档 640 ms |
| 量化 | Holdoff 只能按整帧判定，实际间隔是帧周期的整数倍附近 |

---

**文档结束**。实施时以本方案为基线；若评审修改 Q1/Q3/Q6，先更新 §3.1/§3.3/§13 再排期。