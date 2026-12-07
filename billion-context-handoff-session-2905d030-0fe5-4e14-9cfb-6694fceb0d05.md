# billion-context session handoff

- title: F2单次触发/预触发/Holdoff
- label: session-3e384987-05f7-4719-8c4e-dba91927003a
- session id: session-3e384987-05f7-4719-8c4e-dba91927003a
- protocol: anthropic
- upstream: https://api.deepseek.com
- requests: 269
- last context tokens: ~159442
- compression blocks: 16 (active 5)

## Conversation (folded view as the model saw it, 774 client messages)

### system

[Compressed conversation section] — F2 实施起点与已完成代码改动
- 用户已确认 F2 方案文档：D:\基于STM32F407ZGT6的简易示波器\F2_TRIGGER_PLAN.md（v1.0，1164 行，约 39.9 KB）。文档核心：保留 640 点帧式 DMA；AUTO/NORMAL/SINGLE；预触发 0/25/50%=0/80/160 点、post=320/240/160、标记 x=pre；Holdoff 0/20/50/100/200/500 ms、1 ms tick、帧级量化；SINGLE 触发后 running=0/single_done=1/phase=DONE，主界面 KEY4 重武装；NORMAL 无触发保持上一帧；AUTO 保留自动电平，NORMAL/SINGLE 严格按用户电平；Edge=OFF 三模式自由运行；菜单 10 行/6 行滚动；角标+触发标记；默认 AUTO/50%/0 保持现状；约 5.5 人日。
- 用户新请求（m00991）：按方案开始实施；实施前用简明要点复述目标/范围/技术选型/关键步骤；列出方案模糊/缺失/冲突并给默认处理；按步骤逐步交付完整可运行代码文件+路径+改动原因，不得省略关键逻辑或用占位符；保持项目结构/风格，不引入方案外依赖/功能；每步说明验证命令和预期；发现不可行或更优做法先暂停说明，不自行改方向。
- 已向用户复述并列出默认处理（m01034），关键默认：post=320-pre；Holdoff tick 回绕用有符号差值、0=无；菜单内 Trig mode 不用 KEY4 重武装，主界面 KEY4；模式/预触发/Holdoff 改动统一 App_TriggerRearm()；NORMAL/SINGLE 不做自动电平；采集失败不发布旧缓冲；SINGLE+Edge OFF 自由运行不停止；标记变化时清旧并让下一帧整片重绘；角标改 74x10、x=5 以避开 0/80/160 标记；跨任务多字段迁移用短临界区，帧内模式/预触发变化则丢弃该帧。
- 已加载 stm32-workflow skill：HAL 工程只改自己的三层文件；不改 Core/Drivers/.ioc/根 CMakeLists；新文件才登记 cmake/user/CMakeLists；本任务不新增文件。工作区已有大量 Core/ 预存修改，不要碰。
- 已读取的源码事实：App_Scope.c 当前 1400+ 行；App_State 在 140-155；Scope_Frame 158-166；s_st/s_raw/s_mv1/s_mv2；App_TriggerConfig 326-340；App_ResampleWindow 399-415；App_Capture 449-520；App_PublishFrame 525-548；App_PullFrame 565-580；App_DrawBars 586-642；App_DrawWave 663-718；App_DrawMenu 720-733；App_HandleMain 899-945；App_HandleMenu 1114-1220；App_Scope_Init 1226-1268；App_Scope_AcqStep 1304-1335；App_Scope_UiStep 1337-1435。WaveView.c 524 行；ScopeMenu.c 204 行；ScopeMenu.h 50 行；ScopeView.h 184 行。
- 本轮已完成的代码改动（均已写入文件，尚未构建）：
  1) User/App/Inc/ScopeMenu.h：SCOPE_MENU_ROWS=10、VISIBLE_ROWS=6；ROW 顺序 V/div=0、Time/div=1、Trig mode=2、Trig src=3、Trig edge=4、Trig level=5、Pre=6、Holdoff=7、Auto=8、Cal=9；ScopeMenu_Info 增加 uint8_t trig_mode/trig_pre、uint16_t holdoff_ms。
  2) User/View/Inc/ScopeView.h：WaveView_Data 增加 uint16_t trig_x、uint8_t trig_x_valid；声明 void WaveView_DrawTriggerPos(uint16_t x, uint8_t valid)；badge 注释改为固定 74x10 不自失效。
  3) User/App/Src/ScopeMenu.c：新增 Menu_FirstVisible/Menu_FormatMode/Menu_FormatPre/Menu_FormatHoldoff；ScopeMenu_Draw 改为 10 行/6 可见窗口，标题右侧页码 "first+1-first+6/10"，行 y=MENU_ROW_Y(visible slot)，新行值 AUTO/NORMAL/SINGLE、0%/25%/50%、OFF/20ms/...；底部提示保留。
  4) User/View/Src/WaveView.c：增加 WAVE_TRIG_MARK_H=9/W=5、WAVE_BADGE_X=5/Y=VIEW_WAVE_Y+3/W=74/H=10；static s_trigpos_x/s_trigpos_valid；WaveView_DrawBadge 改为固定区域先 FillRect 再 DrawString、不置 s_valid=0；新增 Wave_ClearTriggerMark 和 WaveView_DrawTriggerPos（位置/有效位变化才动；清旧标记后 WaveView_Invalidate()，画 1px 竖线+5px 横线，颜色 VIEW_COLOR_RUN）。
  5) User/App/Src/App_Scope.c：顶部触发窗口注释更新；App_State 增加 trig_mode/trig_pre_idx/holdoff_idx/acq_phase/single_done/acq_error/holdoff_until；Scope_Frame 增加 trig_x；新增 APP_TRIG_MODE_AUTO/NORMAL/SINGLE、APP_PHASE_HOLD/ARMED/WAIT/LOCKED/HOLDOFF/DONE/ERROR、APP_TRIG_X_INVALID=0xFFFF、APP_PRE_COUNT=3、APP_HOLDOFF_COUNT=6、k_pre_samples{0,80,160}/k_pre_pct{0,25,50}/k_holdoff_ms{0,20,50,100,200,500}；新增 static s_phase_last；App_TriggerConfig 签名改为 (Trigger_Config *cfg, uint16_t pre)，post=320-pre；App_ResampleWindow 签名改为 (int32_t *buf, uint16_t index, uint16_t frac_q16, uint16_t pre)，带边界 guard；新增 App_PreSamples/App_HoldoffMs/App_StepCyclic/App_HoldoffActive/App_TriggerRearm/App_ToggleRun/App_TriggerPolicyStep；App_Capture 签名改为 (uint32_t sps, uint16_t pre, uint16_t *win_start, uint8_t *trig_state, uint16_t *trig_x)，失败不换算/不发布并置 acq_error=1，成功清零；AUTO 才自动电平；锁定校验后按 pre 重采样并输出 trig_x=pre；App_PublishFrame 增加 trig_x 参数并写 s_frame.trig_x；App_PullFrame 拷贝 trig_x；新增 App_TrigBadgeText（ACQ ERROR/TRIG OFF/HOLD/AUTO FREE/AUTO TRIG/NORMAL WAIT/NORMAL TRIG/NORMAL HOLD/SINGLE ARMED/SINGLE DONE）；App_DrawWave FFT/时域都填 trig_x/valid，FFT 先清标记，trace 后 DrawTriggerPos+DrawBadge；App_DrawMenu 填 trig_mode/trig_pre/holdoff_ms。
- 当前 App_Scope.c 已完成到约 47.9 KB。下一步（未做）：
  a) App_HandleMain 的 KEY4 改为 App_ToggleRun()；
  b) App_HandleMenu 增加 TRIG_MODE/PRE/HOLDOFF 三个 case，使用 App_StepCyclic 并调用 App_TriggerRearm()；确认 AUTO/CAL 新索引；
  c) App_Scope_Init 设置 trig_mode=AUTO、trig_pre_idx=2、holdoff_idx=0、acq_phase=HOLD、single_done=0、acq_error=0、holdoff_until=0、s_phase_last=HOLD、s_frame.trig_x/s_view.trig_x=INVALID；
  d) App_Scope_AcqStep 重写：running=0 时若 phase!=DONE 置 HOLD；SINGLE done 返回；取 sps/pre/mode/edge 快照；持 bus_lock 调 App_Capture；失败 phase=ERROR 返回 0；成功但 running=0 或 mode/edge/pre 变化则丢帧并置 ARMED；调 App_TriggerPolicyStep，发布时 Measure_Analyze(320, win_start) + App_PublishFrame；返回是否发布；
  e) App_Scope_UiStep 在主路径 App_PullFrame 后比较 acq_phase 与 s_phase_last，变化则 redraw=1；初始化 s_phase_last；
  f) 构建、修错；跑 cmake/stm32_build；核对默认 AUTO/50/0 回归。
- 当前用户可见状态：S1/S2/S3 部分代码已落盘，尚未构建验证；还没有最终交付报告。不要声称已通过构建。
Open objectives: 完成 F2 代码实现、构建修复、逐步验证并交付（m00991，未完成）。

### user

This is an automatically generated checkpoint condensing an earlier span of the conversation to free up context. Treat the captured context as established background and build on it without restating it. Continue the task directly from the messages that follow, without acknowledging this checkpoint.

<compacted-summary>

<bili-snapshot v1 conv="session-3e384987-05f7-4719-8c4e-dba91927003a" seq="558" blocks="b1+b2+b3+b5+b6+b7+b8+b9+b10+b11" />

[Compressed conversation section] — SPI1 8 分频分析与推荐（已交付）
- 用户要求读会话交接文档，分析当前 SPI1 8 分频，评估调到最大是否值得，给结论（保持/最大/折中）、风险与验证步骤；当时 cwd D:\基于STM32F407ZGT6的简易示波器，文件只读。
- 事实：SPI1 在 APB2=84 MHz；/8=10.5 Mbit/s、/4=21、/2=42；ST7789 写周期 16 ns≈62.5 MHz；LCD 全屏 153600 B；驱动阻塞、无 DMA；前端有效带宽仅约 3.3–4.9 kHz。
- 结论：推荐折中 /4（21 Mbit/s），不推荐 /2；理由：/2 在面包板/无 MISO 校验/CPU 逐字节轮询下风险高、收益有限；给出风险与验证（SCK、帧率、ADC 噪声 A/B、长跑花屏）。用户后续实测 /4 正常。

[Compressed conversation section] — 能力边界评估与方案选择
- 用户问是否可直接编辑 .ioc 并据此生成代码；回答：可读/可改，但当时 read-only 需审批；.ioc 为 MxCube 6.18.0、FW_F4 V1.28.3、CMake；CubeMX 在 D:/STM32CubeMX；固件包在 C:\Users\hasee\STM32Cube\Repository；生成影响 Core/Drivers/cmake；验证链 inspect→plan/apply→generate→build；替代方案②为 USER CODE 覆盖。
- 用户（m00409）选择"方案2"代码覆盖，不动 .ioc。

[Compressed conversation section] — /4 代码级覆盖（已完成并测试）
- 编辑 Core/Src/spi.c 的 USER CODE SPI1_Init 2：设 SPI_BAUDRATEPRESCALER_4 并二次 HAL_SPI_Init（MspInit 只在 RESET 调用，安全）；处理 CRLF 与 diff；构建 0 错误 0 警告，FLASH≈70112 B、RAM≈59688 B。
- 用户测试正常；此覆盖后来在 .ioc 同步 /4 后删除，只留注释。

[Compressed conversation section] — 文档更新与收尾
- 5 份文档统一到 21 Mbit/s≈2.63 MB/s：README、PROJECT_SPEC、LCD_UI_DESIGN、INTERVIEW_QA、TROUBLESHOOTING；历史 117 ms/1.31 MB/s/8.5 fps 标注"/8 时"；交接文档保留。
- 构建 0/0，FLASH 70092 B（6.68%）、RAM 59688 B（45.54%）；git 27 M + 2 ??；INTERVIEW_QA.md 被 .gitignore 忽略；无独立原理图/BOM。

[Compressed conversation section] — 通信波形抓取能力分析（已交付）
- 用户问当前程序能否抓"通信过程中产生的波形"；结论：不能完整抓取；当前是双通道模拟示波器，无通信接收/解析、无数字通道/协议触发/解码、无长记录/存储/导出；前端约 3.3–4.9 kHz，640 点/帧、320 显示，触发是采后软件边沿搜索。
- 仅外部单端≤1200 bit/s 短帧可有限看模拟包络；2400 勉强；≥4800 不建议；≥9600 不可用；设备自身 USART1/SPI1 不可观测；与 LCD SPI 分频无关。

[Compressed conversation section] — 硬件功能推荐取证
- 用户要求基于现有硬件资料（原理图/BOM/接口/供电/主控）推荐重要功能，输出 6 部分；工作区没有独立原理图/PCB/BOM/电源树，只有 PROJECT_SPEC、FRONTEND_BIAS_DESIGN、README、TROUBLESHOOTING、节点对应面包板插孔.md、.ioc 与代码。
- 关键事实：STM32F407ZGT6 LX407ZG-P1-V3.0；27 个已配置引脚；前端两档 10.5 kΩ/1.4 kΩ、3.3/4.9 kHz、±33/±6.3 V；CH340 与 PA9/PA10 断开；供电/排针/USB 接线/前端器件型号待确认。
- 上述分析已在 m00632 交付；当前 m00633 要求把这些功能写进 Markdown 文件。
Open objectives: 把 m00632 的功能扩展分析写成 Markdown 文件（m00633，未完成）。

[Compressed conversation section] — 硬件功能 Roadmap 交付与 F2 侦察起点
- 用户要求把前一轮“基于现有硬件的功能推荐”写成 Markdown。已创建 D:\基于STM32F407ZGT6的简易示波器\HARDWARE_FEATURE_ROADMAP.md（467 行，20,531 字节），包含资料边界、现状瓶颈、F1–F8 功能建议（UART 导出/单次触发/光标测量/输入保护/外触发/SD 卡/前端 PGA/USB）、优先级、兼容性/资源、不建议项、待确认项、结论与速查表。已通过 present 发布；核心结论：先做 F1+F2+F3，下一次改板做 F4，F5/F6 第二阶段，F7/F8 单独立项；SPI1 保持 4 分频 21 Mbit/s。
- 更早的 SPI1 /8→/4 分析、代码覆盖、.ioc 同步、CubeMX 重新生成、文档更新、通信波形能力分析、硬件功能取证，均已折叠在 active blocks b1–b7；无需重复展开。
- 当前任务（m00675）：为 F2 设计完整可执行的实现方案（单次触发、预触发、Holdoff），要求明确目标/功能/场景/输入输出/预期结果，信息不足列待确认并基于合理假设继续；交付范围边界与优先级、模块划分、关键流程、数据结构与接口定义、依赖、实施步骤、里程碑、风险应对、测试验收；结构化文档，不写具体代码。
- F2 方案必须基于现有代码，已开始侦察。已确认相关源码路径：Core/Src/adc.c、Core/Src/tim.c、Core/Src/freertos_app.c、Core/Src/main.c；User/Algorithm/Inc/Trigger.h、User/Algorithm/Src/Trigger.c；User/Algorithm/Inc/Measure.h、User/Algorithm/Src/Measure.c；User/App/Inc/App_Scope.h、User/App/Src/App_Scope.c；User/App/Src/ScopeMenu.c；User/BSP/Inc/ADC_Drv.h、User/BSP/Src/ADC_Drv.c；User/View/Src/WaveView.c；User/View/Src/View.c。下一步阅读这些文件确认采样缓冲、触发状态、任务/中断与 UI 接口。
Open objectives: 为 F2 输出完整实现方案文档（m00675，未完成）。

[Compressed conversation section] — F2 代码侦察（现有实现事实）
- 头文件接口：D:\基于STM32F407ZGT6的简易示波器\User\Algorithm\Inc\Trigger.h 定义 Trigger_Edge（OFF/RISING/FALLING）、Trigger_Config{level_mv,hysteresis_mv,edge,pre_samples,post_samples}、Trigger_Point{index,frac_q16}，以及 Trigger_Point Trigger_Find(const int32_t *mv, uint16_t count, const Trigger_Config *cfg)。查找范围是 [pre_samples, count-1-post_samples]，index 表示穿越在 index 与 index+1 之间。
- App 层接口：User/App/Inc/App_Scope.h 只有 void App_Scope_Init(void)、uint8_t App_Scope_AcqStep(void)、uint8_t App_Scope_UiStep(void)；AcqStep 注释明确“采 640 点 -> mV -> 触发查找 + 亚采样插值对齐 -> 取 320 点显示窗 -> 测量 -> 发布”。
- ADC 驱动接口：User/BSP/Inc/ADC_Drv.h：ADC_Drv_CaptureStart(uint32_t *buf,uint32_t len) 非阻塞启动一帧，ADC_Drv_CaptureWait(uint32_t timeout_ms)、ADC_Drv_CaptureStop()；双 ADC 同步 + DMA 模式2，每次 32 位字低 16 位 ADC1/高 16 位 ADC2；TIM2 TRGO 触发；DMA2_Stream0 普通模式，采满即停，NDTR 上限 65535；速率 1 kSPS..1 MSPS。
- App_Scope.c 关键常量：APP_CAP_LEN=320；APP_TRIG_PRE=160；APP_TRIG_POST=160；APP_CAP_RAW=640；APP_SPS_NUM=40000000；k_tdiv_us[12]={20,50,100,200,500,1000,2000,5000,10000,20000,50000,100000}；k_vdiv_mv[7]={100,200,500,1000,2000,5000,10000}。App_Timebase: want=40000000/tdiv_us，夹到 1k..1M，写 s_st.sps 与 s_st.tdiv_us。
- App_State 字段：measure_ch、show_mode、vdiv_idx[2]、tdiv_idx、running、rate_limited、menu、menu_sel、trig_src、trig_edge、trig_level_mv、sps、tdiv_us。Scope_Frame 只发布 mv1[320]/mv2[320]、meas[2]、sps、seq、trig；s_frame 由 s_lock 保护，s_view 是 UI 副本。
- 现有 App_Capture(sps, *win_start, *trig_state)：ADC_Drv_CaptureStart(s_raw,640) -> CaptureWait(App_CaptureTimeoutMs(sps)) -> Stop；无论成败都把 640 点转成 s_mv1/s_mv2；触发开启时 App_TriggerConfig 设 level/hyst=trig_vdiv/20/edge/pre=160/post=160；Trigger_Find 在 640 点里找第一个穿越；找不到则 App_AutoLevel 取整段 min/max 中点重试，成功则回写 s_st.trig_level_mv；命中则 App_ResampleWindow 把两路就地重采样为 320 点、start=0、state=LOCKED；否则 start=160、state=MISSING/OFF。没有单次、没有 Auto 超时自由运行、没有 Holdoff。
- App_ResampleWindow(buf,index,frac_q16)：输出 i 点对应源下标 index-160+i，用 v0/v1 线性插值，第 160 点对齐穿越时刻；依赖 index>=160 且 index+1<640。
- App_PublishFrame(meas,sps,win_start,trig_state) 只拷贝 s_mv1[win_start..+319]；App_Scope_AcqStep 在 s_st.running==0 时直接 return 0，采集期间用 s_bus_lock 与 UI 刷屏互斥；测量固定 Analyze 320 点。
- 交互：App_HandleMain 中 KEY1 切 measure_ch 且同步 trig_src，KEY2 进菜单，KEY3 切双路/CH1/CH2/FFT，KEY4 仅切换 running，编码器1 调 V/div，编码器2 调 Time/div。菜单 7 行：V/div、Time/div、触发源、触发边沿、触发电平、AUTO、CAL；菜单中 KEY1 切当前通道并同步触发源，编码器2 改对应行；触发边沿循环 OFF/RISING/FALLING，电平步进为 trig_vdiv/10 并限制 ±5 格。
- 已确认 ADC_Drv.c 有 ADC_Drv_CaptureStart/CaptureWait/CaptureStop 和 HAL_ADC_ConvCpltCallback/HAL_ADC_ErrorCallback；Core/Src/tim.c 的 TIM2 Prescaler=84-1、Period=10-1、TRGO=UPDATE；Core/Src/adc.c 使用 DMA2_Stream0、DMA_PERIPH_TO_MEMORY、ADC_DMAACCESSMODE_2。下一步若要设计单次/Holdoff，需要确认 CaptureStart 的内部状态机和是否可以重复快速 start/stop，以及任务优先级/栈。
- 当前 F2 方案应基于上述 640 点帧式采集，不要假设已有环形缓冲或连续 DMA。
Open objectives: 为 F2 输出完整实现方案文档（m00675，未完成）。

[Compressed conversation section] — F2 方案侦察（ADC、RTOS、菜单、视图）
- ADC 驱动实现（D:\基于STM32F407ZGT6的简易示波器\User\BSP\Src\ADC_Drv.c:249-419）：ADC_Drv_CaptureStart 先查 s_busy，置 s_busy/s_done/s_error，清完成信号量，清 ADC EOC/OVR 与 ADC2 SR，置 ADC1->CR2 DMA 位，HAL_ADCEx_MultiModeStart_DMA(&hadc1,buf,len)，再设 TIM2 PSC=ADC_DRV_TIM_PSC_VALUE、ARR=s_arr、CNT=0、清 UPDATE，HAL_TIM_Base_Start；失败回滚。ADC_Drv_CaptureWait 阻塞在 s_done_sem（裸机轮询 NDTR==0），返回后必调 ADC_Drv_CaptureStop；若 s_done 且 s_last_ndtr==0 判 OK，否则 OVR 时 ERROR；CaptureWait 超时也释放资源。ADC_Drv_CaptureStop 记录 NDTR，停 TIM2、HAL_ADCEx_MultiModeStop_DMA、清 CR2.DMA、s_busy=0。HAL_ADC_ConvCpltCallback/HAL_ADC_ErrorCallback 只认 ADC1，调用 adc_drv_frame_end(0/1)。驱动头文件（User/BSP/Inc/ADC_Drv.h）明确 DMA 普通模式、单帧、NDTR 16 位、缓冲必须在 SRAM 不能 CCM；ADC_DRV_RATE_MIN=1000、MAX=1000000、CAPTURE_MAX=0xFFFF；ADC_Drv_SetSampleRate 实际速率=1MHz/(ARR+1)。
- RTOS 任务（User/App/Src/App_Rtos.c:20-33、135-162）：APP_ACQ_PRIO=tskIDLE_PRIORITY+4，UI=+3，MON=+1；栈分别为 configMINIMAL_STACK_SIZE*2（1 KB）、*5（2.5 KB）、*1（0.5 KB）；周期 ACQ=20 ms、UI=10 ms、MON=500 ms。每个采集帧后若 App_Scope_AcqStep()!=0 会 vTaskDelay(1)，保证 UI 抢到 s_bus_lock；随后 vTaskDelayUntil 20 ms。configTICK_RATE_HZ=1000（1 ms/tick），configTOTAL_HEAP_SIZE=32 KB，configMINIMAL_STACK_SIZE=128 words，configMAX_PRIORITIES=8。
- 菜单/视图：User/App/Inc/ScopeMenu.h 定义 SCOPE_MENU_ROWS=7、ROW_VDIV=0、ROW_TIM=1、ROW_TRIG_SRC=2、ROW_TRIG_EDGE=3、ROW_TRIG_LEVEL=4、ROW_AUTO=5、ROW_CAL=6；ScopeMenu_Info{sel,vdiv_mv1,vdiv_mv2,tdiv_us,trig_src,trig_edge,trig_level_mv,measure_ch}；ScopeMenu_Draw 在 220x170 弹窗（MENU_X=50、MENU_Y=32、MENU_ROW_H=20、首行 y=56）画 7 行，底部 "KEY2: back   ROT: change"；选中行红底。User/View/Inc/ScopeView.h 的 StatusBar_Info 含 channel/vdiv_mv1/vdiv_mv2/tdiv_us/sample_rate/range1/range2/running/rate_limited/fft；StatusBar.c 的 STATUS_X_CH=4、RATE=86、TIME=146、MODE=210、RUN=238、LIMIT=260，RUN/HOLD 在 x=238，LIMIT 在 x=260；StatusBar 整条 320x22，App_DrawBars 用 static memcmp 缓存避免重复刷。WaveView_Data 含 ch1/ch2/count/vdiv_mv1/vdiv_mv2/vdiv_mv_trig/show1/show2/trig_mv/trig_state；WaveView_DrawBadge(text,fg) 画在 (4, VIEW_WAVE_Y+3)，并置 s_valid=0（会触发下一帧整片重画），当前未被 App 使用；WaveView_DrawMessage 会清整行并置 s_valid=0。用户菜单输入在 App_HandleMenu（App_Scope.c:1114-1220）：KEY2 退出、KEY1 切通道并同步 trig_src、KEY4 在 CAL/AUTO 行执行、d1 移行、d2 按行改值；当前无 KEY3 处理。
- 触发算法（User/Algorithm/Src/Trigger.c:35-109）：Trigger_Find 先校验 edge/ count/ (pre+post)<count；first=(pre>=1)?pre:1，last=count-1-post；阈值 lo=level-hyst、hi=level+hyst；上升沿条件 mv[k]<=lo && mv[k+1]>=hi，下降沿相反，返回第一个 index/frac_q16。因此 pre 可运行时设为 0/80/160；pre=0 时最早 index=1。
- App_Scope 关键位置：App_State 在 140-155；Scope_Frame 在 158-166；触发状态 APP_TRIG_STATE_OFF/LOCKED/MISSING 在 168-171；s_raw/s_mv1/s_mv2 各 640 点；App_TriggerConfig 在 326-340（pre/post 当前固定 160）；App_ResampleWindow 在 399-415（源下标 index-APP_TRIG_PRE+i，就地覆盖，要求 index>=PRE 且 a+1<640）；App_Capture 在 449-520；App_PublishFrame 在 525-548；App_DrawWave 在 663-718；App_DrawMenu 在 720-733；App_HandleMain 在 900-945；App_Scope_AcqStep 在 1304-1335；App_Scope_UiStep 在 1337-1435；App_Scope_Init 在 1226-1268（默认 tdiv_idx=5=1 ms/div -> 40 kSa/s，trig_edge=RISING，trig_level=0，running=0）。
- 构建：根 CMakeLists.txt:69-123 用 file(GLOB_RECURSE ... CONFIGURE_DEPENDS) 自动收集 User/ 下 .c/.cpp/.cc/.s/.S 与头文件目录，新建 User/ 源文件无需改 CMake。没有发现 AGENTS.md/CLAUDE.md，工作区仅有 README.md。
- F2 设计方向（待写入文档）：保留 640 点帧式采集，不改为连续环形 DMA；新增 AUTO/NORMAL/SINGLE 状态机、pre 0/25/50%（0/80/160 点）与 holdoff；单次触发后停采并保持；NORMAL 未触发保持上一帧；holdoff 用 xTaskGetTickCount 的 1 ms 时基、按帧粒度生效（最小约 20 ms）；菜单需扩到 10 行并做 6 行滚动；触发位置标记与模式角标放 WaveView；AUTO 保持现有自由运行/自动电平回退。当前尚未写 F2 文档。
Open objectives: 为 F2 输出完整实现方案文档（m00675，未完成）。

[Compressed conversation section] — F2 方案文档撰写（已交付）
- 用户目标（m00675）：为 F2（单次触发、预触发、Holdoff）输出完整可执行的实现方案文档；明确目标/功能/场景/输入输出/预期结果，信息不足列问题并假设；包含范围边界与优先级、模块划分、关键流程、数据结构与接口、依赖、实施步骤、里程碑、风险、测试验收；不写具体代码。
- 侦察到的精确事实（用于文档）：App_Capture 在 User/App/Src/App_Scope.c:449-520，640 点采完后 Trigger_Find，锁定后 App_ResampleWindow 固定 pre=APP_TRIG_PRE=160、输出 320 点，触发点第 160 点；无触发时 win_start=160。Trigger_Find（User/Algorithm/Src/Trigger.c:35-109）first=max(pre,1)、last=count-1-post；pre=0 时最早 index=1。App_TriggerConfig 在 App_Scope.c:326-340 固定 pre/post 160；App_ResampleWindow 在 399-415 用 index-APP_TRIG_PRE+i；App_PublishFrame 525-548；App_PullFrame 565-580 逐字段拷贝 mv/meas/sps/trig/seq；App_DrawWave 663-718；App_DrawMenu 720-733；App_HandleMain 895-945（KEY4 仅切换 s_st.running）；App_HandleMenu 1114-1220；App_Scope_AcqStep 1304-1335（running=0 直接 return 0；采集后无条件 Measure/Publish）；App_Scope_UiStep 1337-1435（仅新帧/输入重画）；Init 1226-1268（默认 AUTO 等价、pre 160、trig_level 0、running 0）。
- 菜单/视图现状：ScopeMenu.h 7 行，ROW_AUTO=5、ROW_CAL=6；菜单 220x170、行高 20、首行 y=56、底部提示 y=190；ScopeMenu_Draw 用 MENU_ROW_Y(i) 顺序画 7 行。ScopeView.h 的 WaveView_Data 无 trig_x；WaveView_DrawBadge 在 (4, VIEW_WAVE_Y+3) 画字并置 s_valid=0（每帧调用会整片重画）。WaveView 每采样点对应 1 像素，触发位置标记可直接用 x。RTOS：采集任务 20 ms、UI 10 ms、tick 1 ms；采集 1 KB 栈、UI 2.5 KB；bus_lock 串行化采集与刷屏。
- 已创建并交付 D:\基于STM32F407ZGT6的简易示波器\F2_TRIGGER_PLAN.md（v1.0，1164 行，约 39.9 KB，21 个二级标题：0 摘要、1 目标/场景/输入输出、2 现状约束、3 方案决策、4 功能规格、5 模块划分、6 数据结构/接口、7 关键流程、8 状态机、9 菜单/交互、10 依赖、11 实施步骤、12 里程碑、13 风险、14 测试验收、15 待确认、16 结论、附录 A-D）。文档通过 tools.write 创建，之后两次 edit：修正 SINGLE DONE 在 running=0 时被 phase=HOLD 覆盖的矛盾；在 14.2 增加“触发测试先调电平到信号中点”的说明。未修改任何源码、未构建、未改 .ioc。
- 文档核心决策：保留 640 点帧式 DMA，不做环形 DMA/边采边判（列为第二阶段，+3–5 天）；AUTO/NORMAL/SINGLE；预触发 0/25/50% = 0/80/160 点、post=320/240/160、触发标记 x=pre；Holdoff 0/20/50/100/200/500 ms，帧级量化（快速档约 20 ms，慢速 1 kSa/s 时 640 ms/帧会吞掉小于帧周期的值）；单次触发后 running=0/single_done=1/phase=DONE，主界面 KEY4 重新武装；NORMAL 无触发保持上一帧；AUTO 保留自动电平，NORMAL/SINGLE 严格按用户电平；Edge=OFF 三模式自由运行且 SINGLE 不停；采集失败不发布假帧，phase=ERROR/角标 ACQ ERROR；菜单扩到 10 行、6 行滚动、ROW 顺序 V/div、Time/div、Trig mode、Trig src、Trig edge、Trig level、Pre-trig、Holdoff、Auto set、Cal；角标固定 88×10 左上角、自清理不置 s_valid=0；WaveView_DrawTriggerPos 画顶部 1px 竖线+5px 横线，先清旧再画；phase 变化触发 UiStep 重绘。默认 AUTO/50%/0 保持现状。
- 工期/验收：约 5.5 人日（M1 核心 2.5、M2 界面 1.5、M3 发布 1）；验收 AC1–AC15：SINGLE 只发布一帧并可重武装、NORMAL 无触发 seq 不增、预触发标记 0/80/160±1、Holdoff=100ms 间隔≥100ms(+1帧)、菜单 10 行/6 可见、构建 0/0、FLASH +≤3KB、RAM +≤512B、30min 长跑。
- 文档 §15 待确认关键假设：Q1 Holdoff 帧级可接受（否则转第二阶段）；Q3 NORMAL/SINGLE 取消自动电平；Q6 接受触发后最多一帧延迟/不做边采边判。评审先确认这三项。
TASK AS OF THIS BLOCK: F2 方案文档已创建并自检，等待用户评审；无未完成的代码改动。

</compacted-summary>

### system

[Compressed conversation section] — F2 交付与 ARMED 解释
- F2 实现已交付：5 个 User 文件，700 insertions/73 deletions；构建 0 错误 0 警告，826 ms；text 72,928 + data 156 = FLASH 73,084 B；baseline 70,092，增加 2,992 B（3 KiB 预算余 80 B，十进制 3,000 余 8 B）；RAM 59,704 B（bss 59,548 + data 156），增加 16 B；CCMRAM 0。
- 改动文件：User/App/Inc/ScopeMenu.h、User/App/Src/App_Scope.c、User/App/Src/ScopeMenu.c、User/View/Inc/ScopeView.h、User/View/Src/WaveView.c；F2_TRIGGER_PLAN.md 未跟踪且未改；Core/Drivers/.ioc/根 CMakeLists 未动；未新增源文件。
- F2 已实现：AUTO/NORMAL/SINGLE；pre 0/25/50% = 0/80/160 点，post=320-pre；Holdoff 0/20/50/100/200/500 ms；菜单 10 行/6 行可见/页码；触发标记 x=pre；角标 ACQ ERROR/TRIG OFF/HOLD/AUTO FREE/AUTO TRIG/NORMAL WAIT/NORMAL TRIG/NORMAL HOLD/SINGLE ARMED/SINGLE DONE；SINGLE 完成 running=0/single_done=1/phase=DONE，主界面 KEY4 重武装；NORMAL 未触发保持上一帧；AUTO 保留自动电平，NORMAL/SINGLE 不自动电平；采集失败不发布假帧，成功采集清 acq_error；Edge OFF 三模式自由运行。
- 默认参数：trig_mode=AUTO、trig_pre_idx=2（50%=160 点）、holdoff_idx=0、acq_phase=HOLD、running=0。
- ARMED 含义：已启动采集且触发条件生效，等待触发；不是已触发/已采集。内部 APP_PHASE_ARMED 是刚重新武装、下一帧未采；SINGLE 角标在 running=1 且 phase!=DONE 时都显示 SINGLE ARMED（含 WAIT）。触发后 LOCKED；SINGLE 抓一帧后 DONE 并停采；KEY4 重新 ARMED。
- 硬件未验收：stm32_doctor 报 build=true、generate=true、flash=false、debug=false、USB no-dap；另有既有 .ioc CoupleFile=true 提示，本次未改 .ioc。
- 当前用户请求（m01102）：同步更新文档内容。

### user

<system-reminder>
The available skill catalog changed. This complete catalog replaces every earlier available-skills list in this session:

<available_skills>
- `diagnose-windows-sandbox-acl`: Use on Windows for unexpected DSH sandbox access denials: workspace writes or listing fail, or an ordinarily readable path cannot be read. One bundled command inspects the path and every ancestor and repairs the ACL problems it proves in that same run. Expected confinement denials need no ACL repair.
- `office`: Create, edit, inspect, or convert Office documents, spreadsheets, and presentations through Univer and the structured univer_* tools. Load to choose the relevant workflow.
- `office-docx`: Create, read, edit, and validate Word documents (.docx) through Univer Doc Units and the structured univer_* tools.
- `office-pptx`: Create, read, edit, and validate PowerPoint presentations (.pptx) through Univer Slide Units and the structured univer_* tools.
- `office-xlsx`: Read, create, edit, and validate Excel workbooks, data, and formulas (.xlsx) through Univer Sheet Units and the structured univer_* tools.
- `official-plugins`: Check DSH’s optional plugins when the user asks how to do or use something in this app, whether it can, or says a capability is missing or should change: tools, input, thinking or title display, session search, terminals, worktrees, agent teams, desktop control, automation, access, approvals, badges or signatures, plugins or plugin sources. Not a request to develop DSH, even in its own repository: load before reading files or source. Not for ordinary tasks, quoted wishes or declined offers.
- `personalized-pages`: Plan an optional page or small tool when the user asks for a page, tab, panel, tool or interface in this app (even for one-off use), wants something to keep, revisit or update later, will keep changing data in your answer, or wants a live view of this app’s own data (Sessions, tasks, logs, workspace). Load this before reading any files or source; it says how to submit the proposal. Not for requested files or code, ordinary answers, existing-feature questions, quoted wishes or declined offers.
- `stm32-workflow`: STM32 多族（HAL 建工程 21 个单核族+WB 双核 M4；寄存器建工程 21 族）+ dsh-stm32 标准工作流：红线（自有三层文件外只写 USER CODE、.ioc 事务、烧录调试分开、Serial Wire 不能关）+ 三层工程规范（Driver/Service/App，新文件只登记 cmake/user/CMakeLists.txt）
- `univer`: Create, inspect, edit, import, export, and hand off multi-Unit .univer files through DSH tools and isolated worktrees. Use proactively for any task involving .univer files, spreadsheets or .xlsx/.csv/.tsv data, presentations or .pptx slides, .docx documents, Base databases, Board canvases, cross-Unit content, or exact Univer Facade API authoring; load this before the matching Unit skill.
- `univer-base`: Create, edit, calculate, inspect, export, and review Univer Base database Units through DSH tools and the Lite Interface. Use proactively for Base tables, fields, records, views, Formula fields, structured references, Sheet-backed external references, Base import/export, or any Base Unit task.
- `univer-board`: Create, edit, chart, inspect, and review Univer Board canvas Units through DSH tools and the Lite Interface. Use proactively for Board shapes, text, connectors, routing, images, native charts, diagrams, canvas layout, or any Board Unit task.
- `univer-cross-unit-formula`: Author, calculate, update, inspect, and verify cross-Unit formulas through DSH tools and the Lite Interface. Use proactively when a Sheet cell or formula-driven Shape in a Sheet, Doc, Slide, or Board reads a Sheet range or Base table column from another Unit in the same .univer file.
- `univer-doc`: Read, create, edit, paginate, chart, inspect, export, and review Univer Doc Units through DSH tools and the Lite Interface. Use proactively for paragraphs, rich text, lists, tasks, tables, images, charts, headers, footers, page layout, Traditional or Modern documents, docx import/export, and any Doc Unit task.
- `univer-embed`: Embed one Univer Unit inside another through DSH tools and the Lite Interface. Use proactively when a Sheet, Doc, Slide, Base, Board, dashboard, report, presentation, database, or canvas should display or interact with content from another Unit in the same .univer file.
- `univer-sheet`: Read, write, format, calculate, and verify Univer Sheet Units through DSH tools and the Lite Interface. Use proactively for spreadsheet values, formulas, ranges, tables, charts, images, formatting, validation, filters, pivots, rich text, xlsx/csv/tsv import or export, and any Sheet Unit task.
- `univer-slide`: Create, redesign, edit, inspect, lint, export, and review Univer Slide Units through DSH tools and the Lite Interface. Use proactively for presentations, slide decks, pages, SVG-authored layouts, shapes, text, images, tables, charts, transitions, pptx import/export, or any request whose deliverable is a presentation; generated pages should use univer_compile_svg and every changed page should use univer_lint.
</available_skills>

Use only names in this replacement catalog. If the user names a listed skill, or the task clearly matches its description, call the `skill` tool with the exact name before acting.
A user may also invoke a skill directly; its <skill_content> block then appears in this conversation. Follow it, and do not call the `skill` tool again for that skill.
</system-reminder>

### system

[Compressed conversation section] — 文档同步任务起点
- 用户说（m01102）：“同步更新一下文档内容吧”。目标：把已实现的 F2（AUTO/NORMAL/SINGLE、可调预触发、Holdoff、10 行菜单、触发标记/角标）同步进项目文档；不得声称硬件已验证。
- 工作区 D:\基于STM32F407ZGT6的简易示波器；file policy danger-full-access。此前 F2 代码已实现并构建 0 错误/0 警告：FLASH 73,084 B（text 72,928 + data 156，6.97% of 1 MB），RAM 59,704 B（bss 59,548 + data 156，45.55% of 128 KB），CCMRAM 0；较 baseline 70,092/59,688 增加 +2,992 B/+16 B。5 个 User 文件：User/App/Inc/ScopeMenu.h、User/App/Src/App_Scope.c、User/App/Src/ScopeMenu.c、User/View/Inc/ScopeView.h、User/View/Src/ScopeView.h（实为 WaveView.c）；Core/Drivers/.ioc/根 CMakeLists 未动；硬件未验收。
- 文档更新范围：README、PROJECT_SPEC、LCD_UI_DESIGN、CONTROLS、HARDWARE_FEATURE_ROADMAP、INTERVIEW_QA、TROUBLESHOOTING、F2_TRIGGER_PLAN；不改 CSV_TOOL_DESIGN、FRONTEND_BIAS_DESIGN、节点对应、handoff。
Open objectives: 同步更新项目文档（m01102，未完成）。

[Compressed conversation section] — F2 功能解释（已交付）
- 用户（m01375）要求简单解释本次添加的所有功能及其在硬件实物上的表现。已用中文答复，未改代码。
- 答复覆盖：AUTO/NORMAL/SINGLE 三种模式；预触发 0/25/50% = 0/80/160 点、触发点在第 0/80/160 列；Holdoff 0/20/50/100/200/500 ms 及帧级量化；10 行菜单/6 行可见/页码；绿色触发位置标记与 10 种状态角标；KEY4 在 SINGLE 等待时是停止、DONE 后是重新武装；Edge=OFF 时三模式自由运行且 SINGLE 不停；NORMAL 等触发时仍后台采集但不发布；SINGLE DONE 才真正停采；资源 +2,992 B FLASH/+16 B RAM，未上板。
- 已读码确认角标映射（User/App/Src/App_Scope.c:904-967）：ACQ ERROR 红；TRIG OFF 灰；running=0 且 phase!=DONE -> HOLD 琥珀；AUTO phase LOCKED 或 HOLDOFF -> AUTO TRIG 绿，否则 AUTO FREE 灰；NORMAL HOLDOFF -> NORMAL HOLD 琥珀，LOCKED -> NORMAL TRIG 绿，否则 NORMAL WAIT 琥珀；SINGLE phase DONE -> SINGLE DONE 绿；running!=0 -> SINGLE ARMED 琥珀；否则 HOLD。注意 AUTO 在 Holdoff 期间仍显示 AUTO TRIG，不是 HOLD。
- App_TriggerPolicyStep（App_Scope.c:499-576）：Edge OFF 时 phase=WAIT、发布 OFF、SINGLE 也继续；found && !holdoff 时 SINGLE 置 running=0/single_done=1/holdoff_until=0/phase=DONE 并发布 LOCKED；AUTO/NORMAL 设置 holdoff_until 与 HOLDOFF/LOCKED 并发布 LOCKED；AUTO 无触发且无 holdoff 发布 MISSING，有 holdoff 则不发布；NORMAL/SINGLE 无触发不发布。
- App_ToggleRun（App_Scope.c:473-495）：running=1 时置 0、清 single_done/holdoff/error、phase=HOLD；running=0 时置 1、清同组、phase=ARMED。故 SINGLE 等待时按 KEY4 是停止，DONE 后按 KEY4 是重新武装。

### user

<system-reminder>
The following information describes your current session. It replaces earlier versions of this context, including any retained in conversation summaries.

Current working directory: "D:\\基于STM32F407ZGT6的简易示波器".

Current DSH file policy: read-only. Any available operation enforced by the DSH file sandbox cannot modify files in the standing mode. Do not refuse a required modification from this policy alone: try an available tool normally and follow any denial and escalation guidance it returns.

Approval prompts are enabled in this session: operations that require approval may ask through the configured answerers; without an available answerer, the request fails closed.

You are the root agent. Your name is "lead".

To message other agents, use send_message({ agent: "<agent-name>", message: "..." }).
Use list_agents({}) to find your collaborator agents and their names.

Current DeepSeek Harness implementation checkout: "D:\\DeepSeek Harness\\resources\\app.asar\\dsh\\".

Current DeepSeek Harness Web GUI URL: "http://127.0.0.1:49480".
</system-reminder>

有个bug，在single模式下，捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度确实变化了，但是波形区的波形并没有真的改变

### system

[Compressed conversation section] — SINGLE 下改时基波形不更新的 bug 诊断
- 用户报 bug（m01387，原话要点）：SINGLE 模式捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度变化了，但波形区波形没有真的改变。
- 根因已确认，不是 WaveView 刷新失败，而是“待生效时基”和“屏幕上冻结的旧帧”被混在一起：
  - User/App/Src/App_Scope.c:1232-1277 的 App_HandleMain 中，编码器2（:1270-1275）执行 s_st.tdiv_idx = App_ClampStep(...)、App_Timebase()、redraw=1；编码器1 的垂直档位会通过 WaveView 的 vdiv 立即重绘，时基没有对应重绘路径。
  - App_Timebase（App_Scope.c:321-352）立即重算 want=40,000,000/k_tdiv_us[idx]，夹到 ADC_DRV_RATE_MIN/MAX，调用 ADC_Drv_SetSampleRate，并写 s_st.sps、s_st.tdiv_us、s_st.rate_limited。它改的是下一次采集的速率，不会重采当前帧。
  - SINGLE 命中时 App_TriggerPolicyStep（App_Scope.c:520-531）置 s_st.running=0、single_done=1、acq_phase=DONE，然后发布 LOCKED 帧；App_Scope_AcqStep（App_Scope.c:1694-1705）看到 running=0 且 phase=DONE 直接 return 0，:1708 的 single_done 也直接 return，所以之后没有新帧。
  - 屏幕波形来自 s_view 的最后一帧 320 点；WaveView 只按采样点序号映射到像素，WaveView_Data 没有 tdiv 字段，因此改 s_st.tdiv 不可能改变已冻结波形的横向比例。
  - App_DrawBars（App_Scope.c:826-854）把状态栏（用户说的参数栏）的 sb.tdiv_us 设为 s_st.tdiv_us、sb.sample_rate 设为 s_st.sps，所以顶部时间/div 和采样率会立刻变；测量值仍来自 s_view.meas。App_DrawMenu（App_Scope.c:1057）显示 k_tdiv_us[s_st.tdiv_idx] 的待生效值。三者口径不一致，SINGLE 冻帧时最明显；HOLD 下同样存在，只是 SINGLE 更容易被看到。
- 修复方向（尚未实施）：把“显示时基”与“待生效设置”分开。状态栏的时间/div 和采样率改用当前显示帧的 s_view.sps（无帧时回退 s_st.sps），菜单继续显示待生效值；这样冻帧和状态栏一致，转动编码器只改变下一次采集的时基。可考虑在状态栏加一个 pending 标记，避免用户觉得编码器没反应。没有选择“对已冻结 320 点做水平缩放/强制重采”：前者没有足够数据、会伪造时间轴，后者会破坏 SINGLE 只抓一帧的语义。
- 当前文件策略为 read-only；本轮只读码，未改文件、未构建。下一步：实现显示时基修复（可能加 rate_limited 同步）、构建验证，并向用户解释“SINGLE 停采后改时基只影响下一次采集”。
Open objectives: 修复 SINGLE 模式下改 Time/div 后状态栏变化而波形不更新的 bug（m01387，未完成）。

### assistant

_reasoning_: No spec. We need reason fix.

Let's inspect UI flow: `App_Scope_UiStep` calls `App_HandleMain` then `App_PullFrame`; if encoder2 changed, `redraw=1`, `s_draw_pending=1`; `App_DrawWave` uses s_view (last frame) but `WaveView_Data` likely only vdiv, trig, no tdiv. So waveform pixels don't depend on tdiv at all; it always maps 320 samples to width. ParamBar uses current tdiv. That's the mismatch. In AUTO/RUN, next frame arrives, so parameter bar updated one frame ahead; acceptable. In HOLD/SINGLE DONE, mismatch persists.

What should "fix" be? Need decide based on product semantics. A user in SINGLE DONE rotates timebase: likely expects either:
- waveform zooms/stretches to new timebase (like a scope horizontal zoom), or
- waveform remains but parameter bar stays at captured timebase, with a hint that new setting applies after rearm.

The simplest and least misleading is: **do not change the displayed frame's timebase label until a new frame is published**. Parameter bar should reflect `s_view.sps` (the frame's sample rate), not the pending setting. Then rotating encoder2 in HOLD/SINGLE DONE changes the setting internally but the bar remains old; when rearmed/new frame, bar updates. But user says "参数栏...变化了，但是波形...没有改变" — if bar didn't change, it would be consistent (though no feedback). But they might expect changing timebase to change waveform. Is "parameter bar stays old" a satisfying fix? It fixes inconsistency but makes encoder feel dead in SINGLE DONE. We could show a hint/badge? There is `HOLD` badge; no pending indicator. Maybe okay: while stopped, settings changes don't affect displayed data; only after RUN/new trigger. But for timebase, unlike vdiv, vdiv changes waveform scaling immediately because WaveView uses vdiv; timebase doesn't because it only affects acquisition. Actually vertical vdiv in HOLD changes waveform immediately (WaveView scales to vdiv), which is a zoom of stored data, while timebase doesn't. That's inconsistent in the other direction. In a real scope, vertical and horizontal zoom in STOP both rescale stored data. Our timebase cannot because data is 320 points, but you can rescale horizontally (zoom) by drawing the same 320 points across a different time span? Wait: The 320 points represent a time span = 320 / sps_old. If you change time/div to a new value, a true scope would display a different time window from stored data. But with only 320 points, you could display the same 320 points stretched to a new time/div (each sample now represents a different time interval) — that's not a true zoom; it changes the time axis falsely. Alternatively, you can show fewer/more samples from the 640-point raw buffer: for faster time/div, show 320 samples from a 320-sample window (zoom in); for slower, need interpolate/duplicate to fill 320 points (zoom out). That's doable. But the acquired frame was captured at old sps; you can't change the actual sample rate of stored data; but you can resample the 640-point record to a new display timebase. A real scope's "horizontal zoom" does exactly that from a long memory. With 640 points, you can zoom in by showing subset, zoom out with interpolation until data exhausted; beyond that, blank/duplicate. This is more work and changes semantics.

Maybe simpler: **on timebase change in SINGLE DONE/HOLD, clear the frozen single result and rearm**, so next trigger captures at new timebase. But if no trigger, old frame remains. Could invalidate waveform and show "WAIT" message, so no false waveform. Then parameter bar and waveform not contradictory because old waveform removed. On hardware, rotating timebase would blank the waveform (or show "WAIT FOR TRIGGER") and set `SINGLE ARMED`/`NORMAL WAIT`; next trigger updates. That is a common behavior? In SINGLE mode, changing time/div often re-arms and clears. In HOLD, changing time/div might clear and wait; but user may not want lose capture. Hmm.

Need determine likely intended from code architecture. `App_TriggerRearm()` exists for mode/pre/holdoff changes and "doesn't change running". It does not invalidate old frame. If we call it on timebase change, in SINGLE DONE:
- running=0, single_done cleared, phase=HOLD. Badge HOLD (not SINGLE DONE), old frame remains with its marker; param bar new. Still mismatch. If running=1, phase=ARMED; next frame at new sps; old frame until then. Mismatch transient. Not enough.
- Also clearing SINGLE DONE on timebase change is arguably correct: the single capture is no longer at the selected timebase. But old frame remains; maybe mark it stale.

Could also **not change parameter bar** when `running==0`/`SINGLE DONE`; i.e., defer `App_Timebase`'s visible tdiv. But `App_Timebase` calls `ADC_Drv_SetSampleRate` immediately, changing hardware sample rate; `s_st.sps` updates, `s_st.tdiv_us` updates, ParamBar uses tdiv. To defer, we'd need separate pending vs active. Current `s_st.tdiv_idx` is both setting and active. Could add `display_tdiv_us` from s_view.sps for ParamBar in HOLD. Simpler: `App_DrawBars` use `s_view.sps`? But on initial no frame, use s_st. `ParamBar` shows `k_tdiv_us[s_st.tdiv_idx]`; could compute from `s_view.sps` when `s_view.seq != 0` and not running? But after a new frame in RUN, `s_view.sps` is frame's sps, so always accurate; during one-frame latency, param bar would lag setting by one frame, which is arguably correct. In HOLD/SINGLE, it stays at captured frame. That fixes mismatch without changing behavior. But user may still say "turning encoder does nothing visible"; yet parameter bar would not change, so it's clear the displayed frame is old; but no feedback of pending setting. Could show a small "PENDING" or "PRESS KEY4" but not necessary.

Alternatively, use `s_view.sps` for ParamBar always. That is a clean fix: parameter bar describes the displayed frame. But the timebase setting is still changed; user might not see it until rearm. In AUTO/RUN, one frame later. In SINGLE DONE, it won't change until KEY4 + new trigger. This matches "displayed data at old timebase". But is that what user expects? They reported bug likely because they want waveform to reflect new timebase; if parameter bar stops changing, they'd still see no waveform change, but at least no contradiction. They might expect the waveform to zoom. Need maybe ask clarifying? But we can diagnose and propose fix options. The instruction says "发现不可行或更优做法先暂停说明，不自行改方向" from earlier F2 implementation request, but that was for implementation. Now user reports bug; likely wants fix. We need perhaps investigate and propose. Could implement a fix and explain. But file policy read-only; we can still attempt edit and approval.

Let's think what a good UX for SINGLE DONE horizontal setting is. In many scopes, after STOP/SINGLE, horizontal time/div can still change the displayed trace by zooming the acquired memory (if memory supports). If not, it may be locked; changing time/div re-arms. Our scope has 640-point frame; no long memory. A true timebase change after capture cannot be represented without resampling. So the honest behavior is: **the displayed frame is fixed at its captured timebase; changing Time/div only affects the next acquisition**. Therefore parameter bar should either show active frame timebase (and a "pending" indicator), or the old frame should be discarded and replaced with "waiting" so no misleading waveform. Which is better? I'd choose: in stopped state (HOLD or SINGLE DONE), changing Time/div should **not** silently alter the parameter bar while showing old data. Instead:
- Keep parameter bar showing the captured frame's timebase until a new frame.
- Optionally show a "PENDING" hint? Could add "TIME SET" badge? Too much.
- If user wants new timebase, press KEY4 (SINGLE DONE) or KEY4 to run (HOLD); then new frame at new setting.

But user explicitly says "参数栏显示的横轴单格时间长度确实变化了，但是波形区的波形并没有真的改变" — the bug is the mismatch. The minimal fix is to make parameter bar lag/reflect the displayed frame. But would they consider that satisfying? They might ask "I turn encoder and nothing changes" — but that's true because stopped. We can explain. However, in HOLD mode, changing timebase currently also changes param bar but not waveform; this bug is broader. Fix both by displaying frame's timebase.

But maybe there is a more user-friendly fix: when Time/div changes while stopped/SINGLE DONE, **re-render the captured 320 points with horizontal interpolation** so the waveform stretches/compresses to the new timebase. Let's analyze feasibility and correctness:
- `s_view` has 320 points spanning `320 / old_sps` seconds. If new tdiv faster (new sps higher), a 320-pixel window at new timebase spans `320 / new_sps` seconds, which is a subset of the old record. We can take a centered (or trigger-centered) subset of `s_view` and display 320 points; but `s_view` already has trigger at column P. To keep trigger at P, take from source around P. For new timebase, number of old samples covering new window = 320 * old_sps / new_sps. If new_sps > old_sps (faster timebase), this is <320; we can select every Nth old sample or linear interpolate. If new_sps < old_sps (slower), window is larger than old record; need extrapolate/duplicate; data doesn't cover it. Could display old record stretched to fill, but time axis then implies a longer span than captured; misleading. A real scope with limited memory would not be able to show more time than captured; it might show blank edges. Too much.
- Alternatively, re-acquire in background at new timebase even in SINGLE DONE? That destroys single-shot semantics, and no trigger guaranteed.
- Or save raw 640 samples and re-run `App_ResampleWindow` with new pre/timebase? Same issue.

Thus deferring display is honest.

But maybe `WaveView` horizontal axis is not actually tied to tdiv at all because it always maps 320 samples to 320 px. Even if we re-render, the time axis is just 10 divisions across 320 px; changing tdiv only changes parameter bar, not sample mapping. So any "zoom" would require resampling. Yes.

Maybe the intended fix is simpler: **when timebase changes, if not running or single done, just don't update s_st.tdiv_us until acquisition**. But the hardware ADC sample rate changes immediately; if user then presses KEY4, new capture uses new rate; but the old frame remains. Parameter bar should remain old. We can add `display_tdiv_us`/`display_sps` fields or use `s_view.sps`.

Let's inspect `App_DrawBars` and `StatusBar` use `s_st.sps`, and `ParamBar` use `k_tdiv_us`. `s_view.sps` is copied in `App_PullFrame`. Could change param bar to use `s_view.sps` when a frame exists. But `App_DrawBars` might be called before first frame; fallback. `s_view` is UI copy, protected? `App_DrawBars` runs in UI task; `s_view` only UI. Good. `App_DrawBars` probably has `s_view.seq`? Need read 820-870. Also `App_DrawMenu` uses `k_tdiv_us[s_st.tdiv_idx]`, so menu should show pending setting (that's correct; user is changing it). Parameter bar should show displayed frame's timebase. But if the user changes timebase while running, parameter bar would lag one frame (20 ms), acceptable. If they change in HOLD, it stays old until next acquisition. If they change in SINGLE DONE, stays old until rearm and new trigger. That is consistent.

But is `s_view.sps` always set? `App_PullFrame` copies if new seq; after F2, `s_view.sps` set. `App_DrawBars` maybe called at init before any frame; s_view zero. Use `if (s_view.seq != 0) tdiv = APP_SPS_NUM / s_view.sps; else current`. But `s_view` is static and UI; `App_DrawBars` might be called from init after `WaveView_DrawMessage`? It can use `s_have_frame`? We can use `s_view.seq`. The `Scope_Frame` has `sps`; `s_view.sps` copied. Or `s_frame.sps` under lock. Simpler use `s_view.sps` if nonzero. Need ensure `s_view.sps` is sample rate of displayed frame, yes.

But "waveform not change" remains: in SINGLE DONE, after rotating encoder, param bar would not change either. The user might see no feedback; but that's semantically correct. Maybe we can add a small "TIME PENDING" indicator? Not necessary for bug fix. Could add badge? The badge is already crowded. Could perhaps update `StatusBar` mode? No.

Alternative user-friendly behavior: **whenever timebase changes, if SINGLE DONE, automatically re-arm (clear done, running maybe stay 0?) and show `SINGLE ARMED`?** But running=0; to rearm you need running=1. If auto rearm running=1, then it starts acquiring immediately at new timebase, but no trigger; screen stays old frame, badge SINGLE ARMED; parameter bar new. Still mismatch until trigger. If no trigger, old frame remains indefinitely; worse.
- Could clear old waveform and show "WAIT" on timebase change; then no mismatch, and encoder feels responsive (screen blanks). But losing the single capture on a mere timebase change is bad? Maybe expected: changing timebase invalidates capture. A scope often clears capture when time/div changes in STOP? Not necessarily; many scopes keep it and zoom. Hmm.

Need inspect how F2 design expects stopped settings. `App_HandleMain` changes vdiv while HOLD and waveform re-renders (vertical scaling); timebase doesn't. The bug might be known and fix should specifically handle SINGLE: after single capture, timebase changes should not change param bar or should re-arm. What does user likely want? They might be testing and noticed the parameter bar says 500 µs/div but waveform still old 1 ms/div; they consider it a bug. A robust fix: **make the parameter bar reflect the frame that is actually on screen**, and add a small hint (maybe `HOLD` badge already indicates stopped). Then no false claim. We can explain that changing timebase while stopped only affects next capture. But they may then ask "why doesn't rotating encoder do anything?" We could also choose to **apply timebase changes only when running** and ignore/queue? Hmm.

Maybe there is another bug: In SINGLE DONE, `App_Timebase()` changes sample rate, and `App_TriggerRearm()` might be called? No. If `App_Timebase()` changes `s_st.sps`, `App_DrawBars` uses `s_st.sps`, so status bar sample rate changes too. Parameter bar time/div changes. Waveform old. Yes.

Could fix by calling `App_TriggerRearm()` on timebase change and setting `single_done=0`; then badge HOLD instead of SINGLE DONE, but old frame remains. Not enough.

Maybe the right fix is to **re-capture immediately in SINGLE DONE when timebase changes**, treating the setting change as a new arm? In SINGLE mode, that would acquire a new frame at new timebase without a new trigger? The current single semantics says only first trigger after arm. If we re-run a capture, we'd need wait for trigger; could display old frame until new trigger. The parameter bar would be new, old waveform old; mismatch remains until trigger. Unless we clear the waveform. If we clear and show "SINGLE ARMED" on setting change, then it's clear. Is that desirable? Changing timebase after a single capture likely means user wants a new acquisition at new speed; clearing old frame is acceptable but maybe surprising. Many scopes require pressing RUN again. Hmm.

Let's inspect user's exact words: "在single模式下，捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度确实变化了，但是波形区的波形并没有真的改变". They don't explicitly say expected waveform to change; they say parameter bar changes but waveform doesn't. They likely expect consistency: either both change or neither. As a bug report, they might want the waveform to reflect new timebase. If we answer "this is expected; timebase only affects next capture" that's not fixing. They said "有个bug" — likely want fix. Need decide.

Could implement **horizontal zoom of the captured frame** in software. Is it feasible with existing data? Let's examine `s_view` only 320 points, but `s_mv1/s_mv2` 640 points still hold the last captured frame. The trigger index is not stored in `Scope_Frame` except `trig_x` (output column). The original trigger index/frac is not stored; `App_ResampleWindow` overwrote s_mv1/s_mv2 in place, losing raw ordering? It writes output 0..319 using source index index-pre+i. Source a ranges from index-pre to index-pre+319. Since it writes in place, for i>a? Let's see if pre=160, index>=160; a=index-160+i. For i=0, a=index-160; write s_mv[0] = source at a. Since a>=0. For i=160, a=index; write s_mv[160] = source at index. This overwrites source at index, which may be needed later for i>160? For i=161, a=index+1; not overwritten yet. For i=0..319, a=index-160..index+159. Writing position i; source a = i + (index-160). If a < i? For i > index-160, a > i, so source ahead; never overwritten before read. Safe. After resample, s_mv1[0..319] contains display window; s_mv1[320..639] still raw old data (not overwritten? Actually only 0..319 written; 320..639 remain raw). The display window is 320 points. So we have 320-point resampled frame, not full raw. Can we re-render at new timebase? Only 320 points; zoom in possible by subset, zoom out by interpolation/duplication; but no more data. Trigger at column P. For new timebase faster, use subset around P; for slower, duplicate/interpolate. But the display would be a zoom of the captured 320-point record, not a new acquisition. A real scope with 320-point memory could do this. But the information is limited; zooming out will show a stretched trace, which is technically the same data over a longer time (but sample rate implied wrong). For a single capture, horizontal zoom is useful. But implementing resampling on UI from 320 points to 320 points is possible. However, the user likely doesn't expect this complexity; also the code has no tdiv in WaveView, and adding it would be a new feature beyond bug fix.
- More importantly, in SINGLE DONE, the data is **already decimated/aliased** at old sample rate. Zooming in (faster timebase) would show original sample spacing but not more detail; still okay. Zooming out would show fewer details; but no new data. A real scope would show "no data" beyond capture; our interpolation would fabricate. Not ideal.

What about **freeze parameter bar** as the fix. That's honest and minimal. But is it enough to call "bug fixed"? The user might respond "but I want the waveform to change". We could explain: because SINGLE has stopped acquisition, changing Time/div only changes the next capture; the current frame is at the old timebase. To make that obvious, keep the parameter bar at the displayed frame's timebase. That is a legitimate bug fix: remove contradictory UI. They can rearm to capture at new timebase. But then how do they see the selected new timebase before rearming? The menu shows it; or when they press KEY4 and new frame arrives. In HOLD, same. Is that acceptable UX? Maybe add a "PENDING" hint in the status bar or parameter bar. Could show a small `*` next to timebase, or badge `TIME SET`? Too much. Could show timebase in menu only. Hmm.

Alternative: **only allow timebase change when running; in SINGLE DONE/HOLD, ignore encoder2** and perhaps beep? Then parameter bar doesn't change, waveform doesn't; no contradiction. But user gets no feedback, and can't preset timebase before running. Not good.

Alternative: **when timebase changes in SINGLE DONE/HOLD, clear the displayed frame and show a message "TIME/div SET - PRESS KEY4"**, so no old waveform with new timebase. Then parameter bar new, waveform blank/message. This is consistent and gives feedback. But loses old capture; maybe acceptable? In HOLD, if you change timebase, losing frozen waveform is bad for analysis. In SINGLE DONE, losing single capture on timebase tweak is bad. Not ideal.

Alternative: **when timebase changes in SINGLE DONE, re-render the old frame at new timebase by horizontal scaling** (simple stretch of 320 points) and keep `trig_x`? This makes waveform visually change, satisfying user, but time axis is wrong relative to actual sample rate; however, if you treat the 320 stored points as a fixed record and change time/div, you are effectively zooming; the time axis is correct for a zoom of the record? Let's think: A 320-point record at 40 kSa/s spans 8 ms. If you change tdiv to 500 µs/div, full screen 10 div = 5 ms. The stored record spans 8 ms; you should show a 5 ms subset (zoom in), not stretch 8 ms to 5 ms. If you just stretch, you claim 8 ms of data fits 5 ms, wrong. If you take subset, waveform changes and is correct for the subset. For slower tdiv (2 ms/div = 20 ms), stored 8 ms doesn't fill screen; you'd need blank or duplicate. Not trivial but doable for zoom-in only. The user might rotate both directions.
- The scope's horizontal axis has 10 divisions but 320 pixels = 32 px/div, not 40? Wait `APP_SPS_NUM=40,000,000`, tdiv_us; formula sample rate = 40 / tdiv; 320 points / 40 per div = 8 divisions, not 10. Hmm 320 px / 40 px/div = 8 divisions. Maybe waveform area 320 px but grid 8 divisions? Need not.
- Real scope could re-acquire at new rate; simpler.

What does the project do for vertical vdiv in HOLD? `WaveView` uses vdiv to scale the same 320 points, so it's a vertical zoom. That's correct because ADC codes map to mV; changing vdiv only changes display scaling, not data. Horizontal timebase is different: changing tdiv changes sample rate and time span; cannot rescale without resampling.

Maybe the cleanest fix aligned with architecture: **parameter bar should use the timebase of the last published frame (`s_view.sps`), not the pending setting**, and when the user changes timebase while running, it updates as soon as the new frame is published. While stopped, the frame and bar stay consistent. This is exactly "display reflects data". I think this is the correct minimal fix. But the user might expect the waveform to change; we can explain why it can't in SINGLE/HOLD and that the bar now honestly reflects the captured frame. We could also add a pending marker to menu (the menu already shows new value). This is likely acceptable.

But wait: `App_Timebase()` also calls `ADC_Drv_SetSampleRate` immediately. In SINGLE DONE, this changes the hardware timer sample rate even though no acquisition. When user presses KEY4, new frame uses new rate. That's fine. But `App_DrawBars` status bar sample rate uses `s_st.sps` (pending), so status bar `sample_rate` changes while waveform old. Need change both parameter bar and status bar to frame's sps. `App_DrawBars` uses `sb.sample_rate = s_st.sps`; `ParamBar` uses `k_tdiv_us[s_st.tdiv_idx]`. We can create display-timebase from `s_view.sps`. If no frame, use s_st. Also measurement values in ParamBar are from displayed frame; `s_view.meas` already. So using s_view.sps is consistent. `StatusBar` sample rate likewise should show frame's sps. `mi.tdiv_us` in menu should remain pending setting (menu is settings, not display). Good.

But if user changes tdiv while running, `s_view` still old until next frame; parameter bar lags one frame (20 ms). That's fine. However, if `s_view.seq` is 0 (no frame), use s_st. If `s_view.sps` is 0, fallback.
- `App_DrawBars` is called from UI; `s_view` is static. Need `s_view.seq`? `App_PullFrame` only copies when new frame; `s_view` initially zero. `s_view.sps` zero. Use if `s_view.sps != 0`.
- `tdiv_us` derived `APP_SPS_NUM / s_view.sps`; but actual tdiv may be clamped/rounded. `s_st.tdiv_us` already computed from actual sps in `App_Timebase`; but `s_view` has sps. Derive is fine. Or add `tdiv_us` to `Scope_Frame` for exact. There is already `sps`; formula uses integer division; same. Could use `APP_SPS_NUM / s_view.sps`. At 1 kSa/s, 40,000,000/1000 = 40,000 us. Good. At 40 kSa/s = 1000 us. Good.
- `App_DrawBars` likely sets `sb.sample_rate = s_st.sps`; change to display sps.
- `ParamBar` info `mi.tdiv_us = k_tdiv_us[s_st.tdiv_idx]`; change to `APP_SPS_NUM / display_sps`.
- Need ensure when new frame is published at new timebase, `s_view.sps` updates; yes.
- But when `App_Timebase` changes sample rate and no new frame, `s_st.sps` changes; display remains. Good.
- If user changes tdiv in HOLD then presses KEY4 and no trigger in NORMAL, no new frame; bar stays old; menu shows new setting. Correct: no new data at new timebase.
- If AUTO free-runs, new frame publishes quickly; bar updates.

Would this fix the specific complaint? The parameter bar would no longer change, so no contradiction. But the user might say "then encoder2 seems not working in SINGLE DONE"; we can explain it changes the next capture, shown in menu. Could add a tiny "pending" indication. Maybe we can show timebase in parameter bar with an asterisk when pending? ParamBar width limited; no. Or status bar "TIME SET" not needed.
- Could add a `PENDING` badge? Badge is fixed 74 px; no.
- Could show `TIME` label? no.

Maybe a better UX: **when timebase is changed while stopped, immediately update the waveform by re-acquiring a new frame at the new timebase** (not necessarily requiring trigger?) In SINGLE DONE, if we re-acquire without trigger, we break single semantics. But we could treat timebase change as a new acquisition request: set `single_done=0`, `running=1` (rearm), and then wait for a trigger. The old waveform would remain until trigger; parameter bar new; mismatch persists. Unless we clear old waveform and show `SINGLE ARMED`; then no mismatch, but user loses old frame. Which is more expected? Maybe not.

Maybe use **double buffering of frame timebase**: keep old frame displayed, parameter bar old; upon new trigger, both update. That's the honest fix. I lean to this.

But let's think of "bug" severity and user expectation. They rotated encoder2 after capture. If parameter bar no longer changes, they might think encoder2 broken. We can mitigate by showing the new setting in the menu only; but on main screen, no indication. Is there a way to show "pending" without clutter? Could flash the timebase value or add `*` suffix in ParamBar when `s_st.tdiv_idx` differs from displayed frame. For example `1.00ms*` or `1.00ms (SET)`. The parameter bar has limited space; `ParamBar` draws time/div maybe "1.00ms" at x? Could append `*` and a note? No note. A trailing `*` is a common "pending" indicator; we could add it while stopped. But user asked bug fix, adding indicator may be extra.
- Or use the badge: when `running==0 && timebase pending`, badge could show `TIME SET` instead of `HOLD`, but then lose HOLD/SINGLE DONE; not good.
- Could show `PENDING` in status bar? No.

Alternatively, **update the captured frame's displayed timebase by re-rendering only the horizontal grid/parameter bar; keep waveform same** and label it as captured at old time. That is exactly keeping bar old.

Need perhaps inspect `ParamBar` code and `App_DrawBars` to see feasibility. Also see if `s_view.sps` is available and used. Read 820-870 and ParamBar.
<!-- /reasoning -->

`run_code(call_00_2TRrbI4YJg9Lv1Jy20k87351)` args: {"code":"// plan: inspect parameter/status bar data sources for displayed-frame timebase\nconst r = await tools.ops_read_files({ files: [\n  { path: \"User/App/Src/App_Scope.c\", offset: 820, limit: 55 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 1048, limit: 20 },\n  { path: \"User/View/Src/ParamBar.c\", offset: 1, limit: 120 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== ${it.path} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nreturn \"ok\";\n","description":"Inspect bar data sources"}

### tool

`run_code(call_00_2TRrbI4YJg9Lv1Jy20k87351)` → 
== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c ==
820: }
821: 
822: /* ------------------------------------------------------------------ */
823: /* 绘制                                                                */
824: /* ------------------------------------------------------------------ */
825: 
826: static void App_DrawBars(void)
827: {
828:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
829:     static uint8_t        s_sb_valid;
830: 
831:     StatusBar_Info sb;
832:     ParamBar_Info  pb;
833: 
834:     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
835:     (void)memset(&sb, 0, sizeof(sb));
836: 
837:     sb.channel      = s_st.measure_ch;
838:     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
839:     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
840:     sb.tdiv_us      = s_st.tdiv_us;
841:     sb.sample_rate  = s_st.sps;
842:     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
843:     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
844:     sb.running      = s_st.running;
845:     sb.rate_limited = s_st.rate_limited;
846:     sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
847: 
848:     /* 状态栏内容在多数帧里不变，整条重画要 14 KB，值得跳过 */
849:     if ((s_sb_valid == 0U) || (memcmp(&s_sb_prev, &sb, sizeof(sb)) != 0))
850:     {
851:         StatusBar_Draw(&sb);
852:         s_sb_prev  = sb;
853:         s_sb_valid = 1U;
854:     }
855: 
856:     pb.channel   = s_st.measure_ch;
857:     /* 暂停(HOLD)时保留最后一帧的测量值：大多数示波器都是这样，
858:        波形冻结住、数值也跟着冻结，方便读数。只看是否采到过数据。
859:        两路的测量结果随同一帧发布，所以 HOLD 时按 KEY1 切通道，
860:        参数栏会立刻换成另一路在最后一帧上的结果，不会停在旧通道。 */
861:     if (s_view.seq != 0U)
862:     {
863:         const Measure_Result *m = &s_view.meas[(s_st.measure_ch == 1U) ? 0U : 1U];
864: 
865:         pb.valid     = m->valid;
866:         pb.freq_mhz  = m->freq_mhz;
867:         pb.period_us = m->period_us;
868:         pb.vpp_mv    = m->vpp_mv;
869:         pb.rms_mv    = m->rms_mv;
870:         pb.mean_mv   = m->mean_mv;
871:     }
872:     else
873:     {
874:         pb.valid     = 0U;

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c ==
1048: 
1049:     if (pre_idx >= APP_PRE_COUNT)
1050:     {
1051:         pre_idx = (uint8_t)(APP_PRE_COUNT - 1U);
1052:     }
1053: 
1054:     mi.sel          = s_st.menu_sel;
1055:     mi.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
1056:     mi.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
1057:     mi.tdiv_us      = k_tdiv_us[s_st.tdiv_idx];
1058:     mi.trig_mode    = s_st.trig_mode;
1059:     mi.trig_pre     = k_pre_pct[pre_idx];
1060:     mi.holdoff_ms   = App_HoldoffMs();
1061:     mi.trig_src     = s_st.trig_src;
1062:     mi.trig_edge    = (Trigger_Edge)s_st.trig_edge;
1063:     mi.trig_level_mv = s_st.trig_level_mv;
1064:     mi.measure_ch    = s_st.measure_ch;
1065:     ScopeMenu_Draw(&mi);
1066: }
1067: 

== D:\基于STM32F407ZGT6的简易示波器\User\View\Src\ParamBar.c ==
1: /**
2:   * @file    ParamBar.c
3:   * @brief   参数栏绘制（320 x 28）
4:   *
5:   * 显示内容（从左到右）
6:   * -------------------
7:   *   F 1.00kHz | T 1.00ms | Vpp 3.30V | RMS 1.17V | DC 1.65V
8:   *
9:   * 数值全部以整数定点传入：
10:   *   freq_mhz  —— 频率，单位 0.001 Hz
11:   *   period_us —— 周期，单位 us
12:   *   vpp/rms/mean —— 电压，单位 mV
13:   * 这样 View 层不需要浮点，也不必打开 printf 的浮点支持。
14:   *
15:   * 刷新策略
16:   * --------
17:   * 整条底板重画要 320 x 28 x 2 = 17.9 KB，在 21 Mbit/s 的 SPI 上就是 6.8 ms，
18:   * 而参数栏每帧真正变的通常只有一两个字段。所以这里做字段级增量：
19:   *   - 每个字段先格式化成字符串，与上一帧比较，相同就整块跳过；
20:   *   - 内容变了才重画该字段，并把新文字没盖到的尾巴用背景色清干净。
21:   */
22: 
23: #include "ScopeView.h"
24: 
25: #include <stdio.h>
26: #include <string.h>
27: 
28: /* 参数栏文字基线：28 px 高、字高 9 px，居中偏移 9 */
29: #define PARAM_TEXT_Y    ((uint16_t)(VIEW_PARAM_Y + ((VIEW_PARAM_H - FONT_SMALL_HEIGHT) / 2U)))
30: 
31: #define PARAM_X_F       4U
32: #define PARAM_X_T       66U
33: #define PARAM_X_VPP     128U
34: #define PARAM_X_RMS     190U
35: #define PARAM_X_DC      252U
36: 
37: #define PARAM_FIELDS    5U
38: #define PARAM_TEXT_MAX  20U
39: 
40: /* 频率：mHz 输入 -> "1.00kHz" / "500Hz" / "---" */
41: static void Param_FormatFreq(int32_t freq_mhz, char *buf, size_t n)
42: {
43:     if (freq_mhz <= 0)
44:     {
45:         (void)snprintf(buf, n, "---");
46:     }
47:     else if (freq_mhz >= 1000000)
48:     {
49:         (void)snprintf(buf, n, "%ld.%02ldkHz",
50:                        (long)(freq_mhz / 1000000),
51:                        (long)((freq_mhz % 1000000) / 10000));
52:     }
53:     else if (freq_mhz >= 1000)
54:     {
55:         (void)snprintf(buf, n, "%ldHz", (long)(freq_mhz / 1000));
56:     }
57:     else
58:     {
59:         (void)snprintf(buf, n, "%ldmHz", (long)freq_mhz);
60:     }
61: }
62: 
63: /* 周期：us 输入 -> "1.00ms" / "200us" / "---" */
64: static void Param_FormatPeriod(int32_t period_us, char *buf, size_t n)
65: {
66:     if (period_us <= 0)
67:     {
68:         (void)snprintf(buf, n, "---");
69:     }
70:     else if (period_us >= 1000)
71:     {
72:         (void)snprintf(buf, n, "%ld.%02ldms",
73:                        (long)(period_us / 1000),
74:                        (long)((period_us % 1000) / 10));
75:     }
76:     else
77:     {
78:         (void)snprintf(buf, n, "%ldus", (long)period_us);
79:     }
80: }
81: 
82: /* 电压：mV 输入（可带符号） -> "3.30V" / "512mV" / "---" */
83: static void Param_FormatVolt(int32_t mv, char *buf, size_t n, uint8_t valid)
84: {
85:     int32_t mag;
86:     const char *sign;
87: 
88:     if (valid == 0U)
89:     {
90:         (void)snprintf(buf, n, "---");
91:         return;
92:     }
93: 
94:     sign = (mv < 0) ? "-" : "";
95:     mag  = (mv < 0) ? -mv : mv;
96: 
97:     if (mag >= 1000)
98:     {
99:         (void)snprintf(buf, n, "%s%ld.%02ldV", sign,
100:                        (long)(mag / 1000), (long)((mag % 1000) / 10));
101:     }
102:     else
103:     {
104:         (void)snprintf(buf, n, "%s%ldmV", sign, (long)mag);
105:     }
106: }
107: 
108: /* ------------------------------------------------------------------ */
109: /* 字段级增量刷新                                                      */
110: /* ------------------------------------------------------------------ */
111: 
112: /* 每个字段的起点，以及"到下一个字段为止"的可用宽度 */
113: static const uint16_t k_field_x[PARAM_FIELDS] =
114: {
115:     PARAM_X_F, PARAM_X_T, PARAM_X_VPP, PARAM_X_RMS, PARAM_X_DC
116: };
117: 
118: static const uint16_t k_field_w[PARAM_FIELDS] =
119: {
120:     (uint16_t)(PARAM_X_T - PARAM_X_F),
ok
File sandbox enforcement is partial on this host.

### assistant

_reasoning_: We need compress ranges m01372-m01386 and m01388-m01397. Current task: bug diagnosis in SINGLE timebase. We've gathered facts. Need summary self-contained.

Range m01372 includes prior final answer? m01374 final docs? m01375 user asks explain features, m01386 our answer. m01388 includes user bug report and our code reads. We need preserve current bug diagnosis and code facts, plus earlier final docs maybe less important. Let's construct two ranges or one content with two blocks.

Need include current bug:
- User: in SINGLE mode after capture, rotate encoder2; ParamBar time/div changes but waveform doesn't (m01387? Actually m01387 user bug, m01388 step time). We need quote user message m01387? It's in range m01388? The actual m01387 preceding m01388 maybe not in ranges; but content. Quote briefly with ref m01387.
- Root cause:
  - `User/App/Src/App_Scope.c:1270-1275` App_HandleMain encoder2: updates `s_st.tdiv_idx`, calls `App_Timebase()`, redraw=1.
  - `App_Timebase` lines 321-352: computes want=40,000,000/k_tdiv_us, clamps 1k..1M, `ADC_Drv_SetSampleRate`, writes s_st.sps and s_st.tdiv_us, rate_limited.
  - SINGLE done: App_TriggerPolicyStep lines 520-531 sets running=0, single_done=1, phase=DONE, publishes LOCKED.
  - AcqStep lines 1694-1705: running=0 and phase DONE -> return 0, no new capture; line 1708 single_done return.
  - Waveform is s_view (320 points) and WaveView maps sample index to pixel independent of tdiv; no tdiv in WaveView_Data; so changing tdiv cannot rescale. ParamBar uses s_st.tdiv_us at line 840; sample_rate uses s_st.sps line 841; menu uses k_tdiv_us line 1057.
  - Therefore in HOLD too (not only SINGLE) parameter/status bars change while last frame remains old timebase; same mismatch.
- Badge mapping (for prior explanation) maybe not needed; but preserve if still useful? The prior answer described 3 modes etc. Could summarize.
- Current task: decide fix. Options considered:
  1. Honest fix: param/status bar show displayed frame's sps (`s_view.sps`) so frozen frame and bars agree; pending setting only in menu, applied on next acquisition. Need handle no frame fallback. This fixes contradiction but not make waveform change.
  2. Re-render old frame at new timebase (zoom/resample) is not correct with only 320 points / no long memory.
  3. Auto rearm/clear old frame has downsides (loses single capture, still mismatch until trigger).
  - Need maybe implement after user confirmation? Not yet implemented. File policy read-only at that point. We can propose.
- User's goal: fix bug; likely wants behavior consistent. Need decide next step. We can implement option 1, but maybe need ask. The current answer likely should explain root cause and propose. Since user reported bug and expects fix, maybe implement minimal fix. But we need decide before final.

We also need preserve prior explanation facts? The prior answer content is in m01386; compression can summarize it. But if later asked, we can reconstruct from code. Keep key points:
- F2 features and physical behavior, but current task moves to bug. It may not be needed except context. However summary should include user request "简单解释功能" and answer delivered. We can condense.
- Docs sync done? m01374 final docs; yes background. Could mention 8 docs synced and no code changes. But b14 already covers docs. No need.

Range m01372-m01386 includes tool reads confirming badge and policy, plus final answer. Preserve badge exact mapping because it's a useful code fact:
  - `App_TrigBadgeText` lines 904-967: ACQ ERROR red (VIEW_COLOR_SELECT); TRIG OFF gray; running=0 & phase!=DONE -> HOLD amber; AUTO phase LOCKED or HOLDOFF -> AUTO TRIG green; else AUTO FREE gray; NORMAL HOLDOFF -> NORMAL HOLD amber; LOCKED -> NORMAL TRIG green; else NORMAL WAIT amber; SINGLE phase DONE -> SINGLE DONE green; running !=0 -> SINGLE ARMED amber; else HOLD.
  - App_TriggerPolicyStep lines 499-576: Edge OFF -> WAIT, publish state OFF, return 1 (free-run all modes incl SINGLE); found && !holdoff -> SINGLE sets running=0/single_done=1/holdoff_until=0/phase DONE publishes LOCKED; other modes set holdoff_until and phase HOLDOFF/LOCKED, publish LOCKED; AUTO no trigger & no holdoff -> phase WAIT, publish MISSING; AUTO with holdoff -> phase HOLDOFF return 0; NORMAL/SINGLE no trigger -> phase HOLDOFF or WAIT return 0.
  - KEY4 App_ToggleRun lines 473-495: running=1 -> 0 clears done/holdoff/error phase HOLD; else running=1 clears etc phase ARMED. So SINGLE waiting + KEY4 stops; done + KEY4 re-arms.
- `App_Timebase` and `App_Capture` facts.
- `App_DrawBars` lines 826-871 uses s_st.tdiv_us/sps, not s_view; ParamBar values from s_view.meas. `App_DrawMenu` line 1057 uses pending tdiv.
- `App_Scope_AcqStep` at 1694-1765. Need line numbers exact: 1694-1705 running=0; 1708-1711 single_done; 1714-1717 snapshot; 1720-1722 capture under bus lock; 1734-1745 discard if settings changed; 1747-1752 policy; 1760-1763 measure/publish.
- `App_HandleMain` 1232-1277; encoder2 1270-1275. vdiv changes re-render via WaveView using vdiv, timebase not.
- `App_Timebase` 321-352.
- `Scope_Frame` has sps; `s_view.sps` copied at App_PullFrame line 810; `Scope_Frame` 158-166.
- `WaveView_Data` no tdiv; horizontal always 320 samples to width. Could cite `User/View/Src/WaveView.c` but not read exact line. We know from prior code: WaveView draws 320 points across 320 px; no timebase. The key is WaveView doesn't consume tdiv.
- `ParamBar` formatting: time/div may be `mi.tdiv_us`; `ParamBar` displays `T`? Actually ParamBar is measurement bar (F/T/Vpp...), StatusBar displays time/div. User says "参数栏显示的横轴单格时间长度" likely status bar or param bar? Need clarify: `StatusBar` has tdiv/sample rate; `ParamBar` has period, not time/div. The user may call status bar "参数栏". In code `App_DrawBars`:
  - StatusBar_Info sb.tdiv_us = s_st.tdiv_us, sb.sample_rate = s_st.sps. StatusBar top bar displays time/div.
  - ParamBar shows frequency/period etc, not time/div. So user likely means the top status bar (time/div) or parameter bar? They say "参数栏显示的横轴单格时间长度" — that's status bar's `Time` field. Either way, both use `s_st` and change.
  - We should note "顶部状态栏的时间/div 和采样率都来自 s_st，随编码器立即变化；波形来自 s_view，不动" rather than "参数栏". This is important.
- `App_DrawBars` line 840 `sb.tdiv_us = s_st.tdiv_us`; line 841 `sb.sample_rate = s_st.sps`; parameter measurement values remain s_view. So top status bar mismatch; ParamBar values (frequency/period) remain old frame measurements, not timebase. User calls it parameter bar. Good.

Need decide fix. We haven't implemented. The last action was reading code. The current task is diagnosis/possibly fix. We need continue after compression. The summary should state "root cause confirmed; fix not yet chosen/implemented." Open objective: fix SINGLE/Time-div mismatch. The user wants bug fixed, not just explanation. We need likely propose and implement. But before final, maybe we should actually fix. Let's think deeply now.

Design options and likely best fix. We need produce a correct patch.

Option A: Display-timebase decoupling:
- Add helper `App_DisplaySps()` or `App_DisplayTdivUs()`: if `s_view.seq != 0 && s_view.sps != 0`, return s_view.sps; else s_st.sps.
- In `App_DrawBars`: `sb.tdiv_us = APP_SPS_NUM / display_sps`? `s_st.tdiv_us` may be exact from actual sample rate; if s_view.sps, compute `APP_SPS_NUM / s_view.sps`. Or add `tdiv_us` to Scope_Frame to avoid division and preserve exact. `Scope_Frame` currently has sps; `s_view.sps` copied. `App_Timebase` computes tdiv from actual. `APP_SPS_NUM / s_view.sps` equals tdiv_us for integer actual rates? `actual` from ADC_Drv_SetSampleRate; `s_st.tdiv_us = APP_SPS_NUM / actual`; so yes same.
- `sb.sample_rate = display_sps`.
- ParamBar? It doesn't display tdiv; only measurements; already s_view.meas. So only status bar.
- Menu uses pending setting (correct).
- If no frame, display s_st.
- This fixes mismatch: in SINGLE DONE, rotating encoder changes pending `s_st` and menu value, but top status bar stays at captured frame's timebase. However the user may not see any effect; but that's honest. Add maybe a "pending" indicator? Could alter status bar `RUN/HOLD`? No.
- The user said "参数栏显示的...确实变化了，但是波形...没有改变" — after fix, the parameter/status bar won't change, so bug symptom gone. But is it satisfying? It prevents lying, but doesn't let them change timebase on the captured waveform. We should explain: "SINGLE 已停采，当前帧是旧时基采的；改 Time/div 只对下一次采集生效。状态栏现在显示当前帧的时基，菜单显示待生效值；按 KEY4 重新武装后新帧才会用新时基。" This is logically correct.
- But could they still say "I want to change timebase and see waveform"? Then they need rearm; with no trigger, no new frame. That's inherent to single-shot.

Option B: **On timebase change while SINGLE DONE, automatically re-arm and reset `single_done`**, so the status bar changes and badge becomes ARMED, but old waveform remains. Still mismatch; unless also clear/invalidate waveform. Not good.

Option C: **When timebase changes and not running, don't call App_Timebase**; just update a pending index; apply at next run. Then status bar won't change either; menu will. Same as A but also hardware rate deferred. This may be cleaner: don't change ADC sample rate while stopped; only apply when starting. But `App_Timebase` also computes `rate_limited`; pending. Need separate active/pending; more code.
- If user sets timebase while HOLD then presses KEY4, new acquisition should use new rate. `App_Timebase` must be called before capture. Currently it's called on encoder change; if deferred, `App_Scope_AcqStep` could call it if pending. More complexity.
- Display fix A is minimal.

Option D: **Don't update `s_st.tdiv_us/sps` until new frame**; keep `s_st.tdiv_idx` for setting, but `App_Timebase` updates hardware and s_st. Could instead store pending and apply only when running; too much.

Option E: **Re-render waveform from last 320 points with horizontal scaling**; not correct. Avoid.

I think A is best minimal. But do we need implement? The user just reported; maybe we should explain root cause and propose. Given coding agent context, likely expected to fix. We can implement A and build. But file policy read-only; modifying requires approval. We can attempt. However, before modifying, we should be sure this matches user expectation. The phrase "有个bug" implies fix. We can say "我先确认了根因...最小修复是让状态栏显示当前帧的时基；否则单次停采后无法凭空产生新时基的波形。是否按这个方案改？" But that asks confirmation; maybe not needed. The earlier user asked "发现不可行或更优做法先暂停说明，不自行改方向." For this bug, we can implement a clear fix. But if we choose behavior they don't want (they may want waveform zoom), we'd waste. We need perhaps ask a targeted question: "你希望 A) 冻结帧保持旧时基、状态栏不变，改时基只影响下一次；B) 改时基就丢弃单次结果并重新武装；C) 对已采数据做水平缩放（信息有限）?" That is a design decision. But user likely expects a fix, and asking may be appropriate because semantics matter. Yet the instructions emphasize not asking unnecessary questions; we can choose the correct behavior. Hmm.

Maybe there is an even simpler intended fix: In `App_HandleMain`, when `s_st.running==0` (HOLD or SINGLE DONE), encoder2 should not change timebase at all. Then no contradiction, and user can change only when running. But they might want preset. No.

Let's inspect `App_Scope_UiStep` and `App_DrawBars` for pending `s_draw_pending`; when encoder2 changes, `redraw=1`, UI redraws bars; if we use s_view.sps, bar won't change, so `s_draw_pending` still redraws (ParamBar may be same; StatusBar memcmp skips). The menu value changes only if menu open. So encoder feels dead in SINGLE DONE. Could add a "pending timebase" indicator in status bar: e.g., `1.00ms*` when `s_st.tdiv_idx` differs from displayed. That would show feedback and explain. But adds UI complexity and width. The status bar has TIME at x=146 and MODE at 210; 64 px for time. A trailing `*` might fit. `StatusBar.c` formats time; need inspect. Could add `pending` field to StatusBar_Info and draw `*`? Hmm.
- Or use `ParamBar`? It shows measurements; no.
- Could show `TIME SET` in badge? No.

Do we need feedback? The menu shows pending when open; on main screen, user rotates encoder and nothing changes—could think it's broken. We can add a tiny `*` next to time/div in status bar when pending. Is there room? Let's inspect StatusBar.c. If time string "1.00ms" at x=146; width maybe 56 px; adding `*` could fit. But modifying UI is more than bug fix. Alternatively, let the status bar update but add a marker `*` and, crucially, **do not draw old waveform?** No.

Maybe the correct UX is actually **to let the status bar update but also invalidate/clear the waveform**, because the display no longer corresponds. Then user sees a blank/`WAIT` message, not a false waveform. But losing capture is undesirable.

Let's think from user's perspective: They single-captured a signal. They turn time/div expecting the waveform to zoom (like a scope). It doesn't. They call bug. If we tell them "single capture stopped; time/div only affects next capture; status bar now shows captured timebase", they may accept. If we instead implement a horizontal zoom, they'd be happier but complexity/data limitations. Which is expected for this project's scope? F2 plan explicitly says no ring buffer, no re-acquisition; likely simple semantics: settings apply on next frame. The UI should not claim otherwise. So A is aligned.

But perhaps we can do better: **make the status bar show both pending and displayed**? E.g., `TIME 1.00ms -> 2.00ms` not enough width. Or show `HOLD` badge and timebase old; menu pending. Good enough.

Alternative minimal fix without UI semantics: **On timebase change, if stopped/single done, force a new capture at the new timebase using the last raw data?** No.

Let's inspect `Scope_Frame` and `s_view` to see if `sps` is stored; yes. Use it.

Potential issue: `s_view.sps` is set only when `App_PullFrame` copies a new frame. If a new frame is published at new timebase, `s_view.sps` updates; bar matches. If no new frame, old. Perfect.
- But `s_view` is updated by UI task; `App_DrawBars` uses it. Good.
- If `s_view.seq != 0` but `s_view.sps` is 0 (shouldn't), fallback.
- `sb.tdiv_us` currently from `s_st.tdiv_us`; change to `App_DisplayTdivUs()`.
- `sb.sample_rate` change to `App_DisplaySps()`.
- Maybe `sb.rate_limited` should reflect displayed frame's limit, not pending. `s_st.rate_limited` changes when pending timebase is clamped; in SINGLE DONE, top bar LIMIT indicator may change while old frame; minor. Could store `rate_limited` in frame or derive. `Scope_Frame` has no rate_limited; `s_view` no. Could ignore; or compute from display sps? The limit flag is true if requested rate was clamped (e.g., tdiv too fast). For displayed frame, the actual sps could be at max and requested maybe beyond; `rate_limited` reflects pending setting. In SINGLE DONE, changing to a too-fast timebase would show LIMIT while old frame. That's another mismatch. We could add `rate_limited` to `Scope_Frame` and copy; or compute from `s_view.sps` vs requested? The actual frame's requested tdiv isn't stored; but `sps` max 1M; if sps==1M, it may be limited or exact. Not reliable. Could leave; user didn't mention. But for consistency, maybe add to frame. Scope_Frame currently `sps`, `seq`, `trig`; adding `uint8_t rate_limited` increases RAM? trivial. But not necessary for bug.
- Similarly `StatusBar` `running` is current; in SINGLE DONE running=0, shows HOLD; that's correct.
- StatusBar `tdiv_us` and sample_rate are the visible mismatch. Fix those.

But user says "参数栏" perhaps ParamBar, not StatusBar. ParamBar displays frequency/period; time/div is in StatusBar. Wait `ParamBar` = bottom bar F/T/Vpp/RMS/DC; "横轴单格时间长度" is definitely StatusBar's Time field. The code `sb.tdiv_us` is StatusBar. So fix StatusBar.

If we only fix StatusBar, the "参数栏" (bottom) doesn't show time/div; no issue. Good.

What about the waveform's horizontal grid? `WaveView` draws grid 8 divisions maybe fixed; timebase only changes labels, not grid. So even in RUN, changing timebase doesn't redraw grid? The grid is fixed 8x? The samples per division changes with sps, but grid lines are fixed pixel positions; that's fine. The status bar label changes; waveform updates next frame. In SINGLE, no next frame.

Could also **immediately update the waveform's displayed timebase label but mark it "OLD"**? Hmm.

Let's verify `StatusBar` uses `tdiv_us` and `sample_rate`. It does. No need read.

Now, do we implement A? The current file policy is read-only; `tools.edit` may be denied or prompt. We can try. But before, we might need to decide whether to explain only or fix. The user said "有个bug" not "fix it"; but in coding context, we should fix. The last assistant answer was explanation; now this is a bug report. We should respond with diagnosis and likely patch. The best response: "确认是状态栏与冻结帧不一致：SINGLE 停采后，编码器只改了待生效的时基，波形仍是旧帧；我会把显示时基绑定到当前帧，并保留菜单里的待生效值." Then implement and build. That is a concrete fix. But if they expected horizontal zoom, this might not satisfy. We can mention the alternative and rationale: cannot truly change a frozen frame's timebase without re-acquiring; the fix prevents false display.

Need consider whether to also fix HOLD, not just SINGLE. Yes, same root cause. We can say "HOLD 下同样存在，只是 SINGLE 更明显；一并修."

Let's plan patch:
1. Add helper in App_Scope.c:
```
static uint32_t App_DisplaySps(void)
{
    if ((s_view.seq != 0U) && (s_view.sps != 0U)) return s_view.sps;
    return s_st.sps;
}
```
Where to place? Near App_DrawBars or after s_view declaration. `s_view` is static; function before App_DrawBars.
2. In `App_DrawBars`:
```
uint32_t disp_sps = App_DisplaySps();
...
sb.tdiv_us = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
sb.sample_rate = disp_sps;
...
sb.rate_limited = ??? 
```
`APP_SPS_NUM` defined at line 319, before DrawBars. Good.
Could use `s_view.sps` directly.
3. `sb.rate_limited`: maybe set to `(s_st.sps != s_view.sps) ? 0?` No. We need decide. If pending timebase is limited, `s_st.rate_limited` may change while old frame; top bar LIMIT could appear. In SINGLE DONE, if user rotates to a timebase that clamps, `rate_limited=1`; old frame may not be limited. This is also a mismatch, but minor. We can add a `rate_limited` field to `Scope_Frame` to make it exact. Let's inspect `Scope_Frame` and `App_PublishFrame` signature. It takes `meas, sps, win_start, trig_state, trig_x`; no rate_limited. Adding a field and parameter is more changes. Could leave; user didn't mention. But for a proper fix, status bar's LIMIT indicator should also reflect displayed frame. `s_st.rate_limited` is set by pending timebase. If old frame was captured at a limited rate, and new pending is also limited, no issue. If new pending clamps but old not, LIMIT appears falsely. How often? Timebase options 20us..100ms; at 20us want 2M, clamp 1M -> limited; at 50us want 800k, not; changing from 50us to 20us while stopped shows LIMIT, old frame 800k. That's a false indicator. Could fix by adding `rate_limited` to Scope_Frame. But is it worth? We could compute displayed rate limited from `s_view.sps == ADC_DRV_RATE_MAX`? At 20us actual 1M, likely limited; but 25us? k_tdiv values: 20,50... 20us is only one >25; 20us -> 2M clamp 1M; so `s_view.sps == 1M` can only come from 20us (or maybe 25us not in table). So `rate_limited` for displayed frame can be derived `(s_view.sps >= ADC_DRV_RATE_MAX)`. But if exact 1M requested? k_tdiv 20us wants 2M, so yes. Simpler: leave `rate_limited` current; not central.
- But if we want to be thorough, add `uint8_t rate_limited` to `Scope_Frame`, set in `App_PublishFrame` from `s_st.rate_limited`, copy in `App_PullFrame`, and `sb.rate_limited = (s_view.seq != 0) ? s_view.rate_limited : s_st.rate_limited`. This is clean. It adds 1 byte, maybe padding; no big. But build/flash might change slightly. Do we need? The bug report only time/div. Avoid scope creep.
4. `App_DrawMenu` uses pending; correct.
5. `App_Timebase` still calls ADC_Drv_SetSampleRate immediately. In SINGLE DONE, this changes timer ARR but no capture; when rearmed, new frame uses new rate. Fine. But does changing TIM2 ARR while stopped affect anything? No.
6. `App_HandleMain` redraw; StatusBar `sb` unchanged after fix, so memcmp skips; waveform not redrawn? `s_draw_pending` triggers App_UiDrawFrame; WaveView may see s_view seq unchanged and not redraw? It may draw bars only; okay. Encoder appears not to change status bar; menu shows pending. Could add feedback. Hmm.
- If no visible change on main screen, user may think encoder broken. We can add a small pending indicator in status bar. Let's inspect StatusBar layout and format. `StatusBar_Info` has tdiv_us, sample_rate, channel, vdiv, range, running, rate_limited, fft. It formats time string. Could add `uint8_t tdiv_pending` and draw `*` after time. But then `App_DrawBars` can set pending if `s_view.sps != s_st.sps` or `k_tdiv_us[s_st.tdiv_idx] != displayed`. The `StatusBar` draw function needs a place. It might be more work but useful. The user didn't ask for indicator; could be over-engineering.
- Alternatively, **do not change `s_st` timebase at all when stopped**, and let only menu show pending? That would be worse.
- Maybe update status bar to show new timebase but **also invalidate waveform and show `STALE`**? No.

Maybe the user actually wants the waveform to change because they're using SINGLE and expect horizontal zoom. If we only freeze status bar, they may be dissatisfied. Is there a feasible way to make waveform change correctly? We could re-acquire at the new timebase immediately after timebase change, but in SINGLE mode that would violate "single". However, perhaps when user changes timebase in SINGLE DONE, the scope should **leave SINGLE DONE and re-arm**; then a new trigger will capture at new timebase. The old frame can remain until new trigger, but status bar new; still mismatch. Could clear old frame and show "SINGLE ARMED" blank grid. Then user sees new timebase in bar and no old waveform; next trigger fills it. That is a coherent "changing timebase invalidates the single capture" behavior. Is that preferable to freezing bar? Hmm.
- It loses the captured frame as soon as encoder moves even one click. User might accidentally lose it. Bad.
- A scope often lets you adjust time/div after stop and zooms the stored trace; losing it is unexpected. Freezing bar is less destructive.

Could keep old frame and bar old, and show a small "PENDING" cue. This is the best compromise.

Let's inspect `StatusBar.c` to see if adding `*` is easy and room. But we may not need. If we implement A without indicator, user rotation in SINGLE DONE does nothing visible; they may report "encoder doesn't work". However, they can open menu to see value; not ideal. Maybe the menu is where they changed time/div? They said "转动编码器2" likely main screen. If status bar doesn't change, they'd notice no change. They might think fixed? Hmm.

Could add a **pending indicator** in `StatusBar` without changing layout much:
- `StatusBar_Info` add `uint8_t tdiv_pending`.
- `App_DrawBars` set `sb.tdiv_pending = (s_view.seq != 0 && s_st.sps != s_view.sps) ? 1 : 0;`
- `StatusBar.c` format time with `*` suffix if pending. Need inspect `StatusBar_Draw` code. It likely does `snprintf(time, "%s", ...)`; append `*`. Or draw a tiny `*` at a fixed x after time text. The status bar time field x=146; next MODE at 210; 64 px. "1.00ms" fits; adding `*` likely.
- But `StatusBar_Info` struct size changes; `memcmp` still works because zeroed. Build.
- This makes it clear: old frame timebase remains, `*` indicates pending new setting. But user may not know what `*` means; could document. Maybe too much for a bug fix. Could use `TIME*`? No.
- Alternatively, use `rate_limited` char etc. Hmm.

Maybe simpler: when timebase changes while stopped, **do not update status bar, but update the menu and show a transient message** "TIME/div SET - KEY4 TO APPLY". `WaveView_DrawMessage` would overwrite waveform and invalidate; not good.

Let's look at the project's UI conventions; `StatusBar` has `RUN/HOLD` and `LIMIT` indicators. Could add a small `SET` text? Space at x? Status bar 320 px: channel x=4, rate x=86, time x=146, mode x=210, run x=238, limit x=260. There is space 238-260 for RUN, 260+ for LIMIT. Maybe `SET` at 282? 38 px; font 5x7, 3 chars=15 px. Could add `SET` when pending. But adds UI. The user asked bug, not feature; maybe not.

Maybe we should first explain root cause and ask whether they want (A) freeze status bar or (B) auto re-arm/clear. But we can implement A as the correct minimal fix and mention `*` if added. Hmm.

Let's check file policy: read-only. If we want to edit, we need attempt; may require approval. The system says "Any available operation enforced ... cannot modify files in standing mode. Do not refuse ... try available tool normally and follow denial/escalation." So we can try `tools.edit`, likely permission prompt. That's okay.

Before deciding, maybe inspect `StatusBar.c` and `ScopeView.h` for `tdiv_us` formatting and available space. Also `Scope_Frame` exact. This is active task; no compression yet? The nudge asks compress m01372–m01386 and m01388–m01397. We should compress early; but current tool reads are m01388–m01397, included. We can compress after enough. We have 10 messages in m01388–m01397; need see which are current. The nudge says ranges. We can compress now with summary of code facts and bug. Then continue. Need not wait. But perhaps first inspect StatusBar (new tool calls) would create more messages; we can compress after. The nudge wants early; but not mandatory. However context is 36.6K tool etc; manageable. We should compress to free.

Let's craft summary for m01372–m01386:
- User asked simple explanation of all added F2 functions and physical hardware behavior (m01375).
- Delivered Chinese answer: three modes, pretrigger, Holdoff, 10-row menu, marker/badge, performance/boundaries. No code changes. Excerpt key facts: AUTO free-run/lock/auto level; NORMAL no auto level/hold; SINGLE one-shot stop and KEY4 behavior; pre 0/25/50 = 0/80/160; Holdoff 0/20/...; 10 rows/6 visible; badge color; resource +2992/+16; not board-tested. Maybe enough.
- Code reads confirmed badge mapping:
  - `User/App/Src/App_Scope.c:904-967`: ACQ ERROR red; TRIG OFF gray; running=0 & phase!=DONE -> HOLD amber; AUTO LOCKED or HOLDOFF -> AUTO TRIG green, else AUTO FREE gray; NORMAL HOLDOFF -> NORMAL HOLD amber, LOCKED -> NORMAL TRIG green, else NORMAL WAIT amber; SINGLE phase DONE -> SINGLE DONE green; running -> SINGLE ARMED amber; else HOLD.
  - `App_TriggerPolicyStep` 499-576 details as above.
  - `App_ToggleRun` 473-495.
- This is useful but maybe too detailed for prior explanation; keep condensed.

For m01388–m01397:
- User bug report (m01387): "在single模式下，捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度确实变化了，但是波形区的波形并没有真的改变". Need fix.
- Root cause confirmed:
  - App_HandleMain 1232-1277, encoder2 1270-1275 sets tdiv_idx and calls App_Timebase, redraw.
  - App_Timebase 321-352 updates s_st.sps/tdiv_us and ADC sample rate immediately.
  - SINGLE done sets running=0/single_done=1/phase DONE 520-531; AcqStep 1694-1705 returns without capture; no new frame.
  - Waveform is s_view last 320-point frame; WaveView maps samples to pixels independent of tdiv; no timebase in WaveView_Data. Thus timebase changes cannot alter old waveform.
  - App_DrawBars 826-854 uses s_st.tdiv_us/sps for StatusBar (time/div and sample rate), while measurements use s_view; menu 1057 uses pending k_tdiv_us. Hence status bar changes, waveform not. Same in HOLD; SINGLE makes it obvious.
- Fix direction: decouple display timebase from pending setting: use `s_view.sps` for `StatusBar` tdiv/sample_rate when a frame exists; menu continues showing pending. This makes frozen frame and status bar consistent; changing timebase while stopped only affects next acquisition. Consider pending `*` indicator to avoid "encoder does nothing"; not implemented yet.
- Could alternatively re-render/force re-acquire; not chosen because 320-point frozen frame has no new timebase data and re-acquiring would break single-shot.
- File policy read-only; no edits yet. Build not run. Next: implement helper + App_DrawBars, maybe `rate_limited`, verify build, update docs? User hasn't asked docs.
- Need decide if implementing now. At summary end, state "next: implement display frame timebase, build, explain". Open objective: fix bug.

We need compress both ranges in one call. Use no backticks due syntax. Keep under cap. Let's do.
<!-- /reasoning -->

`run_code(call_00_Dy2zDirXH49orCKcPEaA6815)` args: {"code":"// plan: fold the F2 explanation and the single/timebase bug diagnosis\nconst content = `m01372–m01386 F2 功能解释（已交付）\n- 用户（m01375）要求简单解释本次添加的所有功能及其在硬件实物上的表现。已用中文答复，未改代码。\n- 答复覆盖：AUTO/NORMAL/SINGLE 三种模式；预触发 0/25/50% = 0/80/160 点、触发点在第 0/80/160 列；Holdoff 0/20/50/100/200/500 ms 及帧级量化；10 行菜单/6 行可见/页码；绿色触发位置标记与 10 种状态角标；KEY4 在 SINGLE 等待时是停止、DONE 后是重新武装；Edge=OFF 时三模式自由运行且 SINGLE 不停；NORMAL 等触发时仍后台采集但不发布；SINGLE DONE 才真正停采；资源 +2,992 B FLASH/+16 B RAM，未上板。\n- 已读码确认角标映射（User/App/Src/App_Scope.c:904-967）：ACQ ERROR 红；TRIG OFF 灰；running=0 且 phase!=DONE -> HOLD 琥珀；AUTO phase LOCKED 或 HOLDOFF -> AUTO TRIG 绿，否则 AUTO FREE 灰；NORMAL HOLDOFF -> NORMAL HOLD 琥珀，LOCKED -> NORMAL TRIG 绿，否则 NORMAL WAIT 琥珀；SINGLE phase DONE -> SINGLE DONE 绿；running!=0 -> SINGLE ARMED 琥珀；否则 HOLD。注意 AUTO 在 Holdoff 期间仍显示 AUTO TRIG，不是 HOLD。\n- App_TriggerPolicyStep（App_Scope.c:499-576）：Edge OFF 时 phase=WAIT、发布 OFF、SINGLE 也继续；found && !holdoff 时 SINGLE 置 running=0/single_done=1/holdoff_until=0/phase=DONE 并发布 LOCKED；AUTO/NORMAL 设置 holdoff_until 与 HOLDOFF/LOCKED 并发布 LOCKED；AUTO 无触发且无 holdoff 发布 MISSING，有 holdoff 则不发布；NORMAL/SINGLE 无触发不发布。\n- App_ToggleRun（App_Scope.c:473-495）：running=1 时置 0、清 single_done/holdoff/error、phase=HOLD；running=0 时置 1、清同组、phase=ARMED。故 SINGLE 等待时按 KEY4 是停止，DONE 后按 KEY4 是重新武装。\n\nm01388–m01397 SINGLE 下改时基波形不更新的 bug 诊断\n- 用户报 bug（m01387，原话要点）：SINGLE 模式捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度变化了，但波形区波形没有真的改变。\n- 根因已确认，不是 WaveView 刷新失败，而是“待生效时基”和“屏幕上冻结的旧帧”被混在一起：\n  - User/App/Src/App_Scope.c:1232-1277 的 App_HandleMain 中，编码器2（:1270-1275）执行 s_st.tdiv_idx = App_ClampStep(...)、App_Timebase()、redraw=1；编码器1 的垂直档位会通过 WaveView 的 vdiv 立即重绘，时基没有对应重绘路径。\n  - App_Timebase（App_Scope.c:321-352）立即重算 want=40,000,000/k_tdiv_us[idx]，夹到 ADC_DRV_RATE_MIN/MAX，调用 ADC_Drv_SetSampleRate，并写 s_st.sps、s_st.tdiv_us、s_st.rate_limited。它改的是下一次采集的速率，不会重采当前帧。\n  - SINGLE 命中时 App_TriggerPolicyStep（App_Scope.c:520-531）置 s_st.running=0、single_done=1、acq_phase=DONE，然后发布 LOCKED 帧；App_Scope_AcqStep（App_Scope.c:1694-1705）看到 running=0 且 phase=DONE 直接 return 0，:1708 的 single_done 也直接 return，所以之后没有新帧。\n  - 屏幕波形来自 s_view 的最后一帧 320 点；WaveView 只按采样点序号映射到像素，WaveView_Data 没有 tdiv 字段，因此改 s_st.tdiv 不可能改变已冻结波形的横向比例。\n  - App_DrawBars（App_Scope.c:826-854）把状态栏（用户说的参数栏）的 sb.tdiv_us 设为 s_st.tdiv_us、sb.sample_rate 设为 s_st.sps，所以顶部时间/div 和采样率会立刻变；测量值仍来自 s_view.meas。App_DrawMenu（App_Scope.c:1057）显示 k_tdiv_us[s_st.tdiv_idx] 的待生效值。三者口径不一致，SINGLE 冻帧时最明显；HOLD 下同样存在，只是 SINGLE 更容易被看到。\n- 修复方向（尚未实施）：把“显示时基”与“待生效设置”分开。状态栏的时间/div 和采样率改用当前显示帧的 s_view.sps（无帧时回退 s_st.sps），菜单继续显示待生效值；这样冻帧和状态栏一致，转动编码器只改变下一次采集的时基。可考虑在状态栏加一个 pending 标记，避免用户觉得编码器没反应。没有选择“对已冻结 320 点做水平缩放/强制重采”：前者没有足够数据、会伪造时间轴，后者会破坏 SINGLE 只抓一帧的语义。\n- 当前文件策略为 read-only；本轮只读码，未改文件、未构建。下一步：实现显示时基修复（可能加 rate_limited 同步）、构建验证，并向用户解释“SINGLE 停采后改时基只影响下一次采集”。\nOpen objectives: 修复 SINGLE 模式下改 Time/div 后状态栏变化而波形不更新的 bug（m01387，未完成）。`;\nconst r = await tools.compress({ content });\nconsole.log(String(r).slice(0, 160));\nreturn \"compressed\";\n","description":"Fold F2 explanation and bug diagnosis"}

### tool

`run_code(call_00_Dy2zDirXH49orCKcPEaA6815)` → [Compressed m01372–m01386, m01388–m01397 → 2 block(s), ~61864 tokens saved.] folded at 2026-12-03 21:50:52
 · b15 full summary 1149ch [2026-12-03 21:16:47 – 202
compressed
File sandbox enforcement is partial on this host.

### assistant

_reasoning_: Now continue. We need decide implementation. Let's inspect StatusBar.c for formatting and possible pending marker. Also ScopeView.h status struct. We have read ScopeView.h earlier but not fresh; let's inspect.
<!-- /reasoning -->

`run_code(call_00_MfjLRv5D6QA5mTj6XF5s9968)` args: {"code":"const r = await tools.ops_read_files({ files: [\n  { path: \"User/View/Src/StatusBar.c\", offset: 1, limit: 220 },\n  { path: \"User/View/Inc/ScopeView.h\", offset: 1, limit: 220 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== ${it.path} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nreturn \"ok\";\n","description":"Inspect status bar implementation"}

### tool

`run_code(call_00_MfjLRv5D6QA5mTj6XF5s9968)` → 
== D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c ==
1: /**
2:   * @file    StatusBar.c
3:   * @brief   状态栏绘制（320 x 22）
4:   *
5:   * 显示内容（从左到右）
6:   * -------------------
7:   *   CH1 500m 2.0V | 20.0kSa/s | 2.00ms/div | S W | RUN | LIMIT
8:   *
9:   * 两路 V/div 并排显示：CH1 的值靠左（通道1色）、CH2 的值右对齐（通道2色）；
10:   * 量程字母也是两路各一个（CH1 色 / CH2 色），分别提示两路跳线乙应插的位置。
11:   * 耦合方式（AC/DC）由跳线甲决定、软件测不到，因此状态栏不显示。
12:   *
13:   * 所有数字都用整数定点格式化，不依赖 printf 浮点支持。
14:   * 本文件只画界面，不保存任何状态；状态由 App 层通过 StatusBar_Info 传入。
15:   */
16: 
17: #include "ScopeView.h"
18: 
19: #include <stdio.h>
20: 
21: /* 状态栏文字基线：22 px 高、字高 9 px，居中偏移 6 */
22: #define STATUS_TEXT_Y   ((uint16_t)(VIEW_STATUS_Y + ((VIEW_STATUS_H - FONT_SMALL_HEIGHT) / 2U)))
23: 
24: #define STATUS_X_CH     4U
25: #define STATUS_X_RATE   86U
26: #define STATUS_X_TIME   146U
27: #define STATUS_X_MODE   210U
28: #define STATUS_X_RUN    238U
29: #define STATUS_X_LIMIT  260U
30: 
31: /* 两路 V/div 并排时的紧凑格式："500m" / "1.0V" / "10V"。
32:    最长 4 个字符（24 px），两个值放得进 CH 与采样率之间的 58 px。 */
33: static void Status_FormatVdivShort(uint16_t mv, char *buf, size_t n)
34: {
35:     if (mv >= 10000U)
36:     {
37:         (void)snprintf(buf, n, "%uV", (unsigned)(mv / 1000U));
38:     }
39:     else if (mv >= 1000U)
40:     {
41:         (void)snprintf(buf, n, "%u.%uV",
42:                        (unsigned)(mv / 1000U),
43:                        (unsigned)((mv % 1000U) / 100U));
44:     }
45:     else
46:     {
47:         (void)snprintf(buf, n, "%um", (unsigned)mv);
48:     }
49: }
50: 
51: /* 采样率：>= 1 MSa/s 用 M，>= 1 kSa/s 用 k，否则原样 */
52: static void Status_FormatRate(uint32_t rate, char *buf, size_t n)
53: {
54:     if (rate >= 1000000UL)
55:     {
56:         (void)snprintf(buf, n, "%lu.%02luMSa/s",
57:                        (unsigned long)(rate / 1000000UL),
58:                        (unsigned long)((rate % 1000000UL) / 10000UL));
59:     }
60:     else if (rate >= 1000UL)
61:     {
62:         (void)snprintf(buf, n, "%lu.%01lukSa/s",
63:                        (unsigned long)(rate / 1000UL),
64:                        (unsigned long)((rate % 1000UL) / 100UL));
65:     }
66:     else
67:     {
68:         (void)snprintf(buf, n, "%luSa/s", (unsigned long)rate);
69:     }
70: }
71: 
72: /* 时间/格：us -> "200us/div" / "1.00ms/div" / "10.0ms/div" */
73: static void Status_FormatTdiv(uint32_t us, char *buf, size_t n)
74: {
75:     if (us >= 10000UL)
76:     {
77:         (void)snprintf(buf, n, "%lu.%01lums/div",
78:                        (unsigned long)(us / 1000UL),
79:                        (unsigned long)((us % 1000UL) / 100UL));
80:     }
81:     else if (us >= 1000UL)
82:     {
83:         (void)snprintf(buf, n, "%lu.%02lums/div",
84:                        (unsigned long)(us / 1000UL),
85:                        (unsigned long)((us % 1000UL) / 10UL));
86:     }
87:     else
88:     {
89:         (void)snprintf(buf, n, "%luus/div", (unsigned long)us);
90:     }
91: }
92: 
93: /* 频谱模式的横轴：8 格 = 0 .. 采样率/2，所以每格 = 采样率/16。
94:    例：40 kSa/s -> "2.50kHz/div"；1 kSa/s -> "62.5Hz/div"。
95:    提示：字段宽 10 个字符，所有分支都控制在这个宽度内。 */
96: static void Status_FormatFreqDiv(uint32_t sps, char *buf, size_t n)
97: {
98:     uint32_t hz   = sps / 16U;
99:     uint32_t frac = ((sps % 16U) * 10U) / 16U;   /* 0.1 Hz 精度 */
100: 
101:     if (hz >= 10000UL)
102:     {
103:         (void)snprintf(buf, n, "%lu.%01lukHz/div",
104:                        (unsigned long)(hz / 1000UL),
105:                        (unsigned long)((hz % 1000UL) / 100UL));
106:     }
107:     else if (hz >= 1000UL)
108:     {
109:         (void)snprintf(buf, n, "%lu.%02lukHz/div",
110:                        (unsigned long)(hz / 1000UL),
111:                        (unsigned long)((hz % 1000UL) / 10UL));
112:     }
113:     else if (frac != 0UL)
114:     {
115:         (void)snprintf(buf, n, "%lu.%luHz/div",
116:                        (unsigned long)hz, (unsigned long)frac);
117:     }
118:     else
119:     {
120:         (void)snprintf(buf, n, "%luHz/div", (unsigned long)hz);
121:     }
122: }
123: 
124: void StatusBar_Draw(const StatusBar_Info *info)
125: {
126:     char     buf[24];
127:     uint16_t x;
128:     uint16_t ch_color;
129: 
130:     if (info == 0)
131:     {
132:         return;
133:     }
134: 
135:     ch_color = (info->channel == 2U) ? VIEW_COLOR_CH2 : VIEW_COLOR_CH1;
136: 
137:     /* 底板 */
138:     Lcd_FillRect(0U, VIEW_STATUS_Y, VIEW_W, VIEW_STATUS_H, VIEW_COLOR_BAR_BG);
139: 
140:     /* 通道号（用通道色，便于一眼看出当前选中哪个通道） */
141:     (void)snprintf(buf, sizeof(buf), "CH%u ", (unsigned)info->channel);
142:     (void)Lcd_DrawString(STATUS_X_CH, STATUS_TEXT_Y, buf, FONT_SMALL,
143:                          ch_color, VIEW_COLOR_BAR_BG);
144: 
145:     /* 两路 V/div：CH1 靠左、CH2 右对齐到采样率左边，各用通道色区分；
146:        频谱模式下这一格显示 FFT 标记（谱线的 dB 刻度与 V/div 无关）。 */
147:     x = (uint16_t)(STATUS_X_CH + (4U * FONT_SMALL_WIDTH));
148:     if (info->fft != 0U)
149:     {
150:         (void)Lcd_DrawString(x, STATUS_TEXT_Y, "FFT", FONT_SMALL,
151:                              VIEW_COLOR_LABEL, VIEW_COLOR_BAR_BG);
152:     }
153:     else
154:     {
155:         char     vbuf[8];
156:         uint16_t w2;
157: 
158:         Status_FormatVdivShort(info->vdiv_mv1, vbuf, sizeof(vbuf));
159:         (void)Lcd_DrawString(x, STATUS_TEXT_Y, vbuf, FONT_SMALL,
160:                              VIEW_COLOR_CH1, VIEW_COLOR_BAR_BG);
161: 
162:         Status_FormatVdivShort(info->vdiv_mv2, vbuf, sizeof(vbuf));
163:         w2 = Lcd_TextWidth(FONT_SMALL, vbuf);
164:         (void)Lcd_DrawString((uint16_t)(STATUS_X_RATE - 2U - w2), STATUS_TEXT_Y,
165:                              vbuf, FONT_SMALL, VIEW_COLOR_CH2, VIEW_COLOR_BAR_BG);
166:     }
167: 
168:     /* 采样率 */
169:     Status_FormatRate(info->sample_rate, buf, sizeof(buf));
170:     (void)Lcd_DrawString(STATUS_X_RATE, STATUS_TEXT_Y, buf, FONT_SMALL,
171:                          VIEW_COLOR_TEXT, VIEW_COLOR_BAR_BG);
172: 
173:     /* Time/div；频谱模式下这一格改成"频率/格" */
174:     if (info->fft != 0U)
175:     {
176:         Status_FormatFreqDiv(info->sample_rate, buf, sizeof(buf));
177:     }
178:     else
179:     {
180:         Status_FormatTdiv(info->tdiv_us, buf, sizeof(buf));
181:     }
182:     (void)Lcd_DrawString(STATUS_X_TIME, STATUS_TEXT_Y, buf, FONT_SMALL,
183:                          VIEW_COLOR_TEXT, VIEW_COLOR_BAR_BG);
184: 
185:     /* 两路前端量程字母：CH1 的靠左、CH2 的靠右，各用通道色。
186:        W = 大量程（跳线乙不插），S = 小量程（跳线乙插 MID）。
187:        软件检测不到跳线，只能靠用户把两路跳线分别与这两个字母保持一致。
188:        耦合方式（AC/DC）由跳线甲决定、软件同样测不到，故不再显示。 */
189:     (void)Lcd_DrawString(STATUS_X_MODE, STATUS_TEXT_Y,
190:                          (info->range1 != 0U) ? "S" : "W",
191:                          FONT_SMALL, VIEW_COLOR_CH1, VIEW_COLOR_BAR_BG);
192:     (void)Lcd_DrawString((uint16_t)(STATUS_X_MODE + (2U * FONT_SMALL_WIDTH)),
193:                          STATUS_TEXT_Y, (info->range2 != 0U) ? "S" : "W",
194:                          FONT_SMALL, VIEW_COLOR_CH2, VIEW_COLOR_BAR_BG);
195: 
196:     /* 运行状态 */
197:     (void)Lcd_DrawString(STATUS_X_RUN, STATUS_TEXT_Y,
198:                          (info->running != 0U) ? "RUN" : "HOLD",
199:                          FONT_SMALL,
200:                          (info->running != 0U) ? VIEW_COLOR_RUN : VIEW_COLOR_HOLD,
201:                          VIEW_COLOR_BAR_BG);
202: 
203:     /* 采样率钳位提示 */
204:     if (info->rate_limited != 0U)
205:     {
206:         (void)Lcd_DrawString(STATUS_X_LIMIT, STATUS_TEXT_Y, "LIMIT", FONT_SMALL,
207:                              VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);
208:     }
209: }

== D:\基于STM32F407ZGT6的简易示波器\User\View\Inc\ScopeView.h ==
1: /**
2:   * @file    ScopeView.h
3:   * @brief   视图层：屏幕布局、配色与三个绘制模块的接口
4:   *
5:   * 分层说明
6:   * --------
7:   *   App 层   —— 采集、状态机、按键/编码器处理，决定"显示什么"
8:   *   View 层  —— 本文件。只负责"怎么画"，不采集、不读按键、不持有全局状态
9:   *   BSP 层   —— Lcd / Font 提供像素与字符
10:   *
11:   * 三个横条
12:   * --------
13:   *   y   0 ~  21  状态栏  22 px  通道、两路 V/div、Time/div、量程字母、运行状态
14:   *   y  22 ~ 211  波形区 190 px  8 x 10 网格，每格 40 x 19 px
15:   *   y 212 ~ 239  参数栏  28 px  频率、周期、Vpp、RMS、直流分量
16:   *
17:   * 所有坐标均为横屏 320x240 下的绝对坐标。
18:   */
19: 
20: #ifndef __SCOPE_VIEW_H
21: #define __SCOPE_VIEW_H
22: 
23: #include <stdint.h>
24: 
25: #include "Font.h"
26: #include "Lcd.h"
27: 
28: #ifdef __cplusplus
29: extern "C" {
30: #endif
31: 
32: /* ================================================================== */
33: /* 布局                                                                */
34: /* ================================================================== */
35: #define VIEW_W              ((uint16_t)LCD_WIDTH)    /* 320 */
36: #define VIEW_H              ((uint16_t)LCD_HEIGHT)   /* 240 */
37: 
38: #define VIEW_STATUS_Y       0U
39: #define VIEW_STATUS_H       22U
40: 
41: #define VIEW_WAVE_Y         22U
42: #define VIEW_WAVE_H         190U
43: 
44: #define VIEW_PARAM_Y        212U
45: #define VIEW_PARAM_H        28U
46: 
47: /* 波形区网格：8 列 x 10 行 */
48: #define VIEW_GRID_COLS      8U
49: #define VIEW_GRID_ROWS      10U
50: #define VIEW_CELL_W         (VIEW_W / VIEW_GRID_COLS)     /* 40 px */
51: #define VIEW_CELL_H         (VIEW_WAVE_H / VIEW_GRID_ROWS) /* 19 px */
52: 
53: /* 波形区中心线（0 V 所在的 y） */
54: #define VIEW_WAVE_MID_Y     ((int16_t)(VIEW_WAVE_Y + (VIEW_WAVE_H / 2U)))
55: 
56: /* 垂直方向每格像素数（V/div 换算用这个） */
57: #define VIEW_PX_PER_VDIV    ((int32_t)VIEW_CELL_H)
58: 
59: /* ================================================================== */
60: /* 配色（RGB565）                                                      */
61: /* ================================================================== */
62: #define VIEW_COLOR_BG       0x0841U   /* 近黑背景 */
63: #define VIEW_COLOR_GRID     0x2124U   /* 网格线   */
64: #define VIEW_COLOR_AXIS     0x4208U   /* 中心轴   */
65: #define VIEW_COLOR_TEXT     0xFFFFU   /* 正文白   */
66: #define VIEW_COLOR_LABEL    0x8410U   /* 灰标签   */
67: #define VIEW_COLOR_CH1      0xFFE0U   /* 通道1：配置为黄，实际面板显示偏蓝 */
68: #define VIEW_COLOR_CH2      0x07FFU   /* 通道2：配置为青，实际面板显示偏红 */
69: #define VIEW_COLOR_RUN      0x07E0U   /* 运行 绿  */
70: #define VIEW_COLOR_HOLD     0xFD20U   /* 停止 琥珀 */
71: #define VIEW_COLOR_SELECT   0xF800U   /* 选中 红  */
72: #define VIEW_COLOR_BAR_BG   0x0000U   /* 条带背景 */
73: 
74: /* ================================================================== */
75: /* 视图数据                                                            */
76: /* ================================================================== */
77: 
78: /**
79:   * @brief  状态栏要显示的信息
80:   * @note   全部是"已经算好的显示量"，View 不再做单位换算之外的逻辑
81:   */
82: typedef struct
83: {
84:     uint8_t  channel;       /* 当前选中通道：1 / 2 */
85:     uint16_t vdiv_mv1;      /* CH1 的 V/div，单位 mV（100~10000） */
86:     uint16_t vdiv_mv2;      /* CH2 的 V/div（两路可以不同） */
87:     uint32_t tdiv_us;       /* Time/div，单位 us */
88:     uint32_t sample_rate;   /* 实际采样率，单位 Sa/s */
89:     uint8_t  range1;        /* CH1 前端量程：0 = 大量程(W)，1 = 小量程(S) */
90:     uint8_t  range2;        /* CH2 前端量程：0 = 大量程(W)，1 = 小量程(S) */
91:     uint8_t  running;       /* 1 = RUN，0 = HOLD */
92:     uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */
93:     uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */
94: } StatusBar_Info;
95: 
96: /**
97:   * @brief  参数栏要显示的信息
98:   * @note   数值用整数定点表示，避免浮点运算与 %f（本工程未开 printf 浮点）
99:   */
100: typedef struct
101: {
102:     uint8_t  valid;         /* 0 = 数据不足，画 "--" */
103:     uint8_t  channel;       /* 测量对应的通道 */
104:     int32_t  freq_mhz;      /* 频率，单位 0.001 Hz */
105:     int32_t  period_us;     /* 周期，单位 us */
106:     int32_t  vpp_mv;        /* 峰峰值 mV */
107:     int32_t  rms_mv;        /* 有效值 mV */
108:     int32_t  mean_mv;       /* 直流分量 mV */
109: } ParamBar_Info;
110: 
111: /**
112:   * @brief  波形绘制所需的数据
113:   * @note   样本已经是"探头看到的输入电压（mV，带符号）"，由 App 层用
114:   *         Frontend_RawToMv() 换算好再传进来；View 不做任何标定，只按
115:   *         V/div 把 mV 映射成像素。负电压自然落在中轴线以下。
116:   */
117: typedef struct
118: {
119:     const int32_t *ch1;     /* 通道1 样本（mV），可为 0 */
120:     const int32_t *ch2;     /* 通道2 样本（mV），可为 0 */
121:     uint16_t        count;  /* 每通道样本数，最多 320 */
122:     uint16_t        vdiv_mv1;
123:     uint16_t        vdiv_mv2;
124:     uint16_t        vdiv_mv_trig; /* 触发电平线的 y 用触发通道的 V/div 映射 */
125:     uint8_t         show1;
126:     uint8_t         show2;
127:     int32_t         trig_mv;    /* 触发电平（mV）；trig_state = 0 时不画 */
128:     uint8_t         trig_state; /* 0 = 触发关闭，1 = 已锁定，2 = 未找到触发点 */
129:     uint16_t        trig_x;     /* 触发点显示横坐标 0..319；trig_x_valid=0 时无效 */
130:     uint8_t         trig_x_valid; /* 1 = 画顶部触发位置标记 */
131: } WaveView_Data;
132: 
133: /* ================================================================== */
134: /* 绘制接口                                                            */
135: /* ================================================================== */
136: 
137: /**
138:   * @brief  清屏并画状态栏/参数栏的底板与波形区网格
139:   * @note   只在进入主界面、切换页面或需要整屏重画时调用一次
140:   */
141: void View_DrawFrame(void);
142: 
143: /**
144:   * @brief  重画状态栏（22 px 高）
145:   */
146: void StatusBar_Draw(const StatusBar_Info *info);
147: 
148: /**
149:   * @brief  重画参数栏（28 px 高）
150:   */
151: void ParamBar_Draw(const ParamBar_Info *info);
152: 
153: /**
154:   * @brief  只重画波形区背景（网格），用于清除旧波形
155:   */
156: void WaveView_DrawGrid(void);
157: 
158: /**
159:   * @brief  作废"屏幕上已有曲线"的假设
160:   * @note   波形区被别的东西盖过（弹出菜单、提示文字等）之后调用，
161:   *         下一次 WaveView_DrawTrace() 会整片重画而不是只补脏行。
162:   */
163: void WaveView_Invalidate(void);
164: 
165: /**
166:   * @brief  在网格上画两个通道的波形（不清背景）
167:   * @note   ch1/ch2 传 0 表示不画该通道
168:   */
169: void WaveView_DrawTrace(const WaveView_Data *data);
170: 
171: /**
172:   * @brief  在波形区正中显示一条提示文字（如 "WAIT..." / "NO SIGNAL"）
173:   * @param  text 以 '\0' 结尾的字符串
174:   */
175: void WaveView_DrawMessage(const char *text);
176: 
177: /**
178:   * @brief  在波形区左上角画一行小字（用于 HOLD/触发等角标）
179:   * @note   固定 74x10 区域，先铺背景再画字；不置 s_valid=0。
180:   */
181: void WaveView_DrawBadge(const char *text, uint16_t fg);
182: 
183: /**
184:   * @brief  画/清触发位置标记（顶部 1 px 竖线 + 5 px 横线）
185:   * @param  x     0..319；valid=0 时忽略
186:   * @param  valid 1 = 画，0 = 清掉上一次标记
187:   * @note   位置/有效位变化时先清旧标记并作废屏幕缓存，下一帧整片重画；
188:   *         有效标记每帧补画一次，避免整片重画把标记擦掉。
189:   */
190: void WaveView_DrawTriggerPos(uint16_t x, uint8_t valid);
191: 
192: #ifdef __cplusplus
193: }
194: #endif
195: 
196: #endif /* __SCOPE_VIEW_H */
ok
File sandbox enforcement is partial on this host.

### user

Your last program did not open with a plan line.
Start the next program on its first line with `// plan: <operation>; <operation>`, one entry per tool call.
A plan comment further down does not count.

### assistant

_reasoning_: We need comply: every run_code program starts with `// plan: ...; ...`. My last didn't. Need respond? This is system nudge. We should continue with plan line. Need decide next actions. We need inspect code? Already enough. We need implement fix. But we need perhaps derive exact patch.

Let's think through display-timebase fix and pending indicator.

StatusBar layout:
- `STATUS_X_TIME=146`, `STATUS_X_MODE=210`; time string `"1.00ms/div"` is 10 chars at 6 px = 60 px, ends at 206; 4 px gap. `"200us/div"` 9 chars. At 20us -> `"20us/div"` 8. Could add `*` at 207? 1 char 6 px ends 213, overlaps MODE at 210. Not enough. Could prefix `*`? `"*1.00ms/div"` 11 chars 66 px, ends 212, overlaps. No.
- Could draw a 2x2 dot at x=207? Maybe 2 px; not clear. Or change `LIMIT` field? If pending, draw `SET` at x=260 instead of LIMIT? But LIMIT has its own meaning. Could add `SET` at x=284? 3 chars=18 px, ends 302; fits before 320. But status bar has empty space 284-320. Could show `SET` in amber when pending. That is feasible and doesn't require struct? Add `uint8_t setting_pending` to StatusBar_Info and draw at x=284. But is `SET` intuitive? Maybe `NEW` or `PEND`. A small "SET" indicates new setting pending; menu shows actual. Could be too cryptic.
- Alternatively, update status bar to new timebase but **also show `LIMIT`/`STALE`**? No.

Maybe no indicator is okay; the menu is the settings surface. If user turns encoder on main screen while stopped and sees no change, they may think encoder broken, but the bug report was about inconsistency; a fix that removes the false change is defensible. However, a better UX would give some feedback. Let's consider adding `*` to **menu title**? No.

Could **flash the time/div field** to the pending value for 1 second with a `*`, then revert? Complex.

Could **redraw waveform area with a "STOPPED" overlay**? Already HOLD badge.

Maybe the simplest and most intuitive is: **when timebase changes while stopped, do not change `s_st` immediately; apply the new timebase to the last frame's parameter bar only after rearm**. But no feedback. Same.

What if we **update the status bar to new timebase but also draw the frozen waveform at the new timebase by resampling from the 640-point raw frame?** We could preserve the original 640 raw points and trigger index, then re-run `App_ResampleWindow` with a new pre? But the raw 640 points are at old sample rate; changing timebase changes sample rate, so new window length in samples differs. However, for a **horizontal zoom** of the same captured record, we can keep the time axis in seconds and resample the record to a different number of points? We only have 320 px. If we keep the captured record's time span fixed and change tdiv, the full screen span changes; we can crop/expand. To maintain correct time axis:
  - Stored record spans `N_old / sps_old` seconds. New full screen spans `320 / sps_new` seconds. If new span <= old span, crop a 320-sample-equivalent segment at new rate around trigger (resample old record to new rate). If new span > old span, we lack data; could display old record centered with blank sides, or upscale (duplicate) to fill, but time axis would be wrong if fill. Could show only covered part and blank elsewhere; then waveform width changes, which is visible and correct. This is a real zoom. But complex, and s_view only 320 points; raw s_mv1 640 has more; trigger index/frac is not stored after resample. Could store trigger index and raw. Too much.
  - And even for zoom-in, vertical/horizontal interpolation on UI at 320 points per frame might be okay but adds code/CPU. Not needed.

Thus A.

But perhaps we can solve user expectation by **automatically rearming on timebase change in SINGLE DONE**, so that a new capture at new timebase will occur, and the status bar changes. The waveform remains old until trigger; but maybe user rotates timebase, sees status bar change, and soon a new trigger arrives; if signal periodic, new waveform at new timebase appears. In SINGLE, after DONE, rearming on setting change is a reasonable behavior: changing timebase means you want a new capture. If no trigger, old frame remains but status bar new; mismatch persisted only until trigger. Could clear old frame? Hmm.
- If we rearm automatically, we lose "single done" state on any timebase change, but user explicitly changed setting; likely wants new capture. Yet if they just wanted to inspect the captured frame at a different horizontal scale, this re-acquires and may not trigger, leaving them worse.
- Not choose.

What does "参数栏显示的横轴单格时间长度确实变化了" exactly mean? Maybe they are in SINGLE mode, **before** capture? Let's parse: "在single模式下，捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度确实变化了，但是波形区的波形并没有真的改变". Yes after capture.

A real oscilloscope in SINGLE/STOP: if you turn time/div, it usually **zooms the displayed waveform horizontally** because it has acquisition memory. Our scope lacks memory; the honest UI should indicate the setting is pending. Freezing the bar is acceptable if explained.

Could we implement a **simple horizontal zoom of the frozen 320-point frame** as a display-only feature, while keeping status bar old? That would make waveform change, but the time axis label would be wrong if status bar old. If status bar new, waveform scaling could be tied to new tdiv; then user sees change, but data is interpolated and not a true acquisition. Is that better? It would satisfy the user's expectation visually but misrepresent time. The project emphasizes correctness; no.

Maybe there is a "captured frame's timebase" concept we can display in the status bar, plus a **small pending arrow** in the time field: e.g., `"1.00ms/div"` old, and when pending draw `"->"` at x=207? 2 chars 12 px overlaps MODE. Could shorten `"1.00ms"` without `/div`? The status bar currently `"1.00ms/div"`; maybe enough space if we use a 1-char suffix. At 1.00ms, string 10 chars x6=60, ends 206; 4 px gap. A 1-char `*` at x=206 would overlap by 2 px? Font small width likely 6. Could draw `*` at x=204 over the last `/div`? No.
- Could use a pixel dot at x=207, y=... 2x2; not self-explanatory.
- Could display `SET` at far right, x=284. Status bar has unused 284-320. If pending, draw `SET` amber at x=284. This is clear enough with docs. But the user didn't ask for indicator; adding is fine if we explain. It requires:
  - Add `uint8_t setting_pending;` to StatusBar_Info.
  - In StatusBar.c draw if pending: `Lcd_DrawString(284, y, "SET", small, VIEW_COLOR_HOLD, bg);` But "SET" may be confused with settings. Use `"PEND"` 4 chars=24 px at 284 -> 308, fits; clearer "pending". Or `"NEW"`? `PEND` is clear. 4 chars. At 284, width 24, ends 308; fits. `LIMIT` at 260 width 30 ends 290; if both pending and LIMIT, overlap. Could put PEND at 292? 24 px ends 316; but LIMIT ends 290, gap 2. At x=292. That fits. If LIMIT absent, still fine. Use `PEND` at 292? 4*6=24; 292+24=316. Good.
  - `App_DrawBars` sets `sb.setting_pending = (s_view.seq != 0U && s_st.sps != s_view.sps) ? 1 : 0;` But if tdiv changed to a different idx that maps to same actual sps due clamping (e.g., 20us and 25us both 1M; not both in table), pending false. Fine. Better compare tdiv idx? The displayed tdiv derived from s_view.sps; pending if `k_tdiv_us[s_st.tdiv_idx] != displayed_tdiv`; for clamped 20us, displayed tdiv=40us, pending true. Good.
  - But `StatusBar` only draws "PEND" if `setting_pending`. This requires struct change and UI code. Build.
  - Does `App_DrawBars` status bar memcmp include pending; yes zeroed.
  - Could avoid struct change by draw PEND in `App_DrawBars` after StatusBar_Draw; but then it wouldn't clear when pending ends unless StatusBar_Draw redraws full bar (it does fill background every time, so PEND cleared on next draw). Actually StatusBar_Draw fills entire bar; if we draw PEND after, it's overwritten next StatusBar_Draw. But if status bar content doesn't change, App_DrawBars skips StatusBar_Draw, so PEND wouldn't clear/update. Could track. Better struct.
- Is `PEND` necessary? It improves UX. But the requested bug is about waveform not changing; showing PEND reinforces that the new timebase is pending. Good.

However, we must be careful: `s_view.sps` is display frame's sample rate; in AUTO free-run, after timebase change, new frame publishes in ~20 ms, so `s_st.sps == s_view.sps`; no PEND. In NORMAL waiting, no new frame until trigger; PEND shows. In SINGLE DONE, PEND shows. In HOLD, PEND shows. This is correct.
- But `s_view.sps` may be 0 before first frame; use fallback. `setting_pending` false if no frame? If no frame and user changes timebase, status bar shows pending value and no old waveform; no mismatch. So pending false.
- `sb.tdiv_us` display should be based on `s_view.sps`; `sb.sample_rate` based on `s_view.sps`.
- `sb.rate_limited` should be based on displayed frame. If pending timebase clamped, `s_st.rate_limited` true; PEND indicates. Should we still show LIMIT? It would be about pending setting, not displayed. Could leave; maybe confusing. Better add `rate_limited` to frame. Let's consider: If displayed frame is 40k and pending 20us (2M clamped to 1M), StatusBar shows old 40k, no LIMIT? `s_st.rate_limited` true (because requested 2M clamped); it would show LIMIT next to old 40k, which is wrong. But PEND indicates new setting; maybe LIMIT is intended for new setting. Yet status bar now describes displayed frame; LIMIT should match. To be consistent, need frame's rate_limited. Add to `Scope_Frame`? Let's inspect `Scope_Frame` and `App_PublishFrame` exact code to patch. We'll read sections 140-180, 600-720, 800-900, 1220-1290, 1680-1780. Need plan line.
<!-- /reasoning -->

`run_code(call_00_bmnL7iNHisGKkNTTDvig0671)` args: {"code":"// plan: read frame publication, bars, input, and acquisition step; prepare display-timebase fix\nconst r = await tools.ops_read_files({ files: [\n  { path: \"User/App/Src/App_Scope.c\", offset: 136, limit: 60 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 600, limit: 130 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 780, limit: 110 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 1220, limit: 75 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 1680, limit: 110 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== ${it.path} lines ${it.items?.[0]?.line ?? ''} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nreturn \"ok\";\n","description":"Read frame and acquisition code"}

### tool

`run_code(call_00_bmnL7iNHisGKkNTTDvig0671)` → 
== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c lines 136 ==
136: };
137: 
138: typedef struct
139: {
140:     uint8_t  measure_ch;    /* 参数栏测哪个通道：1 / 2 */
141:     uint8_t  show_mode;     /* APP_SHOW_xxx */
142:     uint8_t  vdiv_idx[2];   /* [0]=CH1、[1]=CH2 各自独立的垂直档位 */
143:     uint8_t  tdiv_idx;
144:     uint8_t  running;
145:     uint8_t  rate_limited;
146:     uint8_t  menu;
147:     uint8_t  menu_sel;
148:     uint8_t  trig_src;       /* 触发通道：1 / 2 */
149:     uint8_t  trig_edge;      /* Trigger_Edge：关 / 上升 / 下降 */
150:     uint8_t  trig_mode;      /* APP_TRIG_MODE_xxx */
151:     uint8_t  trig_pre_idx;   /* 0 / 1 / 2 -> 0% / 25% / 50% */
152:     uint8_t  holdoff_idx;    /* 0..APP_HOLDOFF_COUNT-1 */
153:     uint8_t  acq_phase;      /* APP_PHASE_xxx，采集/界面共享 */
154:     uint8_t  single_done;    /* SINGLE 已完成并停采 */
155:     uint8_t  acq_error;      /* 最近一帧采集失败 */
156:     int32_t  trig_level_mv;  /* 触发电平（mV，带符号） */
157:     uint32_t holdoff_until;  /* Holdoff 到期 tick；0 = 无 */
158:     uint32_t sps;
159:     uint32_t tdiv_us;
160: } App_State;
161: 
162: /* 一帧的可显示内容：两路已标定的 mV 值 + 两路各自的测量结果 + 当帧采样率 */
163: typedef struct
164: {
165:     int32_t        mv1[APP_CAP_LEN];
166:     int32_t        mv2[APP_CAP_LEN];
167:     Measure_Result meas[2];  /* [0] = CH1，[1] = CH2：HOLD 时切通道也能立刻显示对应结果 */
168:     uint32_t       sps;
169:     uint32_t       seq;      /* 发布序号，0 表示还没有任何一帧 */
170:     uint8_t        trig;     /* 本帧触发状态，见 APP_TRIG_STATE_xxx */
171:     uint16_t       trig_x;   /* 锁定帧触发点 x；未锁定为 APP_TRIG_X_INVALID */
172: } Scope_Frame;
173: 
174: /* 本帧触发状态（随帧发布，界面任务据此画触发电平标记） */
175: #define APP_TRIG_STATE_OFF      0U   /* 触发关闭：不画标记 */
176: #define APP_TRIG_STATE_LOCKED   1U   /* 找到触发点：灰色虚线 */
177: #define APP_TRIG_STATE_MISSING  2U   /* 没找到触发点：红色虚线 */
178: 
179: /* 触发模式 / 采集相位（s_st 与界面共享的 8 位标量） */
180: #define APP_TRIG_MODE_AUTO      0U
181: #define APP_TRIG_MODE_NORMAL    1U
182: #define APP_TRIG_MODE_SINGLE    2U
183: #define APP_TRIG_MODE_COUNT     3U
184: 
185: #define APP_PHASE_HOLD          0U
186: #define APP_PHASE_ARMED         1U
187: #define APP_PHASE_WAIT          2U
188: #define APP_PHASE_LOCKED        3U
189: #define APP_PHASE_HOLDOFF       4U
190: #define APP_PHASE_DONE          5U
191: #define APP_PHASE_ERROR         6U
192: 
193: #define APP_TRIG_X_INVALID      0xFFFFU
194: 
195: #define APP_PRE_COUNT           3U

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c lines 600 ==
600: }
601: 
602: /* 把一窗 320 点重采样到"真实穿越时刻"为起点（亚采样线性插值）。
603:    index/frac_q16 来自 Trigger_Find：穿越发生在 buf[index] 与 buf[index+1] 之间。
604:    输出第 i 点对应 (index - PRE + i) + frac 个采样周期，
605:    于是第 160 点恰好落在穿越时刻（屏幕中线），触发点不再随采样网格跳动。
606:    就地覆盖是安全的：源下标 a = index - PRE + i 满足 a >= i（index >= PRE）。 */
607: static void App_ResampleWindow(int32_t *buf, uint16_t index, uint16_t frac_q16,
608:                               uint16_t pre)
609: {
610:     uint32_t i;
611:     uint32_t a;
612:     int32_t  v0;
613:     int32_t  v1;
614: 
615:     /* 调用方 App_Capture 已经校验；这里再守一次，避免坏参数越界读。 */
616:     if ((pre > index) ||
617:         (((uint32_t)index - (uint32_t)pre + APP_CAP_LEN) >= APP_CAP_RAW))
618:     {
619:         return;
620:     }
621: 
622:     for (i = 0U; i < APP_CAP_LEN; i++)
623:     {
624:         a  = (uint32_t)index - (uint32_t)pre + i;
625:         v0 = buf[a];
626:         v1 = buf[a + 1U];
627: 
628:         buf[i] = v0 + (int32_t)(((int64_t)(v1 - v0) * (int32_t)frac_q16) /
629:                                 (int64_t)65536);
630:     }
631: }
632: 
633: /* AUTO 电平：取整段采集里信号最小值/最大值的中间点。
634:    单极性信号（PWM、逻辑电平）最低就是 0 V，在默认 0 mV 电平下"先低于
635:    电平减迟滞"永远不成立，触发条件根本不可能满足；取中点则总能落在幅度
636:    内，用户不用先手动调电平。信号是纯直流时取到的也是直流值，仍然找不到
637:    穿越点，会照常回退到自由采样（红线提示）。 */
638: static int32_t App_AutoLevel(const int32_t *mv)
639: {
640:     int32_t  lo = mv[0];
641:     int32_t  hi = mv[0];
642:     uint16_t i;
643: 
644:     for (i = 1U; i < APP_CAP_RAW; i++)
645:     {
646:         if (mv[i] < lo)
647:         {
648:             lo = mv[i];
649:         }
650:         if (mv[i] > hi)
651:         {
652:             hi = mv[i];
653:         }
654:     }
655: 
656:     return (lo + hi) / 2;
657: }
658: 
659: /* 采一整段 -> 换算成 mV -> 找触发点 -> 对齐显示窗口。
660:    *win_start  显示窗口在 s_mv1/s_mv2 里的起点：
661:                 触发锁定时为 0（两路已就地重采样，第 160 点就是穿越时刻）；
662:                 没触发 / 触发关闭时是整段里的裸窗口起点。
663:    *trig_state APP_TRIG_STATE_xxx
664:    返回 1 表示 DMA 采集正常完成；失败时不换算、不发布，由调用方置错误态。 */
665: static uint8_t App_Capture(uint32_t sps, uint16_t pre,
666:                            uint16_t *win_start, uint8_t *trig_state,
667:                            uint16_t *trig_x)
668: {
669:     uint16_t i;
670:     uint8_t  status;
671:     uint16_t start = (uint16_t)APP_TRIG_PRE;
672:     uint8_t  state = APP_TRIG_STATE_OFF;
673:     uint16_t tx    = APP_TRIG_X_INVALID;
674: 
675:     if (pre >= APP_CAP_LEN)
676:     {
677:         pre = (uint16_t)(APP_CAP_LEN - 1U);
678:     }
679: 
680:     *win_start  = start;
681:     *trig_state = state;
682:     *trig_x     = tx;
683: 
684:     status = (uint8_t)ADC_Drv_CaptureStart(s_raw, APP_CAP_RAW);
685:     if (status == (uint8_t)ADC_DRV_OK)
686:     {
687:         status = (uint8_t)ADC_Drv_CaptureWait(App_CaptureTimeoutMs(sps));
688:         (void)ADC_Drv_CaptureStop();
689:     }
690: 
691:     /* 失败时不用旧缓冲凑一帧：上一帧的波形比"把旧数据当新数据"更诚实。 */
692:     if (status != (uint8_t)ADC_DRV_OK)
693:     {
694:         s_st.acq_error = 1U;
695:         return 0U;
696:     }
697:     s_st.acq_error = 0U;
698: 
699:     for (i = 0U; i < APP_CAP_RAW; i++)
700:     {
701:         s_mv1[i] = Frontend_RawToMv(FRONTEND_CH1, ADC_Drv_WordCh1(s_raw[i]));
702:         s_mv2[i] = Frontend_RawToMv(FRONTEND_CH2, ADC_Drv_WordCh2(s_raw[i]));
703:     }
704: 
705:     if (s_st.trig_edge != (uint8_t)TRIGGER_EDGE_OFF)
706:     {
707:         Trigger_Config  cfg;
708:         Trigger_Point   tp;
709:         const int32_t  *ch;
710:         uint8_t         mode = s_st.trig_mode;
711: 
712:         App_TriggerConfig(&cfg, pre);
713:         ch = (s_st.trig_src == 2U) ? s_mv2 : s_mv1;
714: 
715:         state = APP_TRIG_STATE_MISSING;      /* 先假定找不到 */
716:         tp    = Trigger_Find(ch, (uint16_t)APP_CAP_RAW, &cfg);
717: 
718:         /* AUTO 电平只在 AUTO 模式回退；NORMAL/SINGLE 必须严格按用户电平，
719:            否则单次触发会"自己改电平然后触发"，不可解释。 */
720:         if ((tp.index < 0) && (mode == APP_TRIG_MODE_AUTO))
721:         {
722:             int32_t auto_level = App_AutoLevel(ch);
723: 
724:             if (auto_level != cfg.level_mv)
725:             {
726:                 cfg.level_mv = auto_level;
727:                 tp = Trigger_Find(ch, (uint16_t)APP_CAP_RAW, &cfg);
728:                 if (tp.index >= 0)
729:                 {

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c lines 780 ==
780:     s_frame.sps    = sps;
781:     s_frame.trig   = trig_state;
782:     s_frame.trig_x = trig_x;
783:     s_frame.seq++;
784:     s_have_frame = 1U;
785: 
786:     (void)xSemaphoreGive(s_lock);
787: }
788: 
789: /* 界面任务取最新一帧；返回 1 表示拿到了比上次更新的帧 */
790: static uint8_t App_PullFrame(void)
791: {
792:     uint8_t got = 0U;
793: 
794:     if (s_lock == NULL)
795:     {
796:         return 0U;
797:     }
798: 
799:     if (xSemaphoreTake(s_lock, portMAX_DELAY) != pdPASS)
800:     {
801:         return 0U;
802:     }
803: 
804:     if ((s_have_frame != 0U) && (s_frame.seq != s_view.seq))
805:     {
806:         (void)memcpy(s_view.mv1, s_frame.mv1, sizeof(s_view.mv1));
807:         (void)memcpy(s_view.mv2, s_frame.mv2, sizeof(s_view.mv2));
808:         s_view.meas[0] = s_frame.meas[0];
809:         s_view.meas[1] = s_frame.meas[1];
810:         s_view.sps    = s_frame.sps;
811:         s_view.trig   = s_frame.trig;
812:         s_view.trig_x = s_frame.trig_x;
813:         s_view.seq    = s_frame.seq;
814:         got = 1U;
815:     }
816: 
817:     (void)xSemaphoreGive(s_lock);
818: 
819:     return got;
820: }
821: 
822: /* ------------------------------------------------------------------ */
823: /* 绘制                                                                */
824: /* ------------------------------------------------------------------ */
825: 
826: static void App_DrawBars(void)
827: {
828:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
829:     static uint8_t        s_sb_valid;
830: 
831:     StatusBar_Info sb;
832:     ParamBar_Info  pb;
833: 
834:     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
835:     (void)memset(&sb, 0, sizeof(sb));
836: 
837:     sb.channel      = s_st.measure_ch;
838:     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
839:     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
840:     sb.tdiv_us      = s_st.tdiv_us;
841:     sb.sample_rate  = s_st.sps;
842:     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
843:     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
844:     sb.running      = s_st.running;
845:     sb.rate_limited = s_st.rate_limited;
846:     sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
847: 
848:     /* 状态栏内容在多数帧里不变，整条重画要 14 KB，值得跳过 */
849:     if ((s_sb_valid == 0U) || (memcmp(&s_sb_prev, &sb, sizeof(sb)) != 0))
850:     {
851:         StatusBar_Draw(&sb);
852:         s_sb_prev  = sb;
853:         s_sb_valid = 1U;
854:     }
855: 
856:     pb.channel   = s_st.measure_ch;
857:     /* 暂停(HOLD)时保留最后一帧的测量值：大多数示波器都是这样，
858:        波形冻结住、数值也跟着冻结，方便读数。只看是否采到过数据。
859:        两路的测量结果随同一帧发布，所以 HOLD 时按 KEY1 切通道，
860:        参数栏会立刻换成另一路在最后一帧上的结果，不会停在旧通道。 */
861:     if (s_view.seq != 0U)
862:     {
863:         const Measure_Result *m = &s_view.meas[(s_st.measure_ch == 1U) ? 0U : 1U];
864: 
865:         pb.valid     = m->valid;
866:         pb.freq_mhz  = m->freq_mhz;
867:         pb.period_us = m->period_us;
868:         pb.vpp_mv    = m->vpp_mv;
869:         pb.rms_mv    = m->rms_mv;
870:         pb.mean_mv   = m->mean_mv;
871:     }
872:     else
873:     {
874:         pb.valid     = 0U;
875:         pb.freq_mhz  = 0;
876:         pb.period_us = 0;
877:         pb.vpp_mv    = 0;
878:         pb.rms_mv    = 0;
879:         pb.mean_mv   = 0;
880:     }
881:     ParamBar_Draw(&pb);
882: }
883: 
884: /* 把 dB 谱线合成为一条 320 点"假波形"：
885:    dB(0..-60) -> y(22..211) -> mV（按 APP_FFT_VDIV 的换算反推）。
886:    复用 WaveView 的好处：网格、脏行、行指纹、触发电平线的隐藏
887:    全部沿用现成逻辑，频谱也能保持增量刷新的帧率。 */
888: static void App_BuildSpectrum(const Fft_Result *fft)
889: {

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c lines 1220 ==
1220: /* 自动设置一次：只改 V/div 与 Time/div，触发源/边沿/电平都不动
1221:    （电平的 AUTO 在采集路径里：找不到触发点时自动取信号中点）。
1222:    菜单里按 KEY4 时用当前屏幕帧先算一遍；随后界面任务每拉到一帧新数据
1223:    再算几遍（s_auto_pass），这样量程/时基已经换过之后的数据也能参与决策。 */
1224: static void App_AutoSetup(const int32_t *mv1, const int32_t *mv2,
1225:                           const Measure_Result meas[2])
1226: {
1227:     App_AutoVdiv(mv1, mv2);
1228:     App_AutoTdiv(meas);
1229: }
1230: 
1231: /* 返回 1 表示需要重画 */
1232: static uint8_t App_HandleMain(int16_t d1, int16_t d2, uint8_t key)
1233: {
1234:     uint8_t redraw = 0U;
1235: 
1236:     if (key == 1U)                  /* KEY1：切换当前通道（测量 + 触发源） */
1237:     {
1238:         s_st.measure_ch = (s_st.measure_ch == 1U) ? 2U : 1U;
1239:         s_st.trig_src   = s_st.measure_ch;   /* 选中的通道同时成为触发源 */
1240:         App_ClampLevel();                    /* 触发通道换了，±5 格范围可能变 */
1241:         redraw          = 1U;
1242:     }
1243:     else if (key == 2U)
1244:     {
1245:         s_st.menu     = 1U;
1246:         s_st.menu_sel = 0U;
1247:         redraw        = 1U;
1248:     }
1249:     else if (key == 3U)                 /* KEY3：显示模式循环（含 FFT） */
1250:     {
1251:         s_st.show_mode = (uint8_t)((s_st.show_mode + 1U) % 4U);
1252:         redraw         = 1U;
1253:     }
1254:     else if (key == 4U)
1255:     {
1256:         App_ToggleRun();
1257:         redraw = 1U;
1258:     }
1259: 
1260:     /* 编码器1：当前通道的垂直档位（两路各自独立，KEY1 决定调哪一路） */
1261:     if (d1 != 0)
1262:     {
1263:         uint8_t ch = (uint8_t)(s_st.measure_ch - 1U);
1264: 
1265:         s_st.vdiv_idx[ch] = App_ClampStep(s_st.vdiv_idx[ch], d1, APP_VDIV_COUNT);
1266:         App_ApplyRanges();
1267:         App_ClampLevel();   /* 触发通道的 ±5 格范围可能跟着变 */
1268:         redraw = 1U;
1269:     }
1270:     if (d2 != 0)
1271:     {
1272:         s_st.tdiv_idx = App_ClampStep(s_st.tdiv_idx, d2, APP_TDIV_COUNT);
1273:         App_Timebase();
1274:         redraw = 1U;
1275:     }
1276: 
1277:     return redraw;
1278: }
1279: 
1280: /* ------------------------------------------------------------------ */
1281: /* 前端标定（逐通道、逐量程的两点法）                                   */
1282: /* ------------------------------------------------------------------ */
1283: 
1284: /* 把当前步骤的提示画到波形区中央（会先把提示条所在的行清成背景色） */
1285: static void App_CalDraw(void)
1286: {
1287:     char line[52];
1288: 
1289:     if (s_cal_step == APP_CAL_GND)
1290:     {
1291:         (void)snprintf(line, sizeof(line), "CAL CH%u/%s GND KEY4  K1:CH K2:ESC",
1292:                        (unsigned)s_cal_ch, Frontend_RangeLetter(s_cal_ch));
1293:     }
1294:     else if (s_cal_step == APP_CAL_SPAN)

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c lines 1680 ==
1680:     uint32_t       sps;
1681:     uint32_t       now;
1682:     uint16_t       win_start;
1683:     uint16_t       trig_x;
1684:     uint16_t       pre;
1685:     uint8_t        trig_state;
1686:     uint8_t        mode;
1687:     uint8_t        edge;
1688:     uint8_t        found;
1689:     uint8_t        published;
1690:     uint8_t        pub_state;
1691:     uint16_t       pub_x;
1692:     Measure_Result meas[2];
1693: 
1694:     /* HOLD：不采集，直接把 CPU 让出去。SINGLE 完成后 running=0 但相位要
1695:        保持 DONE，主界面角标才能显示 SINGLE DONE，不能被 HOLD 覆盖。 */
1696:     if (s_st.running == 0U)
1697:     {
1698:         if (s_st.acq_phase != APP_PHASE_DONE)
1699:         {
1700:             taskENTER_CRITICAL();
1701:             s_st.acq_phase = APP_PHASE_HOLD;
1702:             taskEXIT_CRITICAL();
1703:         }
1704:         return 0U;
1705:     }
1706: 
1707:     /* 单次已完成，但 running 还没来得及被主循环看到：不要重采。 */
1708:     if (s_st.single_done != 0U)
1709:     {
1710:         return 0U;
1711:     }
1712: 
1713:     /* 参数各自是原子标量，先取到本地，保证一帧内用的是同一组值 */
1714:     sps  = s_st.sps;
1715:     pre  = App_PreSamples();
1716:     mode = s_st.trig_mode;
1717:     edge = s_st.trig_edge;
1718: 
1719:     /* 采集期间不刷屏：避免 SPI 电流尖峰耦合进采样窗口（见 APP_SERIALIZE_ACQ_DRAW） */
1720:     App_BusLock();
1721:     (void)App_Capture(sps, pre, &win_start, &trig_state, &trig_x);
1722:     App_BusUnlock();
1723: 
1724:     /* 只看本次采集的错误标志：成功时 App_Capture 已清零，不能让上一帧
1725:        遗留的 ERROR 相位把恢复后的采集永久挡在门外。 */
1726:     if (s_st.acq_error != 0U)
1727:     {
1728:         taskENTER_CRITICAL();
1729:         s_st.acq_phase = APP_PHASE_ERROR;
1730:         taskEXIT_CRITICAL();
1731:         return 0U;
1732:     }
1733: 
1734:     /* 采集期间用户可能改了运行状态/模式/边沿/预触发：这一帧的窗口和触发
1735:        条件已经对不上，直接丢弃，等下一帧按新设置采。丢帧不发布，屏幕保持
1736:        上一帧，不会闪出半帧旧数据。 */
1737:     if ((s_st.running == 0U) || (mode != s_st.trig_mode) ||
1738:         (edge != s_st.trig_edge) || (pre != App_PreSamples()))
1739:     {
1740:         taskENTER_CRITICAL();
1741:         s_st.acq_phase = (s_st.running != 0U) ? APP_PHASE_ARMED
1742:                                               : APP_PHASE_HOLD;
1743:         taskEXIT_CRITICAL();
1744:         return 0U;
1745:     }
1746: 
1747:     found = (trig_state == APP_TRIG_STATE_LOCKED) ? 1U : 0U;
1748:     now   = (uint32_t)xTaskGetTickCount();
1749: 
1750:     /* 触发策略决定这一帧是发布、保持上一帧，还是 SINGLE 完成后停采。 */
1751:     published = App_TriggerPolicyStep(found, trig_x, now,
1752:                                       &pub_state, &pub_x);
1753:     if (published == 0U)
1754:     {
1755:         return 0U;
1756:     }
1757: 
1758:     /* 波形和测量必须用同一份缓冲（同一个显示窗口）。两路都测：HOLD 时按
1759:        KEY1 切通道，要能立刻显示另一路的最后一帧结果。 */
1760:     Measure_Analyze(&s_mv1[win_start], APP_CAP_LEN, sps, &meas[0]);
1761:     Measure_Analyze(&s_mv2[win_start], APP_CAP_LEN, sps, &meas[1]);
1762: 
1763:     App_PublishFrame(meas, sps, win_start, pub_state, pub_x);
1764: 
1765:     return 1U;
1766: }
1767: 
1768: uint8_t App_Scope_UiStep(void)
1769: {
1770:     int16_t d1;
1771:     int16_t d2;
1772:     uint8_t key;
1773:     uint8_t redraw = 0U;
1774: 
1775:     d1  = EncoderDrv_ReadDelta(ENCODER_DRV_1);
1776:     d2  = EncoderDrv_ReadDelta(ENCODER_DRV_2);
1777:     key = Key_GetNum();
1778: 
1779:     /* 标定模式：只处理 KEY1（换通道）/ KEY2（取消）/ KEY4（采当前点），
1780:        编码器不参与；提示直接画在波形区中央，不走常规重绘。 */
1781:     if (s_cal_step != APP_CAL_IDLE)
1782:     {
1783:         if (s_cal_step == APP_CAL_DONE)
1784:         {
1785:             if ((xTaskGetTickCount() >= s_cal_deadline) || (key == 2U) || (key == 4U))
1786:             {
1787:                 App_CalFinish();
1788:             }
1789:         }
ok
File sandbox enforcement is partial on this host.

### assistant

_reasoning_: We read `App_PublishFrame` around 780; need signature start 760 maybe. We know. Need decide patch. Let's inspect `App_PublishFrame` lines 760-788 and maybe `App_Scope_Init` 1580? Use plan.
<!-- /reasoning -->

`run_code(call_00_rD9CzIXyoaPagjWz4YjV4009)` args: {"code":"// plan: read publication and init sections to place the display-timebase patch precisely\nconst r = await tools.ops_read_files({ files: [\n  { path: \"User/App/Src/App_Scope.c\", offset: 760, limit: 32 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 1580, limit: 80 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== lines ${it.items?.[0]?.line ?? ''} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nreturn \"ok\";\n","description":"Read publication and init code"}

### tool

`run_code(call_00_rD9CzIXyoaPagjWz4YjV4009)` → 
== lines 760 ==
760:    win_start 是显示窗口在整段采集里的起点（触发点左侧），
761:    只发布这一窗 320 点，界面层不需要知道触发搜索的存在。 */
762: static void App_PublishFrame(const Measure_Result meas[2], uint32_t sps,
763:                              uint16_t win_start, uint8_t trig_state,
764:                              uint16_t trig_x)
765: {
766:     if (s_lock == NULL)
767:     {
768:         return;
769:     }
770: 
771:     if (xSemaphoreTake(s_lock, portMAX_DELAY) != pdPASS)
772:     {
773:         return;
774:     }
775: 
776:     (void)memcpy(s_frame.mv1, &s_mv1[win_start], sizeof(s_frame.mv1));
777:     (void)memcpy(s_frame.mv2, &s_mv2[win_start], sizeof(s_frame.mv2));
778:     s_frame.meas[0] = meas[0];
779:     s_frame.meas[1] = meas[1];
780:     s_frame.sps    = sps;
781:     s_frame.trig   = trig_state;
782:     s_frame.trig_x = trig_x;
783:     s_frame.seq++;
784:     s_have_frame = 1U;
785: 
786:     (void)xSemaphoreGive(s_lock);
787: }
788: 
789: /* 界面任务取最新一帧；返回 1 表示拿到了比上次更新的帧 */
790: static uint8_t App_PullFrame(void)
791: {

== lines 1580 ==
1580:     s_st.show_mode    = APP_SHOW_BOTH;
1581:     s_st.vdiv_idx[0]  = 2U;      /* CH1：500 mV/div */
1582:     s_st.vdiv_idx[1]  = 2U;      /* CH2：500 mV/div */
1583:     s_st.tdiv_idx     = 5U;      /* 1.00 ms/div -> 40 kSa/s */
1584:     s_st.running      = 0U;      /* 上电先停在 HOLD，等用户按 KEY4 再开始测量 */
1585:     s_st.rate_limited = 0U;
1586:     s_st.menu         = 0U;
1587:     s_st.menu_sel     = 0U;
1588:     s_st.trig_src     = 1U;                          /* 默认在 CH1 上触发 */
1589:     s_st.trig_edge    = (uint8_t)TRIGGER_EDGE_RISING;/* 默认上升沿 */
1590:     s_st.trig_level_mv = 0;                          /* 默认以 0 V 为触发电平 */
1591:     s_st.trig_mode    = APP_TRIG_MODE_AUTO;          /* 默认 AUTO：与旧版自由运行一致 */
1592:     s_st.trig_pre_idx = 2U;                          /* 默认 50% 预触发 = 160 点 */
1593:     s_st.holdoff_idx  = 0U;                          /* 默认无 Holdoff */
1594:     s_st.acq_phase    = APP_PHASE_HOLD;              /* 上电 HOLD */
1595:     s_st.single_done  = 0U;
1596:     s_st.acq_error    = 0U;
1597:     s_st.holdoff_until = 0U;
1598: 
1599:     (void)memset(&s_frame, 0, sizeof(s_frame));
1600:     (void)memset(&s_view, 0, sizeof(s_view));
1601:     s_frame.trig_x = APP_TRIG_X_INVALID;
1602:     s_view.trig_x  = APP_TRIG_X_INVALID;
1603:     s_phase_last   = APP_PHASE_HOLD;
1604:     s_have_frame   = 0U;
1605: 
1606:     /* 帧交接互斥量：调度器启动前创建也是合法的 */
1607:     s_lock = xSemaphoreCreateMutex();
1608:     configASSERT(s_lock != NULL);
1609: 
1610:     /* 屏刷 / 采集互斥量：让 ADC 采样与 LCD SPI 突发不同时发生 */
1611:     s_bus_lock = xSemaphoreCreateMutex();
1612:     configASSERT(s_bus_lock != NULL);
1613: 
1614:     Lcd_Init();
1615:     Lcd_Backlight(1U);
1616: 
1617:     EncoderDrv_Reset();
1618: 
1619:     App_Timebase();
1620:     App_ApplyRanges();
1621: 
1622:     View_DrawFrame();
1623: 
1624:     /* 上电停在 HOLD：提示用户按运行键。
1625:        这行字只需画一次，第一次真正采集重画波形区时会被整片覆盖掉。 */
1626:     WaveView_DrawMessage("PRESS KEY4 TO RUN");
1627: 
1628:     App_DrawBars();
1629: }
1630: 
1631: /* ------------------------------------------------------------------ */
1632: /* 界面重绘（带总线锁超时）                                             */
1633: /* ------------------------------------------------------------------ */
1634: 
1635: /* 取总线锁最长等 20 ms：40 kSa/s 下一帧采集约 16 ms + 处理约 2 ms，
1636:    采集任务放手后会显式让出 1 tick，所以界面任务几乎总能在下一轮拿到锁；
1637:    慢时基下一帧要几百毫秒，等不到就先记着，下一轮再试。 */
1638: #define APP_UI_BUS_WAIT_MS  20U
1639: 
1640: /* 画一帧波形 + 上下条带（菜单打开时连弹窗一起画）。
1641:    返回 1 = 已画完并放锁；0 = 锁被采集任务占着，本帧先不画。 */
1642: static uint8_t App_UiDrawFrame(void)
1643: {
1644:     if (App_BusLockWait(APP_UI_BUS_WAIT_MS) == 0U)
1645:     {
1646:         return 0U;
1647:     }
1648: 
1649:     App_DrawWave();
1650:     App_DrawBars();
1651: 
1652:     /* 本帧刚按 KEY2 进入菜单：弹窗也要在这一帧画出来。
1653:        否则要等到菜单里产生一次输入（转编码器）才会刷新，
1654:        表现为"按 KEY2 没反应，转一下编码器菜单才出现"。 */
1655:     if (s_st.menu != 0U)
1656:     {
1657:         App_DrawMenu();
1658:     }
1659: 
ok
File sandbox enforcement is partial on this host.

### assistant

_reasoning_: Why App_Scope_Init starts at 1580 but earlier said 1226-1268; code shifted. Fine.

Need decide whether to edit only StatusBar or add pending and rate_limited. Let's reason from user expectation and minimal patch.

The bug is not that status bar changes; it's that waveform doesn't. Two ways:
- Make status bar not change (honest display).
- Make waveform change (horizontal zoom/reacquire).
The user didn't specify desired; but likely wants waveform to change. Is there any chance our architecture can do a correct horizontal zoom? Let's explore more. If we can implement a reasonable horizontal zoom, maybe better than freezing. But constraints: timebase changes sample rate; the last frame is 320 points with trigger at pre. We could re-render the last **raw 640-point capture** at the new timebase if we retained raw and trigger. But we don't retain raw after resample; we could. However, new timebase could be slower than captured record; no data. Could show the captured record at its original time scale on the new grid, which is the same as leaving waveform unchanged. Horizontal zoom-in could show subset; zoom-out could show full plus blanks. But the status bar would show new timebase, and the waveform would be a zoom of old data—not new acquisition. For a stopped scope, that's a legitimate "zoom" feature, but it changes semantics of time/div from "acquisition rate" to "display scale". The project currently uses time/div to set ADC sample rate; in STOP, changing it doesn't re-acquire. A real scope's time/div is acquisition scale; in STOP, horizontal zoom is often a separate knob/menu. So freezing is more consistent.
- Also implementing correct zoom is sizable and could introduce bugs; user asked bug fix, not feature.

Thus A.

Now, how to present: We can say "根因是状态栏读的是待生效时基，波形是已冻结帧；单次停采后没有新帧，二者必然不一致。修复把状态栏改为跟当前帧走，并在有待生效时基时显示 PEND；菜单仍显示将要生效的值。这样转动编码器不会再出现‘参数变了波形没变’，但要注意：SINGLE 已停采，改时基只对下一次采集生效，按 KEY4 重新武装后才会用新时基。" This manages expectation. If they wanted zoom, they can ask; but likely acceptable.

Should we add PEND? It adds value. But adding a new status field may require UI changes and build; manageable. However, the user only asked fix; adding PEND is reasonable to avoid "encoder no response". Let's do it. Need consider width and `LIMIT` collision. Status bar positions:
- TIME at 146, string max 10 chars -> 60 px, ends 206. MODE at 210. 
- RUN at 238 (4 chars -> 24 px, ends 262). LIMIT at 260 (5 chars -> 30 px, ends 290). Overlap? RUN at 238-262, LIMIT at 260-290, 2 px overlap (maybe actual font width 5? FONT_SMALL_WIDTH likely 6; RUN ends 262, LIMIT starts 260; existing overlap 2). Already existing. PEND at 292 would fit 24 px to 316. Good. If LIMIT not shown, PEND at 292 still fine. If both, gap 2.
- Could draw PEND in `VIEW_COLOR_HOLD` amber at x=292. Or `VIEW_COLOR_SELECT` red? PEND should be amber like hold. Use `VIEW_COLOR_HOLD`.
- Add `uint8_t setting_pending;` to StatusBar_Info. Since `memset` zero, fine. `StatusBar_Draw` draws `PEND` at 292 when `setting_pending != 0`. But status bar full redraw each time means PEND clears when false. Good.
- `App_DrawBars` sets `setting_pending`:
  - Determine `disp_sps = (s_view.seq != 0U && s_view.sps != 0U) ? s_view.sps : s_st.sps;`
  - `disp_tdiv = (s_view.seq != 0U && s_view.sps != 0U) ? (APP_SPS_NUM / s_view.sps) : s_st.tdiv_us;`
  - `sb.tdiv_us = disp_tdiv; sb.sample_rate = disp_sps;`
  - `sb.setting_pending = ((s_view.seq != 0U) && (s_view.sps != s_st.sps)) ? 1U : 0U;` But if tdiv index changed to a clamped value with same sps? E.g., 20us and 25us not both; if same sps, actual display same timebase? `s_st.tdiv_us` may differ? 20us clamps to 40us (sps=1M); 25us also clamps to 40us; table only 20us, 50us. So no.
  - Better compare `disp_tdiv != k_tdiv_us[s_st.tdiv_idx]`. Because if `s_st.tdiv_idx` 0 (20us) and s_view.sps 1M (40us), pending true. If s_st.sps == s_view.sps, timebase same. Use `disp_tdiv != s_st.tdiv_us` (s_st.tdiv_us is actual effective tdiv; for 20us it's 40us; display old 40us; pending false even though requested 20us was clamped and effective is 40us). That's correct: effective timebase didn't change; no pending. The menu shows 20us? Menu shows `k_tdiv_us[s_st.tdiv_idx]` = 20us (requested, not effective), which is a pre-existing issue. Hmm. `App_Timebase` sets `tdiv_idx` to requested, `tdiv_us` to effective; menu displays requested `k_tdiv_us[idx]`, status bar displays effective. At 20us, status bar shows 40us (because limited) and LIMIT; menu shows 20us. That's existing. For pending, compare `disp_tdiv != s_st.tdiv_us` (effective). If old frame 40us, new setting 20us effective 40us, no pending; status bar old 40us and new effective 40us, same; fine. If new setting 50us effective 50us, pending true. Good.
  - However, if s_view.seq == 0 (no frame), display uses s_st, no pending. Good.
- `sb.rate_limited`: To avoid false LIMIT, we can use displayed frame's actual limit. Do we have it? Not stored. We could add `rate_limited` to `Scope_Frame` and `s_view`, but more changes. Or compute from `disp_sps`: `rate_limited` is true only if requested rate was above max. For displayed frame, we don't know requested. Could approximate `(disp_sps == ADC_DRV_RATE_MAX) && (k_tdiv_us[s_st.tdiv_idx]? )`. Not exact. We could leave `s_st.rate_limited`; with PEND, user sees pending. But status bar would show LIMIT for old frame if new setting is limited. This may be acceptable because LIMIT indicates the pending setting is limited, alongside PEND. But status bar's time/div and sample rate old, LIMIT new -> inconsistent. Hmm.
- Better add `rate_limited` to `Scope_Frame`; it's small and easy:
  - `Scope_Frame` add `uint8_t rate_limited;` after `trig` maybe; alignment.
  - `s_view` is `Scope_Frame`? Need check declaration of `s_view`: likely `static Scope_Frame s_frame; static Scope_Frame s_view;` yes from prior. `s_view` same struct. `App_PullFrame` copy `s_view.rate_limited = s_frame.rate_limited;`.
  - `App_PublishFrame` set `s_frame.rate_limited = s_st.rate_limited;`.
  - `App_DrawBars`: `sb.rate_limited = (s_view.seq != 0U) ? s_view.rate_limited : s_st.rate_limited;` But when pending timebase is limited and displayed frame not, PEND shows; LIMIT would not show, which is correct for displayed frame. The menu shows requested, and maybe no LIMIT indicator; user can see PEND. Could show LIMIT only for displayed frame; fine.
  - `App_DrawWave` maybe uses rate_limited? No.
  - This adds a field; size maybe 4 bytes due alignment; flash +? negligible.
- But is `rate_limited` already in `Scope_Frame`? From lines 163-172, no. Add.
- `App_PublishFrame` takes sps; can set `s_frame.rate_limited = s_st.rate_limited` inside; no signature change. Good.
- `App_PullFrame` copy.
- `s_view` init memset zero; fine.
- `App_DrawBars` display rate limited from s_view. If no frame, s_st.

Do we need `trig_x` pending? no.

Now, the parameter bar values: user says "参数栏显示的横轴单格时间长度"—StatusBar; we fix. The bottom ParamBar's period measurement remains from old frame; correct. If they meant bottom param bar, no direct tdiv there; but period value old is correct for old frame. Good.

Implementation steps:
1. Edit ScopeView.h: add `uint8_t setting_pending;` to StatusBar_Info; comment.
2. Edit StatusBar.c: define `STATUS_X_PEND 292U`; draw PEND if setting_pending.
3. Edit App_Scope.c:
   - Scope_Frame add `uint8_t rate_limited;` (maybe after trig).
   - `App_PublishFrame`: set `s_frame.rate_limited = s_st.rate_limited;` (under lock). Need ensure `s_st.rate_limited` is current acquisition's rate limit. `App_Capture`/`App_Timebase` sets; if timebase changes during capture, frame is discarded on settings change? It checks mode/edge/pre but not sps/tdiv! Important: `App_Scope_AcqStep` snapshots sps/pre/mode/edge, but discard condition doesn't check `sps != s_st.sps`. If user changes timebase during capture, the frame is acquired at old sps but `s_st.rate_limited` may now be new; `App_PublishFrame` uses `s_st.rate_limited`, not snapshot. Also `App_DrawBars` display sps from frame, but rate_limited from s_st; potential mismatch. For correctness, pass `rate_limited` snapshot to `App_PublishFrame` or set frame's rate limit based on sps at publish. We need consider.
     - `App_Capture` calls `ADC_Drv_CaptureStart(s_raw, 640)` then wait; `sps` argument is used only for timeout? `ADC_Drv_CaptureStart` uses current sample rate set by `App_Timebase`; if user changes during capture, `s_st.sps` changes but hardware timer changes? `App_Timebase` calls ADC_Drv_SetSampleRate while capture in progress; could alter TIM2 ARR mid-frame. The code discards frame if mode/edge/pre changed, but not sps/tdiv. This is a pre-existing race; for our fix, frame's sps is the snapshot, but hardware may have changed. Hmm.
     - We don't need to solve all; but `rate_limited` should correspond to the frame. Could compute in `App_Scope_AcqStep` from `sps`/`s_st.rate_limited` snapshot before capture. Add local `uint8_t rate_limited = s_st.rate_limited;` and pass to `App_PublishFrame` (signature add). That's more changes. Or set `s_frame.rate_limited` in `App_PublishFrame` from `s_st.rate_limited`; for typical stopped case, no capture, no new frame, so irrelevant. For running, timebase changes between frames, `s_st.rate_limited` is current; new frame's sps current unless changed during capture. The discard check should include sps to avoid mismatch. F2 design said "帧内模式/预触发变化则丢弃该帧"; did not include timebase. Could add `sps != s_st.sps` to discard. But this is beyond bug; might be good.
     - Simpler: don't add rate_limited to frame; leave `s_st.rate_limited`. Since the main bug is timebase, adding rate_limited handling may create more issues. We can leave LIMIT as current setting; with PEND it's arguably a pending indicator. But status bar's LIMIT might be confusing. Maybe acceptable.
   - Add helper `App_DisplaySps` near App_DrawBars:
```
static uint32_t App_DisplaySps(void)
{
    return ((s_view.seq != 0U) && (s_view.sps != 0U)) ? s_view.sps : s_st.sps;
}
```
   - In `App_DrawBars`:
```
uint32_t disp_sps = App_DisplaySps();
...
sb.tdiv_us = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
sb.sample_rate = disp_sps;
...
sb.setting_pending = ((s_view.seq != 0U) &&
                      (APP_SPS_NUM / s_view.sps != s_st.tdiv_us)) ? 1U : 0U;
```
   Need ensure `s_view.sps != 0` before division; helper returns nonzero? If s_view.seq nonzero but sps 0, helper fallback s_st; but pending expression division by zero. Guard `s_view.sps != 0U`.
```
sb.setting_pending = ((s_view.seq != 0U) && (s_view.sps != 0U) &&
                      ((APP_SPS_NUM / s_view.sps) != s_st.tdiv_us)) ? 1U : 0U;
```
   - But `s_st.tdiv_us` is effective for pending; if user selects tdiv that yields same effective timebase (clamped), no PEND; fine.
   - `sb.rate_limited = s_st.rate_limited` remains. Could set `sb.rate_limited = (s_view.seq != 0U && s_view.sps != s_st.sps) ? 0?` No. Leave.
   - `sb.tdiv_us` derived from `disp_sps`; if `disp_sps` is 0, fallback. `APP_SPS_NUM` constant 40M. Status bar uses actual sample rate; if s_view.sps 40k -> 1000us. Good.
   - `sb.sample_rate = disp_sps`.
   - In `App_DrawMenu`, no change (pending).
4. Build. Need edit files. The file policy read-only; tool edit may prompt. We need do sequential edits; perhaps use `tools.edit` with exact strings. We need be careful CRLF? `ops_read_files` text; edit tool handles. We can use edit with unique strings. Since file policy read-only, approval may be asked; we can attempt.

But before editing, consider whether PEND indicator is necessary. It requires modifying 3 files (ScopeView.h, StatusBar.c, App_Scope.c) instead of 1. The user asked bug fix; adding UI indicator is reasonable. But if approval prompts, more work. Could skip PEND to minimize. Yet without PEND, rotation in SINGLE DONE yields no visible change (status bar frozen), which may confuse. The user's complaint was that status bar changes and waveform doesn't; if both freeze, they may say "encoder broken". PEND at least shows a change. I'd add it. But "PEND" maybe cryptic; use "SET" or "NEW"? "PEND" means pending. Could use "PENDING" but width 7*6=42, starts 276 -> 318; overlaps LIMIT at 260-290 if LIMIT shown. "PEND" 24 px at 292 fits. The status bar doc line can explain `PEND`. Use `VIEW_COLOR_HOLD` amber. Good.
- Need update `StatusBar.c` top comment to include `PEND`? Could add. Not necessary but good.
- `StatusBar_Info` comment.
- `App_DrawBars` comment: status bar uses displayed frame's timebase; pending shown as PEND; menu shows pending.
- Does `ScopeView.h` have `setting_pending` field; `memset` zero. Good.
- Build.

But what about `ParamBar`? It has measurements; no timebase. Fine.

Potential issue: `s_view` is a `Scope_Frame` and `s_view.seq` set; `App_DrawBars` may be called before `s_view` initialized? App_Scope_Init memsets to zero; okay.
Potential issue: `App_DisplaySps` function defined after `s_view`; yes near line 826.
Potential issue: `APP_SPS_NUM` is `40000000UL`; division. Good.
Potential issue: `StatusBar_Draw` draws PEND after LIMIT; if both, PEND at 292 doesn't overlap. Good.
Potential issue: `StatusBar_Draw` is also called elsewhere? Search. It's likely only App_DrawBars and maybe View_DrawFrame? View_DrawFrame may draw blank status bar? Search. Use grep. But adding field zero-initialized by callers? Search `StatusBar_Info`. Only App. Fine.
Potential issue: `StatusBar_Draw` uses `info->setting_pending`; if other code initializes struct with designated? Search. We'll check.
Potential issue: `App_DrawBars` `sb.setting_pending` compare `s_st.tdiv_us`, but `s_st.tdiv_us` can be 0 before App_Timebase? Init calls App_Timebase before first App_DrawBars; fine.
Potential issue: In `App_Scope_UiStep`, after timebase change in SINGLE DONE, `redraw=1` -> `App_UiDrawFrame` draws wave + bars. `App_DrawWave` may redraw old waveform; `App_DrawBars` status bar shows PEND and old timebase. Good.
- Does `App_DrawBars` get called when `redraw`? Yes.
- Does `App_DrawWave` invalidate because `s_draw_pending`? It redraws; old waveform. Fine.

Should we also fix `rate_limited`? Let's inspect `App_Timebase` and `rate_limited` semantics. At 20us, `s_st.rate_limited=1`; status bar old frame timebase 1ms but LIMIT shows if user sets 20us in SINGLE DONE. That is another false indication. PEND plus LIMIT might be interpreted as "pending setting is limited"; but status bar timebase is old. Could be confusing. We can make LIMIT display only when no pending, or derive from displayed frame. E.g.:
```
sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
```
Then in pending state, LIMIT hidden; PEND shown. When pending is applied/new frame, rate_limited shows if actual frame limited. But if new frame is not yet published and `setting_pending` true, hiding LIMIT is fine. If s_view.seq==0, no pending; s_st.rate_limited shows. If displayed frame itself was limited and user changes to another pending, LIMIT hidden though displayed frame limited; but it shows PEND. Could keep. This is simple and avoids false LIMIT. But is hiding a real property of displayed frame okay? The displayed frame was limited; but we're showing old timebase, so LIMIT should perhaps show. Hmm.
- Add `rate_limited` to frame is more correct. Let's weigh complexity:
  - Add field to `Scope_Frame`; set in `App_PublishFrame` from `s_st.rate_limited`. But when frame published, `s_st.rate_limited` corresponds to `sps` snapshot? In `App_Scope_AcqStep`, `sps` snapshot; `App_Timebase` may change during capture; but discard condition doesn't check sps. We could add `rate_limited` parameter to `App_PublishFrame` from a snapshot local `rlim = s_st.rate_limited;` at start. But then if `s_st.rate_limited` changes during capture, frame's rate limit matches snapshot sps. `App_PullFrame` copies. This is clean:
    - In `App_Scope_AcqStep`, add `uint8_t rlim;` and `rlim = s_st.rate_limited;` with other snapshots.
    - Add `sps`/`rlim` to discard condition? If `sps != s_st.sps` or `rlim != s_st.rate_limited`, frame's timebase/limit changed; discard. That would also fix timebase changes during capture. Add `(sps != s_st.sps)` to the discard condition; `rlim` maybe if sps same but limit flag changed (unlikely). This is a broader correctness improvement. But F2 plan may not require; no harm.
    - `App_PublishFrame(meas, sps, win_start, pub_state, pub_x, rlim)`; set `s_frame.rate_limited = rlim`. More signature changes.
    - `App_PullFrame` copy.
    - `App_DrawBars` uses `s_view.rate_limited`.
    - `s_view` is Scope_Frame; field.
  - This is ~6 edits; risk of errors. The user reported a specific UI inconsistency; we don't need to fix LIMIT. Avoid scope creep.
- Leave `rate_limited` as is. Maybe add comment that LIMIT reflects pending setting; PEND clarifies. The status bar now shows old timebase but LIMIT could still be new. Is that worse than before? Before, timebase and LIMIT both new; now timebase old, LIMIT new. Could be inconsistent. But only when pending timebase is clamped (20us) and stopped. Edge case. We can set `sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;` to hide it while pending. Then when new frame publishes, pending false, LIMIT from s_st (which is actual). If displayed frame old but pending new, LIMIT hidden; PEND shows. Good enough. But if displayed frame was limited and no pending, s_st.rate_limited should match frame. If timebase changed to same effective rate but `tdiv_idx` different (clamped), pending false, s_st.rate_limited true, frame maybe also limited? Example old frame at 40us (limited), user selects 20us (also 40us effective, limited), pending false; LIMIT true, matches. Fine.
- Use that.

Do we need update docs? User didn't ask; previous docs sync done. This is a bug fix; maybe update TROUBLESHOOTING? Not necessary unless build changes. We can mention behavior. But likely not.

Let's first check if file policy allows edit. We'll try editing ScopeView.h. Need exact string. Add field after `rate_limited` perhaps:
```
    uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */
    uint8_t  setting_pending; /* 1 = 有新时基待生效，显示 PEND */
    uint8_t  fft;
```
Ordering; memset zero. `StatusBar.c` draw PEND. Use `tools.edit`. Then App_Scope helper and assignments. We need be careful `App_DrawBars` has `uint32_t disp_sps`; add. Use edit.

Let's attempt in one run_code program with sequential `tools.edit` calls. But if one denied, subsequent? We can catch errors and report. The file sandbox read-only may allow with approval; tool calls may prompt. We'll call edits sequentially. Use exact strings. First `ScopeView.h`. Then `StatusBar.c`. Then `App_Scope.c` several edits. However, applying multiple edits to App_Scope in one program is okay; if one fails, handle. But the approval might be per program? The `edit` tool has `sandbox_permissions`; if read-only, maybe denied. We can try first edit only, see result. But each run_code is one approval? The environment says file policy read-only; edit may require approval. We should perhaps use `sandbox_permissions: "workspace-write"` with justification? The instructions: "Do not refuse ... try available tool normally and follow denial and escalation guidance." If we pass workspace-write proactively without denial, is that allowed? It says "The narrowest wider sandbox mode for a one-shot retry of the exact operation the sandbox just denied". We haven't been denied. So try normal first.

Need plan line.
<!-- /reasoning -->

`run_code(call_00_zN6TYkOofEBpCjXm8jhM4920)` args: {"code":"// plan: add pending-timebase field to status bar; draw PEND indicator\ntry {\n  const a = await tools.edit({\n    file_path: \"User/View/Inc/ScopeView.h\",\n    old_string: \"    uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */\\n    uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */\",\n    new_string: \"    uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */\\n    uint8_t  setting_pending; /* 1 = 有新时基待生效，显示 PEND */\\n    uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */\"\n  });\n  console.log(\"ScopeView.h edited\");\n} catch (e) {\n  console.log(\"EDIT FAILED: \" + (e && e.message));\n}\nreturn \"done\";\n","description":"Add pending field to ScopeView.h"}

### tool

`run_code(call_00_zN6TYkOofEBpCjXm8jhM4920)` → EDIT FAILED: [sandbox: file access denied under read-only mode]
[sandbox: escalation available — retry this exact operation once with sandbox_permissions (the narrowest wider mode that suffices) + justification; the approval prompt asks the user]
done
File sandbox enforcement is partial on this host.

### assistant

_reasoning_: Need retry exact operation with sandbox_permissions workspace-write and justification. Do so.
<!-- /reasoning -->

`run_code(call_00_SyuE4sqL1DspJGUUV5QQ4523)` args: {"code":"// plan: retry pending-field edit with workspace-write approval\nconst a = await tools.edit({\n  file_path: \"User/View/Inc/ScopeView.h\",\n  old_string: \"    uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */\\n    uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */\",\n  new_string: \"    uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */\\n    uint8_t  setting_pending; /* 1 = 有新时基待生效，显示 PEND */\\n    uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */\",\n  sandbox_permissions: \"workspace-write\",\n  justification: \"需要修改 UI 结构体以修复 SINGLE 停采后状态栏时基与冻结波形不一致的问题。\"\n});\nconsole.log(\"edited\");\nreturn a.path;\n","description":"Retry ScopeView edit with approval"}

### tool

`run_code(call_00_SyuE4sqL1DspJGUUV5QQ4523)` → edited
D:\基于STM32F407ZGT6的简易示波器\User\View\Inc\ScopeView.h
File sandbox enforcement is partial on this host.

### user

Your last program spent a round trip on a single operation.
Put independent operations in one program under `Promise.all`; keep a dependent call as a second `await` in the same program.
This is read from the program text alone: a loop or map counts as one dispatch site, so state the intended shape in the plan line.

### assistant

_reasoning_: Need comply. Now edit StatusBar.c and App_Scope.c. We can batch independent edits with Promise.all. But edits to same file cannot be parallel? We can edit StatusBar (one edit) and App_Scope (multiple edits) perhaps same file edits sequential to avoid races; but tool calls within Promise.all on different files safe. App_Scope edits are multiple independent strings but same file; safe to sequence. We need approval for each? The escalation applies "one-shot retry of exact operation"; for subsequent edits, policy maybe still read-only and need approval each. Could pass `sandbox_permissions: "workspace-write"` each with justification; maybe approval prompt per call. Or perhaps once approved, writes allowed? Let's see. We can do one program with Promise.all for StatusBar edit and first App_Scope edit? But same approval? Fine.

Need define patch precisely.

Patch StatusBar.c:
- Add `#define STATUS_X_PEND 292U` after LIMIT.
- Add draw block after LIMIT:
```
    /* 新时基待生效提示：状态栏时间/采样率仍显示当前冻结帧，菜单/下一次采集才用新值 */
    if (info->setting_pending != 0U)
    {
        (void)Lcd_DrawString(STATUS_X_PEND, STATUS_TEXT_Y, "PEND", FONT_SMALL,
                             VIEW_COLOR_HOLD, VIEW_COLOR_BAR_BG);
    }
```
But note `STATUS_X_LIMIT` at 260 and LIMIT width 30; PEND at 292; fine.
- Top comment line 7 could add `| PEND`? Not necessary but perhaps.

Patch App_Scope.c:
- Add helper before App_DrawBars:
```
/* 状态栏显示"屏幕上这一帧"的时基，而不是下一次采集才会用的待生效设置。
   SINGLE/HOLD 停采后改 Time/div，旧帧不可能凭空换时基；用 s_view.sps
   让时间/采样率与波形保持一致，菜单仍显示待生效值。 */
static uint32_t App_DisplaySps(void)
{
    if ((s_view.seq != 0U) && (s_view.sps != 0U))
    {
        return s_view.sps;
    }
    return s_st.sps;
}
```
- In App_DrawBars:
```
    StatusBar_Info sb;
    ParamBar_Info  pb;
    uint32_t       disp_sps;
```
After memset:
```
    disp_sps        = App_DisplaySps();
...
    sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
    sb.sample_rate  = disp_sps;
...
    sb.setting_pending = ((s_view.seq != 0U) && (s_view.sps != 0U) &&
                          ((APP_SPS_NUM / s_view.sps) != s_st.tdiv_us)) ? 1U : 0U;
    sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
```
Need `APP_SPS_NUM` type; `APP_SPS_NUM` is likely `40000000UL`. `disp_sps` uint32_t. Division.
- Comment before status bar assignments:
```
    /* 状态栏跟当前显示帧走；待生效时基只在菜单里显示，并标 PEND。 */
```
- Should `sb.rate_limited` hide while pending? We decided yes. But if no frame and timebase changed, `setting_pending=0`, `rate_limited` shows. Fine.
- `sb.tdiv_us`: if `s_view.seq != 0` but `s_view.sps == 0`, helper returns s_st.sps; pending false; fine.
- `sb.sample_rate = disp_sps`.
- `sb.fft` etc unchanged.
- `App_DrawMenu` uses pending; unchanged.
- `Scope_Frame` no change.

Potential issue: `App_DisplaySps` declared after `App_DrawBars`? We'll insert before `App_DrawBars` at line 826. Use old string `/* ------------------------------------------------------------------ */\n/* 绘制 ...`? We can target `static void App_DrawBars(void)\n{` and prepend helper. But there may be other static functions; unique. Use:
old:
```
static void App_DrawBars(void)
{
```
new:
```
/* ... */
static uint32_t App_DisplaySps(void)
{
...
}

static void App_DrawBars(void)
{
```
- In `App_DrawBars`, old:
```
    StatusBar_Info sb;
    ParamBar_Info  pb;

    /* 先清零，结构体填充字节才不会让 memcmp 误判 */
    (void)memset(&sb, 0, sizeof(sb));

    sb.channel      = s_st.measure_ch;
    sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
    sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
    sb.tdiv_us      = s_st.tdiv_us;
    sb.sample_rate  = s_st.sps;
    sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
    sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
    sb.running      = s_st.running;
    sb.rate_limited = s_st.rate_limited;
    sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
```
new with disp_sps and fields. Need ensure `disp_sps` assignment before use. 
```
    StatusBar_Info sb;
    ParamBar_Info  pb;
    uint32_t       disp_sps;

    /* 先清零... */
    (void)memset(&sb, 0, sizeof(sb));

    /* 状态栏显示当前帧的时基：SINGLE/HOLD 停采后改 Time/div 只影响下一次
       采集，旧帧不可能换时基；菜单里仍显示待生效值，并标 PEND。 */
    disp_sps        = App_DisplaySps();
    sb.channel      = s_st.measure_ch;
...
    sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
    sb.sample_rate  = disp_sps;
...
    sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
    sb.setting_pending = ...
```
Order: set `setting_pending` before rate_limited. Need calculate:
```
    sb.setting_pending = ((s_view.seq != 0U) && (s_view.sps != 0U) &&
                          ((APP_SPS_NUM / s_view.sps) != s_st.tdiv_us)) ? 1U : 0U;
    sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
```
Could use `disp_sps` to avoid division by s_view.sps? Pending means displayed timebase differs from effective pending:
`disp_tdiv = APP_SPS_NUM / disp_sps`; if `disp_sps == 0`, no. `s_st.tdiv_us` maybe 0. Use:
```
    sb.setting_pending = ((s_view.seq != 0U) && (disp_sps != 0U) &&
                          ((APP_SPS_NUM / disp_sps) != s_st.tdiv_us)) ? 1U : 0U;
```
If s_view.sps=0, disp_sps=s_st.sps; pending compares same; false. Good. But if no frame, s_view.seq=0 -> false, even if `disp_sps`=s_st.sps; correct.
- `sb.rate_limited`: if pending, hide. Good.

Potential issue: `StatusBar_Info` field order; `memset` zero; okay.

Need edit StatusBar and App_Scope. Because file policy read-only, each edit needs workspace-write. Could do one program with `Promise.all` of StatusBar edit and App_Scope helper edit, then second await for App_DrawBars edit. But if both same approval? The instructions say independent operations in one program under Promise.all; keep dependent second await. These edits are independent (different files and different strings), so Promise.all. But App_Scope helper and App_DrawBars changes are in same file; they don't depend on each other textually except line shifts; edit tool matches strings, so can be parallel? Concurrent writes to same file could conflict/overwrite. Avoid. Do StatusBar and App_Scope helper in parallel (different files), then App_DrawBars edit after. But App_Scope helper edit with workspace-write may need approval. Let's do:
- Promise.all([edit StatusBar, edit App_Scope helper]).
- Then await App_Scope App_DrawBars edit.
Need plan line. If one fails, catch. Use `sandbox_permissions` each. Justification in Chinese. Let's do.
<!-- /reasoning -->

`run_code(call_00_jkbaq81IewnzZH1u5pdw3467)` args: {"code":"// plan: edit StatusBar PEND indicator and add App_DisplaySps helper in parallel; then update App_DrawBars sequentially\nconst edits = await Promise.all([\n  tools.edit({\n    file_path: \"User/View/Src/StatusBar.c\",\n    old_string: \"#define STATUS_X_LIMIT  260U\",\n    new_string: \"#define STATUS_X_LIMIT  260U\\n#define STATUS_X_PEND   292U\",\n    sandbox_permissions: \"workspace-write\",\n    justification: \"需要在状态栏显示待生效时基提示，修复 SINGLE 停采后时基与波形不一致。\"\n  }),\n  tools.edit({\n    file_path: \"User/App/Src/App_Scope.c\",\n    old_string: \"static void App_DrawBars(void)\\n{\",\n    new_string: \"/* 状态栏显示“屏幕上这一帧”的时基，而不是下一次采集才会用的待生效设置。\\n   SINGLE/HOLD 停采后改 Time/div，旧帧不可能凭空换时基；用 s_view.sps\\n   让时间/采样率与波形保持一致，菜单仍显示待生效值。 */\\nstatic uint32_t App_DisplaySps(void)\\n{\\n    if ((s_view.seq != 0U) && (s_view.sps != 0U))\\n    {\\n        return s_view.sps;\\n    }\\n    return s_st.sps;\\n}\\n\\nstatic void App_DrawBars(void)\\n{\",\n    sandbox_permissions: \"workspace-write\",\n    justification: \"需要让状态栏时基绑定当前显示帧，修复 SINGLE 停采后时基与波形不一致。\"\n  })\n]);\nconsole.log(\"statusbar edited: \" + edits[0].path);\nconsole.log(\"helper inserted: \" + edits[1].path);\nreturn \"ok\";\n","description":"Add PEND define and display-SPS helper"}

### tool

`run_code(call_00_jkbaq81IewnzZH1u5pdw3467)` → Error: code run failed (exception): ToolCallError: sandbox escalation to "workspace-write" is not strictly wider than this call's current "danger-full-access" mode
    at bindingFailure (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1074:22)
    at Object.value [as edit] (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1102:12)
    at process.processTicksAndRejections (node:internal/process/task_queues:104:5)
    at async Promise.all (index 0)
    at async eval (eval at evaluate (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1293:33), <anonymous>:5:15)
File sandbox: danger-full-access.

### user

<system-reminder>
The following information describes your current session. It replaces earlier versions of this context, including any retained in conversation summaries.

Current working directory: "D:\\基于STM32F407ZGT6的简易示波器".

Current DSH file policy: danger-full-access. The DSH file sandbox does not restrict file modifications by available operations.

Approval prompts are enabled in this session: operations that require approval may ask through the configured answerers; without an available answerer, the request fails closed.

You are the root agent. Your name is "lead".

To message other agents, use send_message({ agent: "<agent-name>", message: "..." }).
Use list_agents({}) to find your collaborator agents and their names.

Current DeepSeek Harness implementation checkout: "D:\\DeepSeek Harness\\resources\\app.asar\\dsh\\".

Current DeepSeek Harness Web GUI URL: "http://127.0.0.1:49480".
</system-reminder>

### assistant

_reasoning_: Interesting: file policy changed to danger-full-access; no need sandbox_permissions. The parallel program failed before edits? Promise.all index 0 failed; may have rejected before others? Since Promise.all starts both; edits might have run? It says code failed; tool calls possibly one succeeded? Need inspect files. Also previous ScopeView edit succeeded. Need check whether StatusBar define/helper inserted. Use reads. Need plan line. Also note earlier edit in ScopeView approved under read-only; now policy danger-full-access. We can just edit normally. Need inspect.
<!-- /reasoning -->

`run_code(call_00_RRG7D8tEmIlf5uYQBKgr1468)` args: {"code":"// plan: verify whether the status-bar define and display helper edits landed\nconst r = await tools.ops_read_files({ files: [\n  { path: \"User/View/Src/StatusBar.c\", offset: 24, limit: 10 },\n  { path: \"User/App/Src/App_Scope.c\", offset: 820, limit: 30 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== ${it.path} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nreturn \"ok\";\n","description":"Verify partial edits landed"}

### tool

`run_code(call_00_RRG7D8tEmIlf5uYQBKgr1468)` → 
== D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c ==
24: #define STATUS_X_CH     4U
25: #define STATUS_X_RATE   86U
26: #define STATUS_X_TIME   146U
27: #define STATUS_X_MODE   210U
28: #define STATUS_X_RUN    238U
29: #define STATUS_X_LIMIT  260U
30: 
31: /* 两路 V/div 并排时的紧凑格式："500m" / "1.0V" / "10V"。
32:    最长 4 个字符（24 px），两个值放得进 CH 与采样率之间的 58 px。 */
33: static void Status_FormatVdivShort(uint16_t mv, char *buf, size_t n)

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c ==
820: }
821: 
822: /* ------------------------------------------------------------------ */
823: /* 绘制                                                                */
824: /* ------------------------------------------------------------------ */
825: 
826: static void App_DrawBars(void)
827: {
828:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
829:     static uint8_t        s_sb_valid;
830: 
831:     StatusBar_Info sb;
832:     ParamBar_Info  pb;
833: 
834:     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
835:     (void)memset(&sb, 0, sizeof(sb));
836: 
837:     sb.channel      = s_st.measure_ch;
838:     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
839:     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
840:     sb.tdiv_us      = s_st.tdiv_us;
841:     sb.sample_rate  = s_st.sps;
842:     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
843:     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
844:     sb.running      = s_st.running;
845:     sb.rate_limited = s_st.rate_limited;
846:     sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
847: 
848:     /* 状态栏内容在多数帧里不变，整条重画要 14 KB，值得跳过 */
849:     if ((s_sb_valid == 0U) || (memcmp(&s_sb_prev, &sb, sizeof(sb)) != 0))
ok

### assistant

_reasoning_: Both failed; good. Now danger-full-access; edit without sandbox_permissions. Do StatusBar and App_Scope helper in parallel? Different files; yes. Then App_DrawBars sequential. But we also need ScopeView.h field added? Check previous edit succeeded; likely yes. Verify? It said edited. We can assume but maybe read. We can include in edits? No, don't duplicate. We'll verify later.

Apply edits.
<!-- /reasoning -->

`run_code(call_00_oX8ETKzOK8QMQ2QDDhVC4809)` args: {"code":"// plan: add PEND define and display-SPS helper in parallel; then fill App_DrawBars sequentially\nconst edits = await Promise.all([\n  tools.edit({\n    file_path: \"User/View/Src/StatusBar.c\",\n    old_string: \"#define STATUS_X_LIMIT  260U\",\n    new_string: \"#define STATUS_X_LIMIT  260U\\n#define STATUS_X_PEND   292U\"\n  }),\n  tools.edit({\n    file_path: \"User/App/Src/App_Scope.c\",\n    old_string: \"static void App_DrawBars(void)\\n{\",\n    new_string: \"/* 状态栏显示“屏幕上这一帧”的时基，而不是下一次采集才会用的待生效设置。\\n   SINGLE/HOLD 停采后改 Time/div，旧帧不可能凭空换时基；用 s_view.sps\\n   让时间/采样率与波形保持一致，菜单仍显示待生效值。 */\\nstatic uint32_t App_DisplaySps(void)\\n{\\n    if ((s_view.seq != 0U) && (s_view.sps != 0U))\\n    {\\n        return s_view.sps;\\n    }\\n    return s_st.sps;\\n}\\n\\nstatic void App_DrawBars(void)\\n{\"\n  })\n]);\nconsole.log(\"statusbar: \" + edits[0].path);\nconsole.log(\"app helper: \" + edits[1].path);\nreturn \"ok\";\n","description":"Insert PEND define and helper"}

### tool

`run_code(call_00_oX8ETKzOK8QMQ2QDDhVC4809)` → Error: code run failed (exception): ToolCallError: cannot write "D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c": ReplaceFileW EIO (Win32 1175): D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c
    at bindingFailure (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1074:22)
    at Object.value [as edit] (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1102:12)
    at process.processTicksAndRejections (node:internal/process/task_queues:104:5)
    at async Promise.all (index 0)
    at async eval (eval at evaluate (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1293:33), <anonymous>:5:15)
File sandbox: danger-full-access.

### assistant

_reasoning_: Interesting ReplaceFileW EIO Win32 1175. Maybe parallel edits cause? Index 0 StatusBar failed. Did App_Scope helper succeed? Promise.all may have rejected; other may have run. Check. Also EIO 1175 maybe file lock? Maybe `StatusBar.c` is open in editor? `ReplaceFileW` failing; could be antivirus/file lock. Need retry maybe with write tool? We need not panic. Check App_Scope.
<!-- /reasoning -->

`run_code(call_00_ljZB7K0YO7gQkFeKygA55407)` args: {"code":"// plan: inspect whether the helper edit landed and file metadata after the failed edit\nconst r = await tools.ops_read_files({ files: [\n  { path: \"User/App/Src/App_Scope.c\", offset: 820, limit: 26 },\n  { path: \"User/View/Src/StatusBar.c\", offset: 24, limit: 8 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== ${it.path} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nconst st = await tools.ops_stat({ path: \"User/View/Src/StatusBar.c\" });\nconsole.log(\"\\nStatusBar stat: \" + JSON.stringify(st.data));\nreturn \"ok\";\n","description":"Check helper insertion and file stat"}

### tool

`run_code(call_00_ljZB7K0YO7gQkFeKygA55407)` → 
== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c ==
820: }
821: 
822: /* ------------------------------------------------------------------ */
823: /* 绘制                                                                */
824: /* ------------------------------------------------------------------ */
825: 
826: static void App_DrawBars(void)
827: {
828:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
829:     static uint8_t        s_sb_valid;
830: 
831:     StatusBar_Info sb;
832:     ParamBar_Info  pb;
833: 
834:     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
835:     (void)memset(&sb, 0, sizeof(sb));
836: 
837:     sb.channel      = s_st.measure_ch;
838:     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
839:     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
840:     sb.tdiv_us      = s_st.tdiv_us;
841:     sb.sample_rate  = s_st.sps;
842:     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
843:     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
844:     sb.running      = s_st.running;
845:     sb.rate_limited = s_st.rate_limited;

== D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c ==
24: #define STATUS_X_CH     4U
25: #define STATUS_X_RATE   86U
26: #define STATUS_X_TIME   146U
27: #define STATUS_X_MODE   210U
28: #define STATUS_X_RUN    238U
29: #define STATUS_X_LIMIT  260U
30: 
31: /* 两路 V/div 并排时的紧凑格式："500m" / "1.0V" / "10V"。

StatusBar stat: {"bytes":7503,"complete":true,"exists":true,"lineCount":209,"modifiedMs":1792755143243,"path":"D:\\基于STM32F407ZGT6的简易示波器\\User\\View\\Src\\StatusBar.c","readonly":false,"revision":"ff14b087dccf349f2bbffaa0041161bc5e57940e3a1bf69ef1723b941f92314b","status":"completed","sandbox":{"mode":"danger-full-access","enforcement":"policy","boundary":"trusted-native-file-operations"},"resolvedFrom":"D:\\基于STM32F407ZGT6的简易示波器","cwdSource":"workingDirectory"}
ok

### assistant

_reasoning_: Neither landed. Why ReplaceFileW EIO? Maybe because files are on a path with non-ASCII? Prior edit ScopeView succeeded. Could be transient lock (maybe DSH file watcher / editor). Retry sequentially, not parallel. Also maybe use `write` with full content? But need preserve CRLF; write could. Let's retry StatusBar alone.
<!-- /reasoning -->

`run_code(call_00_6I6xGQun0R1PvoW9XSku8092)` args: {"code":"// plan: retry StatusBar define insertion alone after transient replace error\nconst a = await tools.edit({\n  file_path: \"User/View/Src/StatusBar.c\",\n  old_string: \"#define STATUS_X_LIMIT  260U\",\n  new_string: \"#define STATUS_X_LIMIT  260U\\n#define STATUS_X_PEND   292U\"\n});\nconsole.log(\"edited\");\nreturn a.path;\n","description":"Retry StatusBar define edit"}

### tool

`run_code(call_00_6I6xGQun0R1PvoW9XSku8092)` → edited
D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c

### user

Your last program spent a round trip on a single operation.
Put independent operations in one program under `Promise.all`; keep a dependent call as a second `await` in the same program.
This is read from the program text alone: a loop or map counts as one dispatch site, so state the intended shape in the plan line.

### assistant

_reasoning_: Need batch. Now App_Scope helper + maybe StatusBar PEND draw are independent different files. We can do Promise.all. StatusBar.c currently define added; need add draw block. App_Scope helper and App_DrawBars are same file; do sequential. Let's do Promise.all: edit StatusBar draw block; edit App_Scope helper. Then next App_DrawBars. Need ensure exact strings. StatusBar draw block insert after rate_limited block:
old:
```
    /* 采样率钳位提示 */
    if (info->rate_limited != 0U)
    {
        (void)Lcd_DrawString(STATUS_X_LIMIT, STATUS_TEXT_Y, "LIMIT", FONT_SMALL,
                             VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);
    }
}
```
new adds PEND before closing:
```
    /* 采样率钳位提示 */
    if (info->rate_limited != 0U)
    {
        ...
    }

    /* 待生效时基提示：状态栏仍显示当前帧的时基/采样率，菜单里是新值 */
    if (info->setting_pending != 0U)
    {
        (void)Lcd_DrawString(STATUS_X_PEND, STATUS_TEXT_Y, "PEND", FONT_SMALL,
                             VIEW_COLOR_HOLD, VIEW_COLOR_BAR_BG);
    }
}
```
Need ensure function closing unique. The old string with final `}` maybe unique. Use context from lines 203-209.
App_Scope helper edit as before.

Let's do Promise.all.
<!-- /reasoning -->

`run_code(call_00_XDOa0VmDofuzrmZ7ZkWK2603)` args: {"code":"// plan: add StatusBar PEND draw and App_DisplaySps helper in parallel, then update App_DrawBars\nconst edits = await Promise.all([\n  tools.edit({\n    file_path: \"User/View/Src/StatusBar.c\",\n    old_string: \"    /* 采样率钳位提示 */\\n    if (info->rate_limited != 0U)\\n    {\\n        (void)Lcd_DrawString(STATUS_X_LIMIT, STATUS_TEXT_Y, \\\"LIMIT\\\", FONT_SMALL,\\n                             VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);\\n    }\\n}\",\n    new_string: \"    /* 采样率钳位提示 */\\n    if (info->rate_limited != 0U)\\n    {\\n        (void)Lcd_DrawString(STATUS_X_LIMIT, STATUS_TEXT_Y, \\\"LIMIT\\\", FONT_SMALL,\\n                             VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);\\n    }\\n\\n    /* 待生效时基提示：状态栏仍显示当前帧的时基/采样率，菜单里是新值 */\\n    if (info->setting_pending != 0U)\\n    {\\n        (void)Lcd_DrawString(STATUS_X_PEND, STATUS_TEXT_Y, \\\"PEND\\\", FONT_SMALL,\\n                             VIEW_COLOR_HOLD, VIEW_COLOR_BAR_BG);\\n    }\\n}\"\n  }),\n  tools.edit({\n    file_path: \"User/App/Src/App_Scope.c\",\n    old_string: \"static void App_DrawBars(void)\\n{\",\n    new_string: \"/* 状态栏显示“屏幕上这一帧”的时基，而不是下一次采集才会用的待生效设置。\\n   SINGLE/HOLD 停采后改 Time/div，旧帧不可能凭空换时基；用 s_view.sps\\n   让时间/采样率与波形保持一致，菜单仍显示待生效值。 */\\nstatic uint32_t App_DisplaySps(void)\\n{\\n    if ((s_view.seq != 0U) && (s_view.sps != 0U))\\n    {\\n        return s_view.sps;\\n    }\\n    return s_st.sps;\\n}\\n\\nstatic void App_DrawBars(void)\\n{\"\n  })\n]);\nconsole.log(\"statusbar: \" + edits[0].path);\nconsole.log(\"app helper: \" + edits[1].path);\nreturn \"ok\";\n","description":"Add PEND draw and display helper"}

### tool

`run_code(call_00_XDOa0VmDofuzrmZ7ZkWK2603)` → statusbar: D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c
app helper: D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c
ok

### assistant

_reasoning_: Now update App_DrawBars. Also ScopeView.h field check. Do sequential one program: edit App_DrawBars, then read maybe. Need exact old block. We'll replace from `StatusBar_Info sb;` through `sb.fft...`. Use old snippet. Add `disp_sps`, comment, fields.

Old:
```
    StatusBar_Info sb;
    ParamBar_Info  pb;

    /* 先清零，结构体填充字节才不会让 memcmp 误判 */
    (void)memset(&sb, 0, sizeof(sb));

    sb.channel      = s_st.measure_ch;
    sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
    sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
    sb.tdiv_us      = s_st.tdiv_us;
    sb.sample_rate  = s_st.sps;
    sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
    sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
    sb.running      = s_st.running;
    sb.rate_limited = s_st.rate_limited;
    sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
```
New:
```
    StatusBar_Info sb;
    ParamBar_Info  pb;
    uint32_t       disp_sps;

    /* 先清零，结构体填充字节才不会让 memcmp 误判 */
    (void)memset(&sb, 0, sizeof(sb));

    /* 状态栏跟当前显示帧走：SINGLE/HOLD 停采后改 Time/div 只影响下一次
       采集；旧帧的时基/采样率保持不变，菜单里显示待生效值并标 PEND。 */
    disp_sps        = App_DisplaySps();
    sb.channel      = s_st.measure_ch;
    sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
    sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
    sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
    sb.sample_rate  = disp_sps;
    sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
    sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
    sb.running      = s_st.running;
    sb.setting_pending = ((s_view.seq != 0U) && (disp_sps != 0U) &&
                          ((APP_SPS_NUM / disp_sps) != s_st.tdiv_us)) ? 1U : 0U;
    sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
    sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
```
Alignment `sb.setting_pending` longer; fine.

Need consider if `APP_SPS_NUM / disp_sps` equals `s_st.tdiv_us` when display frame timebase old and pending same but `tdiv_idx` unchanged; no PEND. If pending changed to a different tdiv but same effective (clamped), no PEND; okay.
- If `s_view.seq != 0` and `disp_sps` from s_view; pending compare. Good.
- If `s_view.seq == 0`, disp_sps=s_st.sps, pending false, tdiv_us=s_st.tdiv_us, rate_limited=s_st. Fine.

Apply. Then inspect ScopeView.h field and StatusBar.
<!-- /reasoning -->

`run_code(call_00_3faFnUeUAXITHOyYNxy17733)` args: {"code":"// plan: wire displayed-frame timebase and PEND state into App_DrawBars\nconst a = await tools.edit({\n  file_path: \"User/App/Src/App_Scope.c\",\n  old_string: \"    StatusBar_Info sb;\\n    ParamBar_Info  pb;\\n\\n    /* 先清零，结构体填充字节才不会让 memcmp 误判 */\\n    (void)memset(&sb, 0, sizeof(sb));\\n\\n    sb.channel      = s_st.measure_ch;\\n    sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);\\n    sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);\\n    sb.tdiv_us      = s_st.tdiv_us;\\n    sb.sample_rate  = s_st.sps;\\n    sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);\\n    sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);\\n    sb.running      = s_st.running;\\n    sb.rate_limited = s_st.rate_limited;\\n    sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;\",\n  new_string: \"    StatusBar_Info sb;\\n    ParamBar_Info  pb;\\n    uint32_t       disp_sps;\\n\\n    /* 先清零，结构体填充字节才不会让 memcmp 误判 */\\n    (void)memset(&sb, 0, sizeof(sb));\\n\\n    /* 状态栏跟当前显示帧走：SINGLE/HOLD 停采后改 Time/div 只影响下一次\\n       采集；旧帧的时基/采样率保持不变，菜单里显示待生效值并标 PEND。 */\\n    disp_sps        = App_DisplaySps();\\n    sb.channel      = s_st.measure_ch;\\n    sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);\\n    sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);\\n    sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;\\n    sb.sample_rate  = disp_sps;\\n    sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);\\n    sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);\\n    sb.running      = s_st.running;\\n    sb.setting_pending = ((s_view.seq != 0U) && (disp_sps != 0U) &&\\n                          ((APP_SPS_NUM / disp_sps) != s_st.tdiv_us)) ? 1U : 0U;\\n    sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;\\n    sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;\"\n});\nconsole.log(\"App_DrawBars updated\");\nreturn a.path;\n","description":"Use displayed-frame timebase in bars"}

### tool

`run_code(call_00_3faFnUeUAXITHOyYNxy17733)` → App_DrawBars updated
D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c

### assistant

_reasoning_: Now verify all edits. Read relevant sections. Also check ScopeView.h field. Then build. But before build, consider `StatusBar_Info setting_pending` field added; `StatusBar_Draw` code uses. Need compile.

Potential bug: `App_DisplaySps` is defined after `s_view`? Yes s_view global likely before 826; okay. `APP_SPS_NUM` macro defined earlier. Good.
Potential bug: `StatusBar_Info` field order, any other initializers? Search. Use ops_grep. Also perhaps `StatusBar_Info` is initialized with `{...}`? Search. Use `ops_grep` pattern `StatusBar_Info`. Then build. We can do read + grep + maybe build in one program? Build is long; separate. First inspect.
<!-- /reasoning -->

`run_code(call_00_lGs08qUz4zwZyJ6RwRgY0935)` args: {"code":"// plan: verify the edited declarations, bar code, and all StatusBar_Info uses before building\nconst [h, s, a, g] = await Promise.all([\n  tools.ops_read_files({ files: [\n    { path: \"User/View/Inc/ScopeView.h\", offset: 82, limit: 16 },\n    { path: \"User/View/Src/StatusBar.c\", offset: 24, limit: 8 },\n    { path: \"User/View/Src/StatusBar.c\", offset: 198, limit: 24 },\n    { path: \"User/App/Src/App_Scope.c\", offset: 822, limit: 42 },\n    { path: \"User/App/Src/App_Scope.c\", offset: 838, limit: 36 }\n  ]}),\n  tools.ops_grep({ pattern: \"StatusBar_Info\", outputMode: \"content\", glob: [\"User/**/*.c\", \"User/**/*.h\"], limit: 40 }),\n  tools.ops_grep({ pattern: \"setting_pending|App_DisplaySps\", outputMode: \"content\", glob: [\"User/**/*.c\", \"User/**/*.h\"], limit: 40 })\n]);\nfor (const it of (h.data.items || [])) {\n  console.log(`\\n== ${it.path} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nconsole.log(\"\\n-- StatusBar_Info uses --\");\nfor (const l of (g.data.items || [])) console.log(`${l.path}:${l.line}: ${l.text}`);\nconsole.log(\"\\n-- pending/helper uses --\");\nfor (const l of (a.data.items || [])) console.log(`${l.path}:${l.line}: ${l.text}`);\nreturn \"ok\";\n","description":"Verify edited code and references"}

### tool

`run_code(call_00_lGs08qUz4zwZyJ6RwRgY0935)` → Error: code run failed (exception): TypeError: Cannot read properties of undefined (reading 'data')
    at eval (eval at evaluate (file:///D:/DeepSeek%20Harness/resources/app.asar/dsh/node_modules/@deepseek-ai/dsh-ptc-runtime-node/lib/process.js:1293:33), <anonymous>:21:20)
    at process.processTicksAndRejections (node:internal/process/task_queues:104:5)
Captured output:

== D:\基于STM32F407ZGT6的简易示波器\User\View\Inc\ScopeView.h ==
82: typedef struct
83: {
84:     uint8_t  channel;       /* 当前选中通道：1 / 2 */
85:     uint16_t vdiv_mv1;      /* CH1 的 V/div，单位 mV（100~10000） */
86:     uint16_t vdiv_mv2;      /* CH2 的 V/div（两路可以不同） */
87:     uint32_t tdiv_us;       /* Time/div，单位 us */
88:     uint32_t sample_rate;   /* 实际采样率，单位 Sa/s */
89:     uint8_t  range1;        /* CH1 前端量程：0 = 大量程(W)，1 = 小量程(S) */
90:     uint8_t  range2;        /* CH2 前端量程：0 = 大量程(W)，1 = 小量程(S) */
91:     uint8_t  running;       /* 1 = RUN，0 = HOLD */
92:     uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */
93:     uint8_t  setting_pending; /* 1 = 有新时基待生效，显示 PEND */
94:     uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */
95: } StatusBar_Info;
96: 
97: /**

== D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c ==
24: #define STATUS_X_CH     4U
25: #define STATUS_X_RATE   86U
26: #define STATUS_X_TIME   146U
27: #define STATUS_X_MODE   210U
28: #define STATUS_X_RUN    238U
29: #define STATUS_X_LIMIT  260U
30: #define STATUS_X_PEND   292U
31: 

== D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c ==
198:     (void)Lcd_DrawString(STATUS_X_RUN, STATUS_TEXT_Y,
199:                          (info->running != 0U) ? "RUN" : "HOLD",
200:                          FONT_SMALL,
201:                          (info->running != 0U) ? VIEW_COLOR_RUN : VIEW_COLOR_HOLD,
202:                          VIEW_COLOR_BAR_BG);
203: 
204:     /* 采样率钳位提示 */
205:     if (info->rate_limited != 0U)
206:     {
207:         (void)Lcd_DrawString(STATUS_X_LIMIT, STATUS_TEXT_Y, "LIMIT", FONT_SMALL,
208:                              VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);
209:     }
210: 
211:     /* 待生效时基提示：状态栏仍显示当前帧的时基/采样率，菜单里是新值 */
212:     if (info->setting_pending != 0U)
213:     {
214:         (void)Lcd_DrawString(STATUS_X_PEND, STATUS_TEXT_Y, "PEND", FONT_SMALL,
215:                              VIEW_COLOR_HOLD, VIEW_COLOR_BAR_BG);
216:     }
217: }

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c ==
822: /* ------------------------------------------------------------------ */
823: /* 绘制                                                                */
824: /* ------------------------------------------------------------------ */
825: 
826: /* 状态栏显示“屏幕上这一帧”的时基，而不是下一次采集才会用的待生效设置。
827:    SINGLE/HOLD 停采后改 Time/div，旧帧不可能凭空换时基；用 s_view.sps
828:    让时间/采样率与波形保持一致，菜单仍显示待生效值。 */
829: static uint32_t App_DisplaySps(void)
830: {
831:     if ((s_view.seq != 0U) && (s_view.sps != 0U))
832:     {
833:         return s_view.sps;
834:     }
835:     return s_st.sps;
836: }
837: 
838: static void App_DrawBars(void)
839: {
840:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
841:     static uint8_t        s_sb_valid;
842: 
843:     StatusBar_Info sb;
844:     ParamBar_Info  pb;
845:     uint32_t       disp_sps;
846: 
847:     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
848:     (void)memset(&sb, 0, sizeof(sb));
849: 
850:     /* 状态栏跟当前显示帧走：SINGLE/HOLD 停采后改 Time/div 只影响下一次
851:        采集；旧帧的时基/采样率保持不变，菜单里显示待生效值并标 PEND。 */
852:     disp_sps        = App_DisplaySps();
853:     sb.channel      = s_st.measure_ch;
854:     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
855:     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
856:     sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
857:     sb.sample_rate  = disp_sps;
858:     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
859:     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
860:     sb.running      = s_st.running;
861:     sb.setting_pending = ((s_view.seq != 0U) && (disp_sps != 0U) &&
862:                           ((APP_SPS_NUM / disp_sps) != s_st.tdiv_us)) ? 1U : 0U;
863:     sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;

== D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c ==
838: static void App_DrawBars(void)
839: {
840:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
841:     static uint8_t        s_sb_valid;
842: 
843:     StatusBar_Info sb;
844:     ParamBar_Info  pb;
845:     uint32_t       disp_sps;
846: 
847:     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
848:     (void)memset(&sb, 0, sizeof(sb));
849: 
850:     /* 状态栏跟当前显示帧走：SINGLE/HOLD 停采后改 Time/div 只影响下一次
851:        采集；旧帧的时基/采样率保持不变，菜单里显示待生效值并标 PEND。 */
852:     disp_sps        = App_DisplaySps();
853:     sb.channel      = s_st.measure_ch;
854:     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
855:     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
856:     sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
857:     sb.sample_rate  = disp_sps;
858:     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
859:     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
860:     sb.running      = s_st.running;
861:     sb.setting_pending = ((s_view.seq != 0U) && (disp_sps != 0U) &&
862:                           ((APP_SPS_NUM / disp_sps) != s_st.tdiv_us)) ? 1U : 0U;
863:     sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
864:     sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
865: 
866:     /* 状态栏内容在多数帧里不变，整条重画要 14 KB，值得跳过 */
867:     if ((s_sb_valid == 0U) || (memcmp(&s_sb_prev, &sb, sizeof(sb)) != 0))
868:     {
869:         StatusBar_Draw(&sb);
870:         s_sb_prev  = sb;
871:         s_sb_valid = 1U;
872:     }
873: 

-- StatusBar_Info uses --
File sandbox: danger-full-access.

### assistant

_reasoning_: Program error after captured output due `g.data` for ops_grep maybe rejected? It printed StatusBar uses but no content, then `a.data` undefined. No matter. Edits look good.

Wait `ScopeView.h` field `setting_pending` after `rate_limited`; but StatusBar_Info order now has fft after. Fine.

Need build. But before build, think about `App_DisplaySps` behavior with FFT. In FFT mode, status bar uses `sample_rate` for frequency/div. If timebase changes in SINGLE DONE while FFT, status bar remains old; correct. `s_view.sps` is frame sps. Good.
- `sb.setting_pending` if FFT and pending timebase; PEND. Fine.

Potential issue: `s_view.sps` may not be the sample rate used for FFT? yes frame sps.

Potential issue: `App_DrawBars` is called from `App_Scope_Init` before any frame; `s_view.seq=0`, `disp_sps=s_st.sps`; pending false. Good.
- `s_view` might not be global `Scope_Frame`? It compiled before with `s_view.sps`; yes.

Potential issue: StatusBar width: PEND at 292, 4 chars * FONT_SMALL_WIDTH. What is FONT_SMALL_WIDTH? likely 6; 24 px -> 316. Good. If width 7 -> 28 -> 320 exactly. Fine.
- `STATUS_X_PEND` 292; if LIMIT extends to 290; 2 px gap.

Potential issue: `StatusBar_Info` `setting_pending` insertion changes struct layout; `memcmp` zeroed; okay.
- `StatusBar_Draw` called elsewhere with a struct not zeroed? Search incomplete. `ops_grep` failed maybe because `g` tool call result was rejected? Let's run a simpler grep. But build will catch missing. `StatusBar_Info` only in App_Scope and ScopeView; likely.

Build command: earlier used `cmake --build build/Debug`? Need know build dir. The project has build. Previous builds: likely `cmake --build build/Debug -j` or `cmake --build build/Debug`. We can use `stm32_build` plugin? It may build. User's task is code fix; use `stm32_build` with projectDir and foreground. It will return report. But tool might take. Alternatively ops_bash `cmake --build build/Debug -j 8`. Need avoid interactive. Use `stm32_build` likely. It uses cmake and reports. We have not used in this session; could. Earlier build 826 ms, so quick. Run `stm32_build` foreground true maybe. But `stm32_build` tool is available; user project. Use it. It might build Debug. Do it. Need plan line? run_code only; tool call inside. `// plan: build Debug firmware; report errors and memory`. One operation. Use `tools.stm32_build({projectDir: "...", foreground:true})`; maybe report. Let's call.
<!-- /reasoning -->

`run_code(call_00_XzU02sloq5S00noDpmJA9044)` args: {"code":"// plan: build Debug firmware; collect errors and memory usage\nconst r = await tools.stm32_build({ projectDir: \"D:\\\\基于STM32F407ZGT6的简易示波器\", foreground: true, timeoutMs: 300000 });\nconsole.log(JSON.stringify(r, null, 2).slice(0, 12000));\nreturn \"ok\";\n","description":"Build firmware after fix"}

### tool

`run_code(call_00_XzU02sloq5S00noDpmJA9044)` → {
  "mode": "report",
  "jobId": "",
  "message": "编译成功（1.2 s，0 个错误、0 个警告）",
  "report": {
    "ok": true,
    "projectDir": "D:\\基于STM32F407ZGT6的简易示波器",
    "buildDir": "D:\\基于STM32F407ZGT6的简易示波器\\build\\Debug",
    "command": "cmake --build D:\\基于STM32F407ZGT6的简易示波器\\build\\Debug --parallel",
    "durationMs": 1219,
    "exitCode": 0,
    "errors": [],
    "warningCount": 0,
    "memoryUsage": [
      {
        "region": "RAM",
        "usedBytes": 59704,
        "totalBytes": 131072,
        "percent": 45.55,
        "raw": "RAM:       59704 B       128 KB     45.55%"
      },
      {
        "region": "CCMRAM",
        "usedBytes": 0,
        "totalBytes": 65536,
        "percent": 0,
        "raw": "CCMRAM:           0 B        64 KB      0.00%"
      }
    ],
    "elf": {
      "path": "D:\\基于STM32F407ZGT6的简易示波器\\build\\Debug\\STM32F407ZGT6_Scope_SignalGenerator_Multimeter.elf",
      "size": 1768032,
      "mtimeMs": 1796306018240.7556
    },
    "logTail": "[0/2] Re-checking globbed directories...\n[1/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/View/Src/View.c.obj\n[2/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/App/Src/ScopeMenu.c.obj\n[3/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/View/Src/ParamBar.c.obj\n[4/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/View/Src/StatusBar.c.obj\n[5/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/View/Src/WaveView.c.obj\n[6/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/App/Src/App_Scope.c.obj\n[7/9] Building C object CMakeFiles/STM32F407ZGT6_Scope_SignalGenerator_Multimeter.dir/User/App/Src/ADC_NoiseTest.c.obj\n[8/9] Linking C executable STM32F407ZGT6_Scope_SignalGenerator_Multimeter.elf\nMemory region         Used Size  Region Size  %age Used\n             RAM:       59704 B       128 KB     45.55%\n          CCMRAM:           0 B        64 KB      0.00%\n           FLASH:       73272 B         1 MB      6.99%",
    "notes": [
      "产物：D:\\基于STM32F407ZGT6的简易示波器\\build\\Debug\\STM32F407ZGT6_Scope_SignalGenerator_Multimeter.elf（1768032 B）",
      "占用：RAM 45.55%，CCMRAM 0%"
    ],
    "message": "编译成功（1.2 s，0 个错误、0 个警告）"
  }
}
ok

### user

Your last program spent a round trip on a single operation.
Put independent operations in one program under `Promise.all`; keep a dependent call as a second `await` in the same program.
This is read from the program text alone: a loop or map counts as one dispatch site, so state the intended shape in the plan line.

### assistant

_reasoning_: Build success. Need now verify behavior logically, maybe run a host-side simulation? Can't run hardware. We can inspect diff. Also check flash increased 188 B (73272 vs 73084). RAM same 59704 (struct field adds maybe not due padding). Good.

Need think whether fix actually solves user's complaint. In SINGLE DONE:
- `s_view.seq` set, `s_view.sps` old. Rotate encoder2: `App_Timebase` updates `s_st.sps/tdiv_us`; status bar `disp_sps=s_view.sps`; `tdiv_us=old`; `sample_rate=old`; `setting_pending = (old_tdiv != new_effective_tdiv)` true; PEND at x=292. So status bar time/div and sample rate stay old, PEND appears. Waveform stays old; consistent. Menu shows new. On KEY4 rearm, new frame at new sps; `s_view.sps` updates; status bar new; PEND clears. Good.
- If user changes to a timebase that produces same effective tdiv due clamping (e.g., 20us vs 50us? 20us clamped to 40us; if old frame 50us, new 20us effective 40us -> PEND true; status old 50; good. If old frame 40us limited, new 20us effective 40us -> PEND false; status 40, menu 20; status no PEND, but no actual timebase change; LIMIT from s_st true -> shows LIMIT. Fine.
- In HOLD (running=0, phase HOLD), same.
- In NORMAL WAIT: no new frame, old frame displayed; status old + PEND; correct. When new frame publishes, status new; PEND clears.
- In AUTO free-run: new frame quickly; PEND may flash for a frame; okay.
- In FFT mode: status time field is frequency/div based on sample rate; now old frame; PEND if pending; correct. But when FFT is active, `s_view.sps` is old; frequency/div old. Good.
- In menu: `App_DrawBars` is called before `App_DrawMenu` on UI; menu displays pending; good.
- `rate_limited` hidden while PEND. If status old frame was limited and new pending is not, PEND true, LIMIT hidden; old frame's limit not shown. Minor.
- `ParamBar` values remain from s_view; no change.
- `App_DrawBars` status bar `sb.running` remains current (0 in SINGLE DONE), so HOLD indicator; consistent.
- `App_DrawBars` `sb.fft` current mode; if user switches FFT while stopped, status bar switches to FFT but old time-domain frame? Actually `App_DrawWave` when FFT uses computed spectrum from s_view? It may use old frame; existing behavior. Not our bug.
- `PEND` at 292; status bar `LIMIT` at 260; if both pending and limit hidden, no overlap.
- `StatusBar_Draw` full bar background; PEND clears when no pending on next status bar draw. `App_DrawBars` memcmp includes setting_pending; when it changes, redraw. Good.

But wait: `s_view.sps` is copied only when UI calls `App_PullFrame`; `App_DrawBars` may run before `App_PullFrame` in `App_Scope_UiStep`? Let's inspect UI order. Earlier: UI step likely calls `App_HandleMain/Menu`, then `App_PullFrame`, then `App_UiDrawFrame`. If encoder change and no new frame, s_view old. If new frame available, pull before draw. Good. Need confirm. Read around 1768-1860. Also check `App_DrawBars` invoked from `App_Scope_Init`; s_view zero. Fine.

Potential issue: `App_DisplaySps` uses `s_view.seq != 0`; but `s_view.seq` is incremented in `s_frame`, copied. Good.

Potential issue: timebase `s_st.tdiv_us` updates immediately in `App_Timebase`, and `s_st.sps` too. In SINGLE DONE, `App_Timebase` calls `ADC_Drv_SetSampleRate`; if user later re-arms, `App_Capture` uses `sps` snapshot and hardware already configured. Good.

Now, did we update `ScopeView.h` comment top about status bar? Not necessary.

Need maybe update `StatusBar.c` header comment line 7 to mention PEND; could. Not required but clean. Also `StatusBar_Info` comment field. Fine.

Need maybe update docs? User asked bug; no.

Need test. We can't hardware. We can simulate logic with a small host test? Could write a C or Python model to verify `App_DrawBars` values; not necessary, build. But we should test on hardware? `stm32_doctor` says flash/debug false (no probe). Can't. We must clearly state not board-verified. The user reported bug likely on hardware; we should ask them to verify. But maybe we can do a static test: check status bar output for SINGLE DONE. Could compute:
- old frame sps 40000 -> tdiv 1000 us; pending 20000 -> setting_pending true; PEND. Good.
- after new frame sps 20000 -> tdiv 2000; pending false; no PEND.
- no frame -> old behavior.
We can cite.

Need inspect diff to ensure no accidental changes. `git diff -- User/...` perhaps. Use `ops_bash` git diff. Also maybe git status. Need run with plan. One operation? We need diff and maybe grep; can use Promise.all with ops_bash? `git diff` and `git status` independent; one ops_bash command can do both. Use `git diff --stat` and `git diff` for three files. Since repo has many pre-existing Core modifications; limit User files. Use `git diff -- User/View/Inc/ScopeView.h User/View/Src/StatusBar.c User/App/Src/App_Scope.c`. Also `git status --short` maybe. One command. Then review.
<!-- /reasoning -->

`run_code(call_00_2MN4LJYtjl86CO8UFOEr0674)` args: {"code":"// plan: review the exact diff of the three edited User files and confirm no stray changes\nconst r = await tools.ops_bash({\n  command: \"git diff --stat -- User/View/Inc/ScopeView.h User/View/Src/StatusBar.c User/App/Src/App_Scope.c && printf '\\\\n--- DIFF ---\\\\n' && git diff -- User/View/Inc/ScopeView.h User/View/Src/StatusBar.c User/App/Src/App_Scope.c\",\n  description: \"Review bug-fix diff\",\n  timeoutMs: 30000\n});\nconsole.log(r.stdout?.text ?? \"\");\nif (r.stderr?.text) console.log(\"STDERR:\\n\" + r.stderr.text);\nconsole.log(\"exit=\" + r.exitCode);\nreturn \"ok\";\n","description":"Review bug-fix diff"}

### tool

`run_code(call_00_2MN4LJYtjl86CO8UFOEr0674)` →  User/App/Src/App_Scope.c  | 569 +++++++++++++++++++++++++++++++++++++++++-----
 User/View/Inc/ScopeView.h |  13 ++
 User/View/Src/StatusBar.c |   8 +
 3 files changed, 537 insertions(+), 53 deletions(-)

--- DIFF ---
diff --git a/User/App/Src/App_Scope.c b/User/App/Src/App_Scope.c
index 661b564..660dc73 100644
--- a/User/App/Src/App_Scope.c
+++ b/User/App/Src/App_Scope.c
@@ -84,12 +84,10 @@
 /* 横屏一屏 320 列，一列一个采样点 */
 #define APP_CAP_LEN         320U
 
-/* 触发窗口：比一屏多采一些，触发点固定放在屏幕中线。
-   APP_TRIG_PRE   = 中线左侧样本数（一屏的一半）
-   APP_TRIG_POST  = 中线右侧样本数（必须凑满一屏）
-   APP_CAP_RAW    = 整段采集长度 = 一屏 + 左右两侧
-   例：320 + 160 + 160 = 640 点。多采的一倍数据只用于找触发点，
-   显示时只把其中连续 320 点交给界面任务。 */
+/* 触发窗口：固定采 640 点，显示窗从里面截 320 点。
+   APP_TRIG_PRE/POST 只用于 RAW 长度和"未触发时的中间窗口"；
+   实际预触发点数由 k_pre_samples[] 在运行时给出（0/80/160）。
+   640 = 320 + 160 + 160，保留左右各 160 点的搜索余量。 */
 #define APP_TRIG_PRE        160U
 #define APP_TRIG_POST       (APP_CAP_LEN - APP_TRIG_PRE)
 #define APP_CAP_RAW         (APP_CAP_LEN + APP_TRIG_PRE + APP_TRIG_POST)
@@ -149,7 +147,14 @@ typedef struct
     uint8_t  menu_sel;
     uint8_t  trig_src;       /* 触发通道：1 / 2 */
     uint8_t  trig_edge;      /* Trigger_Edge：关 / 上升 / 下降 */
+    uint8_t  trig_mode;      /* APP_TRIG_MODE_xxx */
+    uint8_t  trig_pre_idx;   /* 0 / 1 / 2 -> 0% / 25% / 50% */
+    uint8_t  holdoff_idx;    /* 0..APP_HOLDOFF_COUNT-1 */
+    uint8_t  acq_phase;      /* APP_PHASE_xxx，采集/界面共享 */
+    uint8_t  single_done;    /* SINGLE 已完成并停采 */
+    uint8_t  acq_error;      /* 最近一帧采集失败 */
     int32_t  trig_level_mv;  /* 触发电平（mV，带符号） */
+    uint32_t holdoff_until;  /* Holdoff 到期 tick；0 = 无 */
     uint32_t sps;
     uint32_t tdiv_us;
 } App_State;
@@ -163,6 +168,7 @@ typedef struct
     uint32_t       sps;
     uint32_t       seq;      /* 发布序号，0 表示还没有任何一帧 */
     uint8_t        trig;     /* 本帧触发状态，见 APP_TRIG_STATE_xxx */
+    uint16_t       trig_x;   /* 锁定帧触发点 x；未锁定为 APP_TRIG_X_INVALID */
 } Scope_Frame;
 
 /* 本帧触发状态（随帧发布，界面任务据此画触发电平标记） */
@@ -170,6 +176,33 @@ typedef struct
 #define APP_TRIG_STATE_LOCKED   1U   /* 找到触发点：灰色虚线 */
 #define APP_TRIG_STATE_MISSING  2U   /* 没找到触发点：红色虚线 */
 
+/* 触发模式 / 采集相位（s_st 与界面共享的 8 位标量） */
+#define APP_TRIG_MODE_AUTO      0U
+#define APP_TRIG_MODE_NORMAL    1U
+#define APP_TRIG_MODE_SINGLE    2U
+#define APP_TRIG_MODE_COUNT     3U
+
+#define APP_PHASE_HOLD          0U
+#define APP_PHASE_ARMED         1U
+#define APP_PHASE_WAIT          2U
+#define APP_PHASE_LOCKED        3U
+#define APP_PHASE_HOLDOFF       4U
+#define APP_PHASE_DONE          5U
+#define APP_PHASE_ERROR         6U
+
+#define APP_TRIG_X_INVALID      0xFFFFU
+
+#define APP_PRE_COUNT           3U
+#define APP_HOLDOFF_COUNT       6U
+
+/* 预触发比例只开放 0 / 25 / 50%；post 必须补满一屏 */
+static const uint16_t k_pre_samples[APP_PRE_COUNT] = { 0U, 80U, 160U };
+static const uint8_t  k_pre_pct[APP_PRE_COUNT]     = { 0U, 25U, 50U };
+static const uint16_t k_holdoff_ms[APP_HOLDOFF_COUNT] =
+{
+    0U, 20U, 50U, 100U, 200U, 500U
+};
+
 static App_State       s_st;
 static uint32_t        s_raw[APP_CAP_RAW];   /* 采集任务私有：DMA 目标缓冲 */
 static int32_t         s_mv1[APP_CAP_RAW];   /* 采集任务私有：换算后的 mV（整段） */
@@ -181,6 +214,7 @@ static SemaphoreHandle_t s_lock;             /* 保护 s_frame / s_have_frame */
 static SemaphoreHandle_t s_bus_lock;         /* 屏刷(SPI) 与 ADC 采集互斥 */
 static uint8_t         s_have_frame;         /* 至少发布过一帧（互斥量保护） */
 static uint8_t         s_draw_pending;       /* 有一帧欠着没画（界面任务私有） */
+static uint8_t         s_phase_last;         /* 上次画出的采集相位（界面私有） */
 static uint8_t         s_auto_pass;          /* AUTO 还要在新帧上再算几遍（界面私有） */
 static Fft_Result      s_fft;                /* 界面私有：最近一次频谱结果 */
 static uint32_t        s_fft_seq;            /* s_fft 对应的帧序号（0 = 还没算过） */
@@ -323,7 +357,29 @@ static void App_Timebase(void)
 
 /* 迟滞取 1/20 格（一格的 5%）：太小会被噪声反复穿越，太大又难触发。
    至少 1 mV，否则整型除法会把小档位压成 0，退化成单阈值比较。 */
-static void App_TriggerConfig(Trigger_Config *cfg)
+static uint16_t App_PreSamples(void)
+{
+    uint8_t idx = s_st.trig_pre_idx;
+
+    if (idx >= APP_PRE_COUNT)
+    {
+        idx = (uint8_t)(APP_PRE_COUNT - 1U);
+    }
+    return k_pre_samples[idx];
+}
+
+static uint16_t App_HoldoffMs(void)
+{
+    uint8_t idx = s_st.holdoff_idx;
+
+    if (idx >= APP_HOLDOFF_COUNT)
+    {
+        idx = (uint8_t)(APP_HOLDOFF_COUNT - 1U);
+    }
+    return k_holdoff_ms[idx];
+}
+
+static void App_TriggerConfig(Trigger_Config *cfg, uint16_t pre)
 {
     int32_t hyst = (int32_t)App_TrigVdivMv() / 20;
 
@@ -332,11 +388,16 @@ static void App_TriggerConfig(Trigger_Config *cfg)
         hyst = 1;
     }
 
+    if (pre >= APP_CAP_LEN)
+    {
+        pre = (uint16_t)(APP_CAP_LEN - 1U);
+    }
+
     cfg->level_mv      = s_st.trig_level_mv;
     cfg->hysteresis_mv = hyst;
     cfg->edge          = (Trigger_Edge)s_st.trig_edge;
-    cfg->pre_samples   = (uint16_t)APP_TRIG_PRE;
-    cfg->post_samples  = (uint16_t)APP_TRIG_POST;
+    cfg->pre_samples   = pre;
+    cfg->post_samples  = (uint16_t)(APP_CAP_LEN - pre);
 }
 
 /* 触发电平限制在屏幕上下各 5 格以内：再往外就永远碰不到波形，
@@ -367,6 +428,153 @@ static void App_StepEdge(int16_t delta)
     s_st.trig_edge = (uint8_t)(v % 3);
 }
 
+/* 菜单里的循环步进：AUTO/NORMAL/SINGLE、预触发、Holdoff 共用 */
+static uint8_t App_StepCyclic(uint8_t idx, int16_t delta, uint8_t count)
+{
+    int16_t v;
+
+    if (count == 0U)
+    {
+        return 0U;
+    }
+
+    v = (int16_t)idx + delta;
+    while (v < 0)
+    {
+        v = (int16_t)(v + (int16_t)count);
+    }
+    return (uint8_t)(v % (int16_t)count);
+}
+
+/* 上一次触发后的 Holdoff 是否还没到期；tick 回绕用有符号差值判断 */
+static uint8_t App_HoldoffActive(uint32_t now)
+{
+    uint32_t until = s_st.holdoff_until;
+
+    if (until == 0U)
+    {
+        return 0U;
+    }
+    return ((int32_t)(now - until) < 0) ? 1U : 0U;
+}
+
+/* 模式/预触发/Holdoff 改变后重新武装：清掉单次完成和旧 Holdoff，不改 running */
+static void App_TriggerRearm(void)
+{
+    taskENTER_CRITICAL();
+    s_st.single_done   = 0U;
+    s_st.holdoff_until = 0U;
+    s_st.acq_error     = 0U;
+    s_st.acq_phase     = (s_st.running != 0U) ? APP_PHASE_ARMED : APP_PHASE_HOLD;
+    taskEXIT_CRITICAL();
+}
+
+/* KEY4：HOLD -> RUN（重新武装）/ RUN -> HOLD。所有状态迁移在短临界区内完成。 */
+static void App_ToggleRun(void)
+{
+    taskENTER_CRITICAL();
+
+    if (s_st.running != 0U)
+    {
+        s_st.running       = 0U;
+        s_st.single_done   = 0U;
+        s_st.holdoff_until = 0U;
+        s_st.acq_error     = 0U;
+        s_st.acq_phase     = APP_PHASE_HOLD;
+    }
+    else
+    {
+        s_st.running       = 1U;
+        s_st.single_done   = 0U;
+        s_st.holdoff_until = 0U;
+        s_st.acq_error     = 0U;
+        s_st.acq_phase     = APP_PHASE_ARMED;
+    }
+
+    taskEXIT_CRITICAL();
+}
+
+/* 触发策略：决定本帧是否发布，以及发布成什么状态。
+   返回 1 = 发布；0 = 保持上一帧。found 对应 APP_TRIG_STATE_LOCKED。 */
+static uint8_t App_TriggerPolicyStep(uint8_t found, uint16_t trig_x, uint32_t now,
+                                     uint8_t *publish_state, uint16_t *publish_x)
+{
+    uint8_t  mode          = s_st.trig_mode;
+    uint8_t  holdoff_active = App_HoldoffActive(now);
+    uint16_t holdoff_ms    = App_HoldoffMs();
+
+    *publish_state = APP_TRIG_STATE_OFF;
+    *publish_x     = APP_TRIG_X_INVALID;
+
+    /* 触发关闭：三种模式都自由运行，SINGLE 也不停 */
+    if (s_st.trig_edge == (uint8_t)TRIGGER_EDGE_OFF)
+    {
+        taskENTER_CRITICAL();
+        s_st.acq_phase = APP_PHASE_WAIT;
+        taskEXIT_CRITICAL();
+        return 1U;
+    }
+
+    if ((found != 0U) && (holdoff_active == 0U))
+    {
+        if (mode == APP_TRIG_MODE_SINGLE)
+        {
+            taskENTER_CRITICAL();
+            s_st.running       = 0U;
+            s_st.single_done   = 1U;
+            s_st.holdoff_until = 0U;
+            s_st.acq_phase     = APP_PHASE_DONE;
+            taskEXIT_CRITICAL();
+
+            *publish_state = APP_TRIG_STATE_LOCKED;
+            *publish_x     = trig_x;
+            return 1U;
+        }
+
+        taskENTER_CRITICAL();
+        if (holdoff_ms != 0U)
+        {
+            s_st.holdoff_until = now + pdMS_TO_TICKS(holdoff_ms);
+        }
+        else
+        {
+            s_st.holdoff_until = 0U;
+        }
+        s_st.acq_phase = (holdoff_ms != 0U) ? APP_PHASE_HOLDOFF
+                                            : APP_PHASE_LOCKED;
+        taskEXIT_CRITICAL();
+
+        *publish_state = APP_TRIG_STATE_LOCKED;
+        *publish_x     = trig_x;
+        return 1U;
+    }
+
+    if (mode == APP_TRIG_MODE_AUTO)
+    {
+        if (holdoff_active == 0U)
+        {
+            taskENTER_CRITICAL();
+            s_st.acq_phase = APP_PHASE_WAIT;
+            taskEXIT_CRITICAL();
+
+            *publish_state = APP_TRIG_STATE_MISSING;
+            *publish_x     = APP_TRIG_X_INVALID;
+            return 1U;
+        }
+
+        taskENTER_CRITICAL();
+        s_st.acq_phase = APP_PHASE_HOLDOFF;
+        taskEXIT_CRITICAL();
+        return 0U;
+    }
+
+    taskENTER_CRITICAL();
+    s_st.acq_phase = (holdoff_active != 0U) ? APP_PHASE_HOLDOFF
+                                            : APP_PHASE_WAIT;
+    taskEXIT_CRITICAL();
+    return 0U;
+}
+
 /* ------------------------------------------------------------------ */
 /* 采集                                                                */
 /* ------------------------------------------------------------------ */
@@ -396,16 +604,24 @@ static uint32_t App_CaptureTimeoutMs(uint32_t sps)
    输出第 i 点对应 (index - PRE + i) + frac 个采样周期，
    于是第 160 点恰好落在穿越时刻（屏幕中线），触发点不再随采样网格跳动。
    就地覆盖是安全的：源下标 a = index - PRE + i 满足 a >= i（index >= PRE）。 */
-static void App_ResampleWindow(int32_t *buf, uint16_t index, uint16_t frac_q16)
+static void App_ResampleWindow(int32_t *buf, uint16_t index, uint16_t frac_q16,
+                              uint16_t pre)
 {
     uint32_t i;
     uint32_t a;
     int32_t  v0;
     int32_t  v1;
 
+    /* 调用方 App_Capture 已经校验；这里再守一次，避免坏参数越界读。 */
+    if ((pre > index) ||
+        (((uint32_t)index - (uint32_t)pre + APP_CAP_LEN) >= APP_CAP_RAW))
+    {
+        return;
+    }
+
     for (i = 0U; i < APP_CAP_LEN; i++)
     {
-        a  = (uint32_t)index - (uint32_t)APP_TRIG_PRE + i;
+        a  = (uint32_t)index - (uint32_t)pre + i;
         v0 = buf[a];
         v1 = buf[a + 1U];
 
@@ -445,13 +661,25 @@ static int32_t App_AutoLevel(const int32_t *mv)
                 触发锁定时为 0（两路已就地重采样，第 160 点就是穿越时刻）；
                 没触发 / 触发关闭时是整段里的裸窗口起点。
    *trig_state APP_TRIG_STATE_xxx
-   返回 1 表示 DMA 采集正常完成（超时也照样换算，画面不会出现假 0 线）。 */
-static uint8_t App_Capture(uint32_t sps, uint16_t *win_start, uint8_t *trig_state)
+   返回 1 表示 DMA 采集正常完成；失败时不换算、不发布，由调用方置错误态。 */
+static uint8_t App_Capture(uint32_t sps, uint16_t pre,
+                           uint16_t *win_start, uint8_t *trig_state,
+                           uint16_t *trig_x)
 {
     uint16_t i;
     uint8_t  status;
-    uint32_t start = (uint32_t)APP_TRIG_PRE;
+    uint16_t start = (uint16_t)APP_TRIG_PRE;
     uint8_t  state = APP_TRIG_STATE_OFF;
+    uint16_t tx    = APP_TRIG_X_INVALID;
+
+    if (pre >= APP_CAP_LEN)
+    {
+        pre = (uint16_t)(APP_CAP_LEN - 1U);
+    }
+
+    *win_start  = start;
+    *trig_state = state;
+    *trig_x     = tx;
 
     status = (uint8_t)ADC_Drv_CaptureStart(s_raw, APP_CAP_RAW);
     if (status == (uint8_t)ADC_DRV_OK)
@@ -460,8 +688,14 @@ static uint8_t App_Capture(uint32_t sps, uint16_t *win_start, uint8_t *trig_stat
         (void)ADC_Drv_CaptureStop();
     }
 
-    /* 不管成功还是超时都换算一遍：超时时缓冲区里可能是上一次的旧数据，
-       但至少不会让画面上出现全 0 的假直线。 */
+    /* 失败时不用旧缓冲凑一帧：上一帧的波形比"把旧数据当新数据"更诚实。 */
+    if (status != (uint8_t)ADC_DRV_OK)
+    {
+        s_st.acq_error = 1U;
+        return 0U;
+    }
+    s_st.acq_error = 0U;
+
     for (i = 0U; i < APP_CAP_RAW; i++)
     {
         s_mv1[i] = Frontend_RawToMv(FRONTEND_CH1, ADC_Drv_WordCh1(s_raw[i]));
@@ -473,18 +707,17 @@ static uint8_t App_Capture(uint32_t sps, uint16_t *win_start, uint8_t *trig_stat
         Trigger_Config  cfg;
         Trigger_Point   tp;
         const int32_t  *ch;
+        uint8_t         mode = s_st.trig_mode;
 
-        App_TriggerConfig(&cfg);
+        App_TriggerConfig(&cfg, pre);
         ch = (s_st.trig_src == 2U) ? s_mv2 : s_mv1;
 
         state = APP_TRIG_STATE_MISSING;      /* 先假定找不到 */
         tp    = Trigger_Find(ch, (uint16_t)APP_CAP_RAW, &cfg);
 
-        /* AUTO 电平：指定电平找不到触发点时，再取信号中点试一次。
-           单极性 PWM / 逻辑信号在默认 0 mV 下永远凑不出"先低于电平-迟滞"，
-           没有这一步用户必须先进菜单把电平调进幅度范围。成功时把实际用到
-           的电平写回状态，菜单里的数值和屏幕上的电平线会一起跟过去。 */
-        if (tp.index < 0)
+        /* AUTO 电平只在 AUTO 模式回退；NORMAL/SINGLE 必须严格按用户电平，
+           否则单次触发会"自己改电平然后触发"，不可解释。 */
+        if ((tp.index < 0) && (mode == APP_TRIG_MODE_AUTO))
         {
             int32_t auto_level = App_AutoLevel(ch);
 
@@ -501,29 +734,34 @@ static uint8_t App_Capture(uint32_t sps, uint16_t *win_start, uint8_t *trig_stat
 
         if (tp.index >= 0)
         {
-            /* 用亚采样位置把两路都重采样到同一个时间原点：触发时刻正好
-               落在显示窗第 160 点（屏幕中线）。这样相邻帧的波形只差 ADC
-               噪声，增量刷新的行指纹能跳过绝大部分行，刷新率才不会被
-               触发的 ±1 像素相位抖动拖回"整屏重画"的水平。
-               重采样后显示窗口固定从 0 开始。 */
-            App_ResampleWindow(s_mv1, (uint16_t)tp.index, tp.frac_q16);
-            App_ResampleWindow(s_mv2, (uint16_t)tp.index, tp.frac_q16);
-            start = 0U;
-            state = APP_TRIG_STATE_LOCKED;
+            /* 预触发为 pre 时，输出第 i 点的源下标是 index-pre+i；
+               第 pre 点正好对齐穿越时刻。边界由 Trigger_Find 的
+               first/last 保证，这里再显式校验一次。 */
+            if ((tp.index >= (int32_t)pre) &&
+                (((uint32_t)tp.index - (uint32_t)pre + APP_CAP_LEN) < APP_CAP_RAW))
+            {
+                App_ResampleWindow(s_mv1, (uint16_t)tp.index, tp.frac_q16, pre);
+                App_ResampleWindow(s_mv2, (uint16_t)tp.index, tp.frac_q16, pre);
+                start = 0U;
+                state = APP_TRIG_STATE_LOCKED;
+                tx    = pre;
+            }
         }
     }
 
-    *win_start  = (uint16_t)start;
+    *win_start  = start;
     *trig_state = state;
+    *trig_x     = tx;
 
-    return (status == (uint8_t)ADC_DRV_OK) ? 1U : 0U;
+    return 1U;
 }
 
 /* 把本帧交给界面任务：持锁只做内存拷贝，不碰任何硬件。
    win_start 是显示窗口在整段采集里的起点（触发点左侧），
    只发布这一窗 320 点，界面层不需要知道触发搜索的存在。 */
 static void App_PublishFrame(const Measure_Result meas[2], uint32_t sps,
-                             uint16_t win_start, uint8_t trig_state)
+                             uint16_t win_start, uint8_t trig_state,
+                             uint16_t trig_x)
 {
     if (s_lock == NULL)
     {
@@ -539,8 +777,9 @@ static void App_PublishFrame(const Measure_Result meas[2], uint32_t sps,
     (void)memcpy(s_frame.mv2, &s_mv2[win_start], sizeof(s_frame.mv2));
     s_frame.meas[0] = meas[0];
     s_frame.meas[1] = meas[1];
-    s_frame.sps  = sps;
-    s_frame.trig = trig_state;
+    s_frame.sps    = sps;
+    s_frame.trig   = trig_state;
+    s_frame.trig_x = trig_x;
     s_frame.seq++;
     s_have_frame = 1U;
 
@@ -568,9 +807,10 @@ static uint8_t App_PullFrame(void)
         (void)memcpy(s_view.mv2, s_frame.mv2, sizeof(s_view.mv2));
         s_view.meas[0] = s_frame.meas[0];
         s_view.meas[1] = s_frame.meas[1];
-        s_view.sps  = s_frame.sps;
-        s_view.trig = s_frame.trig;
-        s_view.seq  = s_frame.seq;
+        s_view.sps    = s_frame.sps;
+        s_view.trig   = s_frame.trig;
+        s_view.trig_x = s_frame.trig_x;
+        s_view.seq    = s_frame.seq;
         got = 1U;
     }
 
@@ -583,6 +823,18 @@ static uint8_t App_PullFrame(void)
 /* 绘制                                                                */
 /* ------------------------------------------------------------------ */
 
+/* 状态栏显示“屏幕上这一帧”的时基，而不是下一次采集才会用的待生效设置。
+   SINGLE/HOLD 停采后改 Time/div，旧帧不可能凭空换时基；用 s_view.sps
+   让时间/采样率与波形保持一致，菜单仍显示待生效值。 */
+static uint32_t App_DisplaySps(void)
+{
+    if ((s_view.seq != 0U) && (s_view.sps != 0U))
+    {
+        return s_view.sps;
+    }
+    return s_st.sps;
+}
+
 static void App_DrawBars(void)
 {
     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
@@ -590,19 +842,25 @@ static void App_DrawBars(void)
 
     StatusBar_Info sb;
     ParamBar_Info  pb;
+    uint32_t       disp_sps;
 
     /* 先清零，结构体填充字节才不会让 memcmp 误判 */
     (void)memset(&sb, 0, sizeof(sb));
 
+    /* 状态栏跟当前显示帧走：SINGLE/HOLD 停采后改 Time/div 只影响下一次
+       采集；旧帧的时基/采样率保持不变，菜单里显示待生效值并标 PEND。 */
+    disp_sps        = App_DisplaySps();
     sb.channel      = s_st.measure_ch;
     sb.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
     sb.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
-    sb.tdiv_us      = s_st.tdiv_us;
-    sb.sample_rate  = s_st.sps;
+    sb.tdiv_us      = (disp_sps != 0U) ? (APP_SPS_NUM / disp_sps) : s_st.tdiv_us;
+    sb.sample_rate  = disp_sps;
     sb.range1       = (uint8_t)Frontend_GetRange(FRONTEND_CH1);
     sb.range2       = (uint8_t)Frontend_GetRange(FRONTEND_CH2);
     sb.running      = s_st.running;
-    sb.rate_limited = s_st.rate_limited;
+    sb.setting_pending = ((s_view.seq != 0U) && (disp_sps != 0U) &&
+                          ((APP_SPS_NUM / disp_sps) != s_st.tdiv_us)) ? 1U : 0U;
+    sb.rate_limited = (sb.setting_pending != 0U) ? 0U : s_st.rate_limited;
     sb.fft          = (s_st.show_mode == APP_SHOW_FFT) ? 1U : 0U;
 
     /* 状态栏内容在多数帧里不变，整条重画要 14 KB，值得跳过 */
@@ -660,9 +918,77 @@ static void App_BuildSpectrum(const Fft_Result *fft)
     }
 }
 
+/* 当前模式的波形区角标：文字 + 颜色。不改变任何状态。 */
+static const char *App_TrigBadgeText(uint16_t *color)
+{
+    if ((s_st.acq_error != 0U) || (s_st.acq_phase == APP_PHASE_ERROR))
+    {
+        *color = VIEW_COLOR_SELECT;
+        return "ACQ ERROR";
+    }
+
+    if (s_st.trig_edge == (uint8_t)TRIGGER_EDGE_OFF)
+    {
+        *color = VIEW_COLOR_LABEL;
+        return "TRIG OFF";
+    }
+
+    if ((s_st.running == 0U) && (s_st.acq_phase != APP_PHASE_DONE))
+    {
+        *color = VIEW_COLOR_HOLD;
+        return "HOLD";
+    }
+
+    if (s_st.trig_mode == APP_TRIG_MODE_AUTO)
+    {
+        /* 用当前相位而不是上一帧的 trig 状态：刚切回 AUTO / 重新武装时，
+           屏幕上的旧帧可能还带着 LOCKED，不能继续显示 AUTO TRIG。 */
+        if ((s_st.acq_phase == APP_PHASE_LOCKED) ||
+            (s_st.acq_phase == APP_PHASE_HOLDOFF))
+        {
+            *color = VIEW_COLOR_RUN;
+            return "AUTO TRIG";
+        }
+        *color = VIEW_COLOR_LABEL;
+        return "AUTO FREE";
+    }
+
+    if (s_st.trig_mode == APP_TRIG_MODE_NORMAL)
+    {
+        if (s_st.acq_phase == APP_PHASE_HOLDOFF)
+        {
+            *color = VIEW_COLOR_HOLD;
+            return "NORMAL HOLD";
+        }
+        if (s_st.acq_phase == APP_PHASE_LOCKED)
+        {
+            *color = VIEW_COLOR_RUN;
+            return "NORMAL TRIG";
+        }
+        *color = VIEW_COLOR_HOLD;
+        return "NORMAL WAIT";
+    }
+
+    if (s_st.acq_phase == APP_PHASE_DONE)
+    {
+        *color = VIEW_COLOR_RUN;
+        return "SINGLE DONE";
+    }
+    if (s_st.running != 0U)
+    {
+        *color = VIEW_COLOR_HOLD;
+        return "SINGLE ARMED";
+    }
+
+    *color = VIEW_COLOR_HOLD;
+    return "HOLD";
+}
+
 static void App_DrawWave(void)
 {
     WaveView_Data wd;
+    const char   *badge;
+    uint16_t      badge_fg;
 
     /* 还没采到过数据（上电 HOLD 状态）：保持空白，不要画一条假的 0 V 直线 */
     if (s_view.seq == 0U)
@@ -684,6 +1010,9 @@ static void App_DrawWave(void)
         }
         App_BuildSpectrum(&s_fft);
 
+        /* 频谱模式不画时域触发标记；先清掉可能残留的旧标记。 */
+        WaveView_DrawTriggerPos(0U, 0U);
+
         wd.ch1        = (is_ch1 != 0U) ? s_spec : 0;
         wd.ch2        = (is_ch1 != 0U) ? 0 : s_spec;
         wd.count      = APP_CAP_LEN;
@@ -694,7 +1023,12 @@ static void App_DrawWave(void)
         wd.show2      = (uint8_t)((is_ch1 != 0U) ? 0U : 1U);
         wd.trig_mv    = 0;
         wd.trig_state = APP_TRIG_STATE_OFF;   /* 频谱模式下不画触发电平线 */
+        wd.trig_x     = 0U;
+        wd.trig_x_valid = 0U;
         WaveView_DrawTrace(&wd);
+
+        badge = App_TrigBadgeText(&badge_fg);
+        WaveView_DrawBadge(badge, badge_fg);
         return;
     }
 
@@ -714,17 +1048,34 @@ static void App_DrawWave(void)
     wd.trig_state = (s_st.trig_edge == (uint8_t)TRIGGER_EDGE_OFF)
                         ? APP_TRIG_STATE_OFF
                         : s_view.trig;
+    wd.trig_x = s_view.trig_x;
+    wd.trig_x_valid = ((wd.trig_state == APP_TRIG_STATE_LOCKED) &&
+                       (wd.trig_x < APP_CAP_LEN)) ? 1U : 0U;
     WaveView_DrawTrace(&wd);
+
+    /* 标记先画、角标后画：角标固定在 x=5..78，0/80/160 三个标记位置都不重叠。 */
+    WaveView_DrawTriggerPos(wd.trig_x, wd.trig_x_valid);
+    badge = App_TrigBadgeText(&badge_fg);
+    WaveView_DrawBadge(badge, badge_fg);
 }
 
 static void App_DrawMenu(void)
 {
     ScopeMenu_Info mi;
+    uint8_t pre_idx = s_st.trig_pre_idx;
+
+    if (pre_idx >= APP_PRE_COUNT)
+    {
+        pre_idx = (uint8_t)(APP_PRE_COUNT - 1U);
+    }
 
     mi.sel          = s_st.menu_sel;
     mi.vdiv_mv1     = App_VdivMv(FRONTEND_CH1);
     mi.vdiv_mv2     = App_VdivMv(FRONTEND_CH2);
     mi.tdiv_us      = k_tdiv_us[s_st.tdiv_idx];
+    mi.trig_mode    = s_st.trig_mode;
+    mi.trig_pre     = k_pre_pct[pre_idx];
+    mi.holdoff_ms   = App_HoldoffMs();
     mi.trig_src     = s_st.trig_src;
     mi.trig_edge    = (Trigger_Edge)s_st.trig_edge;
     mi.trig_level_mv = s_st.trig_level_mv;
@@ -920,8 +1271,8 @@ static uint8_t App_HandleMain(int16_t d1, int16_t d2, uint8_t key)
     }
     else if (key == 4U)
     {
-        s_st.running = (s_st.running == 0U) ? 1U : 0U;
-        redraw       = 1U;
+        App_ToggleRun();
+        redraw = 1U;
     }
 
     /* 编码器1：当前通道的垂直档位（两路各自独立，KEY1 决定调哪一路） */
@@ -1210,6 +1561,24 @@ static uint8_t App_HandleMenu(int16_t d1, int16_t d2, uint8_t key)
                 App_ClampLevel();
                 break;
 
+            case SCOPE_MENU_ROW_TRIG_MODE:
+                s_st.trig_mode = App_StepCyclic(s_st.trig_mode, d2,
+                                                APP_TRIG_MODE_COUNT);
+                App_TriggerRearm();
+                break;
+
+            case SCOPE_MENU_ROW_PRE:
+                s_st.trig_pre_idx = App_StepCyclic(s_st.trig_pre_idx, d2,
+                                                   APP_PRE_COUNT);
+                App_TriggerRearm();
+                break;
+
+            case SCOPE_MENU_ROW_HOLDOFF:
+                s_st.holdoff_idx = App_StepCyclic(s_st.holdoff_idx, d2,
+                                                  APP_HOLDOFF_COUNT);
+                App_TriggerRearm();
+                break;
+
             default:
                 break;
         }
@@ -1237,10 +1606,20 @@ void App_Scope_Init(void)
     s_st.trig_src     = 1U;                          /* 默认在 CH1 上触发 */
     s_st.trig_edge    = (uint8_t)TRIGGER_EDGE_RISING;/* 默认上升沿 */
     s_st.trig_level_mv = 0;                          /* 默认以 0 V 为触发电平 */
+    s_st.trig_mode    = APP_TRIG_MODE_AUTO;          /* 默认 AUTO：与旧版自由运行一致 */
+    s_st.trig_pre_idx = 2U;                          /* 默认 50% 预触发 = 160 点 */
+    s_st.holdoff_idx  = 0U;                          /* 默认无 Holdoff */
+    s_st.acq_phase    = APP_PHASE_HOLD;              /* 上电 HOLD */
+    s_st.single_done  = 0U;
+    s_st.acq_error    = 0U;
+    s_st.holdoff_until = 0U;
 
     (void)memset(&s_frame, 0, sizeof(s_frame));
     (void)memset(&s_view, 0, sizeof(s_view));
-    s_have_frame = 0U;
+    s_frame.trig_x = APP_TRIG_X_INVALID;
+    s_view.trig_x  = APP_TRIG_X_INVALID;
+    s_phase_last   = APP_PHASE_HOLD;
+    s_have_frame   = 0U;
 
     /* 帧交接互斥量：调度器启动前创建也是合法的 */
     s_lock = xSemaphoreCreateMutex();
@@ -1301,35 +1680,105 @@ static uint8_t App_UiDrawFrame(void)
     return 1U;
 }
 
+/* 采集相位变化时通知界面重画角标；返回 1 = 变了 */
+static uint8_t App_PhaseChanged(void)
+{
+    uint8_t phase = s_st.acq_phase;
+
+    if (phase != s_phase_last)
+    {
+        s_phase_last = phase;
+        return 1U;
+    }
+    return 0U;
+}
+
 uint8_t App_Scope_AcqStep(void)
 {
     uint32_t       sps;
+    uint32_t       now;
     uint16_t       win_start;
+    uint16_t       trig_x;
+    uint16_t       pre;
     uint8_t        trig_state;
+    uint8_t        mode;
+    uint8_t        edge;
+    uint8_t        found;
+    uint8_t        published;
+    uint8_t        pub_state;
+    uint16_t       pub_x;
     Measure_Result meas[2];
 
-    /* HOLD：不采集，直接把 CPU 让出去 */
+    /* HOLD：不采集，直接把 CPU 让出去。SINGLE 完成后 running=0 但相位要
+       保持 DONE，主界面角标才能显示 SINGLE DONE，不能被 HOLD 覆盖。 */
     if (s_st.running == 0U)
+    {
+        if (s_st.acq_phase != APP_PHASE_DONE)
+        {
+            taskENTER_CRITICAL();
+            s_st.acq_phase = APP_PHASE_HOLD;
+            taskEXIT_CRITICAL();
+        }
+        return 0U;
+    }
+
+    /* 单次已完成，但 running 还没来得及被主循环看到：不要重采。 */
+    if (s_st.single_done != 0U)
     {
         return 0U;
     }
 
     /* 参数各自是原子标量，先取到本地，保证一帧内用的是同一组值 */
-    sps = s_st.sps;
+    sps  = s_st.sps;
+    pre  = App_PreSamples();
+    mode = s_st.trig_mode;
+    edge = s_st.trig_edge;
 
     /* 采集期间不刷屏：避免 SPI 电流尖峰耦合进采样窗口（见 APP_SERIALIZE_ACQ_DRAW） */
     App_BusLock();
-    (void)App_Capture(sps, &win_start, &trig_state);
+    (void)App_Capture(sps, pre, &win_start, &trig_state, &trig_x);
     App_BusUnlock();
 
-    /* 波形和测量必须用同一份缓冲（同一个显示窗口）。采集判定失败时缓冲区里
-       也可能已经搬进了大半帧（波形区照样在画它），所以测量无条件跟着走，
-       否则会出现"波形在动、RMS/DC 一动不动"。
-       两路都测：HOLD 时按 KEY1 切通道，要能立刻显示另一路的最后一帧结果。 */
+    /* 只看本次采集的错误标志：成功时 App_Capture 已清零，不能让上一帧
+       遗留的 ERROR 相位把恢复后的采集永久挡在门外。 */
+    if (s_st.acq_error != 0U)
+    {
+        taskENTER_CRITICAL();
+        s_st.acq_phase = APP_PHASE_ERROR;
+        taskEXIT_CRITICAL();
+        return 0U;
+    }
+
+    /* 采集期间用户可能改了运行状态/模式/边沿/预触发：这一帧的窗口和触发
+       条件已经对不上，直接丢弃，等下一帧按新设置采。丢帧不发布，屏幕保持
+       上一帧，不会闪出半帧旧数据。 */
+    if ((s_st.running == 0U) || (mode != s_st.trig_mode) ||
+        (edge != s_st.trig_edge) || (pre != App_PreSamples()))
+    {
+        taskENTER_CRITICAL();
+        s_st.acq_phase = (s_st.running != 0U) ? APP_PHASE_ARMED
+                                              : APP_PHASE_HOLD;
+        taskEXIT_CRITICAL();
+        return 0U;
+    }
+
+    found = (trig_state == APP_TRIG_STATE_LOCKED) ? 1U : 0U;
+    now   = (uint32_t)xTaskGetTickCount();
+
+    /* 触发策略决定这一帧是发布、保持上一帧，还是 SINGLE 完成后停采。 */
+    published = App_TriggerPolicyStep(found, trig_x, now,
+                                      &pub_state, &pub_x);
+    if (published == 0U)
+    {
+        return 0U;
+    }
+
+    /* 波形和测量必须用同一份缓冲（同一个显示窗口）。两路都测：HOLD 时按
+       KEY1 切通道，要能立刻显示另一路的最后一帧结果。 */
     Measure_Analyze(&s_mv1[win_start], APP_CAP_LEN, sps, &meas[0]);
     Measure_Analyze(&s_mv2[win_start], APP_CAP_LEN, sps, &meas[1]);
 
-    App_PublishFrame(meas, sps, win_start, trig_state);
+    App_PublishFrame(meas, sps, win_start, pub_state, pub_x);
 
     return 1U;
 }
@@ -1386,6 +1835,13 @@ uint8_t App_Scope_UiStep(void)
             }
         }
 
+        /* 相位可能在菜单打开期间变化（NORMAL WAIT -> TRIG、SINGLE DONE），
+           角标必须跟着更新；没有新帧也要重画一次。 */
+        if (App_PhaseChanged() != 0U)
+        {
+            redraw = 1U;
+        }
+
         if (s_st.menu != 0U)
         {
             /* 仍在菜单里：重画波形区 + 弹窗 + 上下条带 */
@@ -1420,6 +1876,13 @@ uint8_t App_Scope_UiStep(void)
         redraw = 1U;
     }
 
+    /* 相位变化不一定伴随新帧（NORMAL 等待、SINGLE 完成、采集错误），
+       角标要独立于帧序号更新。 */
+    if (App_PhaseChanged() != 0U)
+    {
+        redraw = 1U;
+    }
+
     /* 记下"欠一帧"：这次拿不到总线锁也留到下一轮画，不把按键输入一起卡住 */
     if (redraw != 0U)
     {
diff --git a/User/View/Inc/ScopeView.h b/User/View/Inc/ScopeView.h
index f408f11..a5e7955 100644
--- a/User/View/Inc/ScopeView.h
+++ b/User/View/Inc/ScopeView.h
@@ -90,6 +90,7 @@ typedef struct
     uint8_t  range2;        /* CH2 前端量程：0 = 大量程(W)，1 = 小量程(S) */
     uint8_t  running;       /* 1 = RUN，0 = HOLD */
     uint8_t  rate_limited;  /* 1 = 采样率被硬件上限钳位，显示 LIMIT */
+    uint8_t  setting_pending; /* 1 = 有新时基待生效，显示 PEND */
     uint8_t  fft;           /* 1 = 频谱显示：V/div 位置显示 FFT，Time 位置改频率/格 */
 } StatusBar_Info;
 
@@ -126,6 +127,8 @@ typedef struct
     uint8_t         show2;
     int32_t         trig_mv;    /* 触发电平（mV）；trig_state = 0 时不画 */
     uint8_t         trig_state; /* 0 = 触发关闭，1 = 已锁定，2 = 未找到触发点 */
+    uint16_t        trig_x;     /* 触发点显示横坐标 0..319；trig_x_valid=0 时无效 */
+    uint8_t         trig_x_valid; /* 1 = 画顶部触发位置标记 */
 } WaveView_Data;
 
 /* ================================================================== */
@@ -174,9 +177,19 @@ void WaveView_DrawMessage(const char *text);
 
 /**
   * @brief  在波形区左上角画一行小字（用于 HOLD/触发等角标）
+  * @note   固定 74x10 区域，先铺背景再画字；不置 s_valid=0。
   */
 void WaveView_DrawBadge(const char *text, uint16_t fg);
 
+/**
+  * @brief  画/清触发位置标记（顶部 1 px 竖线 + 5 px 横线）
+  * @param  x     0..319；valid=0 时忽略
+  * @param  valid 1 = 画，0 = 清掉上一次标记
+  * @note   位置/有效位变化时先清旧标记并作废屏幕缓存，下一帧整片重画；
+  *         有效标记每帧补画一次，避免整片重画把标记擦掉。
+  */
+void WaveView_DrawTriggerPos(uint16_t x, uint8_t valid);
+
 #ifdef __cplusplus
 }
 #endif
diff --git a/User/View/Src/StatusBar.c b/User/View/Src/StatusBar.c
index f6b1a59..67736c5 100644
--- a/User/View/Src/StatusBar.c
+++ b/User/View/Src/StatusBar.c
@@ -27,6 +27,7 @@
 #define STATUS_X_MODE   210U
 #define STATUS_X_RUN    238U
 #define STATUS_X_LIMIT  260U
+#define STATUS_X_PEND   292U
 
 /* 两路 V/div 并排时的紧凑格式："500m" / "1.0V" / "10V"。
    最长 4 个字符（24 px），两个值放得进 CH 与采样率之间的 58 px。 */
@@ -206,4 +207,11 @@ void StatusBar_Draw(const StatusBar_Info *info)
         (void)Lcd_DrawString(STATUS_X_LIMIT, STATUS_TEXT_Y, "LIMIT", FONT_SMALL,
                              VIEW_COLOR_SELECT, VIEW_COLOR_BAR_BG);
     }
+
+    /* 待生效时基提示：状态栏仍显示当前帧的时基/采样率，菜单里是新值 */
+    if (info->setting_pending != 0U)
+    {
+        (void)Lcd_DrawString(STATUS_X_PEND, STATUS_TEXT_Y, "PEND", FONT_SMALL,
+                             VIEW_COLOR_HOLD, VIEW_COLOR_BAR_BG);
+    }
 }

exit=0
ok

### assistant

_reasoning_: Diff includes all F2 changes since last commit, not just bug; that's okay. Need isolate our 3 changes. Diff shows exactly:
- App_Scope helper/display fields.
- ScopeView field.
- StatusBar define/draw.
No unintended beyond F2.

But now consider a subtle bug: `sb.tdiv_us` uses `APP_SPS_NUM / disp_sps`, but `APP_SPS_NUM` may be defined as `40000000U`? If `disp_sps` from `s_view.sps` and the actual timebase was clamped, this gives effective timebase. Good. However, status bar's `sample_rate` is `disp_sps`; in FFT mode, StatusBar frequency/div uses `sample_rate`; correct.

Now, is `s_view.sps` actually the current displayed frame's sps? Yes `App_PullFrame` copies. But `App_DrawBars` can be called from `App_Scope_UiStep` after `App_PullFrame`. Need check order; likely. If `App_DrawBars` is called elsewhere before pull, minor one-frame lag. Fine.

Potential issue: `App_DrawBars` in `App_Scope_Init` before `s_lock`? It is after s_lock creation; s_view zero. Fine.

Potential issue: `PEND` is drawn at x=292. `Lcd_DrawString` uses `FONT_SMALL` width maybe 6; 292+24=316. Good. But status bar width 320; safe.
- Is there a `VIEW_COLOR_HOLD` available in StatusBar.c? It includes ScopeView.h; yes.

Now, user's bug: in SINGLE mode after capture, rotate encoder2; parameter bar timebase changed but waveform not. Our fix: status bar timebase stays old, PEND appears. That's a behavior change; we should explain. But is this what they want? Need consider whether to also make the waveform change. We need likely respond with root cause and fix, mention limitation. Maybe ask them to test. But before final, perhaps we can add a test or at least verify on hardware? No probe. We can perhaps use `stm32_doctor` to check; not necessary. We should state build 0/0 and not hardware-verified.

However, we need be careful: the user may want the waveform to update, not the status bar to freeze. If we deliver only freeze, they may say "I still want to see the waveform at new timebase". We could proactively offer a next step: if they want horizontal zoom of the frozen frame, that is a separate feature; with 320-point frame it cannot represent new data, only resample/zoom. But perhaps we should implement a more satisfying fix: **auto rearm**? Let's think again.

The bug report arose because they were in SINGLE mode and changed timebase after capture. In many scopes, after a single acquisition, changing time/div does not re-acquire; it may change horizontal scale of the stored trace (zoom). If the scope lacks zoom, the settings are pending. The user likely expects the waveform to change because the parameter bar did. If we now freeze the bar, the inconsistency is resolved but the user's action has no visible effect except PEND. They might accept if explained, but maybe not.

Could we make the waveform change in a correct way by **re-arming and immediately capturing a new frame at the new timebase**, and if trigger found, display it; in SINGLE mode, that would be a new single capture, not preserving the old. The user might want that. But if they just wanted to change the horizontal scale, they'd lose data. Hmm.

Maybe the most intuitive behavior is: **Time/div changes should take effect immediately and show a new acquisition even in SINGLE DONE; changing a setting re-arms single**. This is common in some scopes: turning time/div while stopped may re-arm? Actually many digital scopes: changing time/div in STOP mode changes the zoom, not re-arm; in SINGLE, after completion, turning time/div often changes horizontal scale of the captured waveform if memory; no new acquisition. If no memory, it might do nothing. So freeze+PEND is defensible.

Could we add a **horizontal zoom** of the captured 320 points as a display-only feature? Let's revisit data: `s_view` has 320 points captured at old sps, trigger at x=pre. If new timebase is faster (higher sps), the full screen should show fewer seconds; we can crop around trigger and resample to 320. If new timebase is slower, full screen should show more seconds than captured; we can show the captured span centered with blank margins or stretch. This is a "zoom" of stored data, not new data. If we do this, status bar can show new timebase and waveform changes; the user gets what they expect. But time axis for slower timebase would be misleading unless blank margins. We could limit horizontal zoom to faster timebases only; for slower, show "NO DATA" or keep old. Complexity. Also the display mapping currently uses 320 samples to 320 px; to zoom, we'd need resample in `App_DrawWave` and change `WaveView_Data` count? It supports `count` up to 320; we could fill a new buffer. But `s_view` is 320; need temporary. The trigger marker x would be pre; crop around pre. For faster timebase, new display window has `N = 320 * old_sps / new_sps` old samples; if N < 320, interpolate; center at trigger column pre? The trigger should remain at x=pre; old sample index pre corresponds to trigger. Take source from pre - N*pre/320? Hmm. Could use `App_ResampleWindow`-like logic. This is significant and not in F2 plan; likely overkill for a bug fix.

The project's approach is simple; freezing status bar is the minimal correct fix. I'll go with it. But maybe we should not add PEND because it's a new UI feature; however, it helps. Fine.

Need check if `PEND` overlaps with `LIMIT` when `rate_limited` false; no. Could user see PEND and understand? We can document in answer. Maybe update `StatusBar.c` header comment to list `PEND`; not essential. But for completeness:
```
*   CH1 ... | RUN | LIMIT | PEND
```
Could edit; build not needed? Comment only. Not necessary.

Need maybe update docs? The user's previous request was docs sync; now bug fix. We could update `TROUBLESHOOTING.md` or README to explain SINGLE timebase behavior. But no request. Could be useful; however, avoid scope. The final answer can explain.

Need run a static calculation/test to verify:
- Use a small script replicating `App_DisplaySps` and setting_pending for scenarios. We can do with run_code JS, no file change. It may be overkill but provides evidence. We can compute:
  - old sps 40000, new sps 20000 -> display old tdiv 1000, sample 40000, pending true.
  - after frame sps 20000 -> display 2000, pending false.
  - no frame -> s_st.
  - clamped 20us new effective 1M? Actually `k_tdiv_us[0]=20`, want 40M/20=2,000,000, clamp 1,000,000; `s_st.tdiv_us = 40M/1M = 40`. If old 1ms, pending true.
  - old frame 40us, new 20us effective 40, pending false; LIMIT true; status shows 40us, LIMIT; okay.
Could run and report. Not necessary but good verification.

Need check if `App_DisplaySps` is defined after `s_view` declaration but before `App_DrawBars`; yes. Build confirms.

Potential issue: `PEND` text at 292 may be clipped if `FONT_SMALL_WIDTH` 6 and 4 chars = 24 -> 316; okay. If width 7 -> 28 -> 320 exactly; okay. If 8 -> 32 -> 324, clipped; but font width likely 6. Could use `"PEND"` at 286? LIMIT at 260 width 30 -> 290; 286 overlaps. Current 292 is safe. If width 7, 320 exactly. Fine.

Potential issue: StatusBar `LIMIT` at 260 width 30 ends 290; PEND at 292 gap 2. Good.

Potential issue: `sb.setting_pending` field inserted between `rate_limited` and `fft`; `StatusBar_Info` may be initialized in tests with positional initializers? Search. Build would catch if missing fields not; positional initializers with fewer fields zero rest, okay. Search via grep can be done; not necessary.

Now, we might need update `F2_TRIGGER_PLAN.md` or docs to mention PEND/status behavior? The user asked earlier docs sync; but this bug fix changes UI. Could update `F2_TRIGGER_PLAN.md` §? It's a plan, not user manual. `TROUBLESHOOTING.md` maybe. But no request. The final response can mention.

Need decide whether to add a comment in `StatusBar.c` top doc. Optional. Could edit with `tools.edit`; but each extra edit risks. Not needed.

Need verify `git diff --check` for whitespace? Could run. Also build already. We can run `git diff --check -- User...` and maybe `arm-none-eabi-size`? Build report enough. Use one command with plan. Also maybe `git status --short` for build artifacts; not necessary.

We need produce final answer in Chinese, concise:
- 根因：SINGLE 命中后采集任务停止，波形来自冻结的 `s_view` 帧；编码器2改的是下一次采集的 ADC 采样率/时基；状态栏原来直接读 `s_st`，所以先变了，波形不可能变。HOLD 也有同样问题。
- 修复：
  1. 状态栏时间/div、采样率改为读当前显示帧 `s_view.sps`；没有帧才回退 `s_st`。
  2. 新增 `PEND` 提示：菜单里显示待生效值；状态栏保留冻结帧的时基并标 PEND；待生效时基被钳位时不显示 LIMIT（pending）。
  3. 菜单仍显示待生效值；按 KEY4 重新武装/下一次采集后，状态栏与新帧一起更新。
- 行为说明：SINGLE 已停采，改时基不会重采当前帧；要看到新时基波形，按 KEY4 重新武装并等触发。HOLD 同理。
- 改动文件:
  - `User/App/Src/App_Scope.c` `App_DisplaySps` + `App_DrawBars`
  - `User/View/Inc/ScopeView.h` `StatusBar_Info.setting_pending`
  - `User/View/Src/StatusBar.c` `STATUS_X_PEND` + draw PEND
- 验证：build 0 errors/0 warnings, 1.2 s; FLASH 73,272 B (6.99%), RAM 59,704 B (45.55%), CCMRAM 0; previous 73,084 -> +188 B. Not hardware verified; need user test.
- Maybe mention what to test:
  1. SINGLE capture, rotate encoder2 -> status bar time/div stays old, PEND appears, waveform stays frozen; menu shows new value.
  2. Press KEY4, wait trigger -> new frame at new timebase, PEND clears, status bar and waveform consistent.
  3. AUTO/NORMAL running -> after next frame, PEND clears.
  4. HOLD same.
- Ask them to test. But is this "fix" enough? We can say "如果期望的是停采后对旧波形做水平缩放，那是另一个功能；当前数据只有 320 点，不能凭空重采，强行拉伸会伪造时间轴." This anticipates. Maybe not overdo.
- Should we mention no hardware verification. Yes.

But before final, maybe we should run a static test to confirm `PEND` space; can inspect font width. `FONT_SMALL_WIDTH` likely 6; check `Font.h`. Could read; not necessary but verify 292+4*width <= 320. Let's check quickly. Use ops_grep or read. Also `Lcd_DrawString` clips? If width 6, fine. If 7, 320 exact. If 8, 324. Let's read Font.h. Use one tool. Also run `git diff --check`. Can do in one program with Promise.all; independent.
<!-- /reasoning -->

`run_code(call_00_Ka1fzOy5McFooqoalOGZ1972)` args: {"code":"// plan: verify small-font width fits PEND and check whitespace; then finalize\nconst [font, check] = await Promise.all([\n  tools.ops_grep({ pattern: \"FONT_SMALL_WIDTH\", outputMode: \"content\", glob: [\"User/**/*.h\"], limit: 10 }),\n  tools.ops_bash({ command: \"git diff --check -- User/App/Src/App_Scope.c User/View/Inc/ScopeView.h User/View/Src/StatusBar.c\", description: \"Check whitespace in fix\", timeoutMs: 30000 })\n]);\nconsole.log(\"-- font width --\");\nfor (const l of (font.data?.items || [])) console.log(`${l.path}:${l.line}: ${l.text}`);\nconsole.log(\"-- diff check --\");\nconsole.log((check.stdout?.text ?? \"\") || \"(clean)\");\nconsole.log(\"exit=\" + check.exitCode);\nreturn \"ok\";\n","description":"Verify PEND width and whitespace"}

### tool

`run_code(call_00_Ka1fzOy5McFooqoalOGZ1972)` → -- font width --
D:\基于STM32F407ZGT6的简易示波器\User\BSP\Inc\Font.h:43: #define FONT_SMALL_WIDTH    6U
D:\基于STM32F407ZGT6的简易示波器\User\BSP\Inc\Font.h:45: #define FONT_BIG_WIDTH      (FONT_SMALL_WIDTH  * 2U)
-- diff check --
(clean)
exit=0
ok

### assistant

_reasoning_: PEND fits 292+24=316. Good.

Now, do we need update docs? Let's think. The bug fix changes UI behavior (PEND). The user earlier asked docs sync; maybe they expect docs to stay current. But current request is bug. The docs may mention Time/div changes; not necessarily. Could update README/TROUBLESHOOTING with a note: "SINGLE/HOLD 停采后改时基只影响下一次采集，状态栏保留当前帧时基并显示 PEND." That would be useful. But no explicit request; adding doc changes increases diff. The user said "同步更新一下文档内容吧" before; they may appreciate. However, the docs sync task was completed earlier (per b14) before F2 bug fix. The new behavior should be documented if docs describe UI. We could update `TROUBLESHOOTING.md` with a short note. But the user didn't ask; and we need not. The final answer can clarify.

However, we must ensure no hardware verification claim. We built only.

Potential issue: The user said "参数栏显示的横轴单格时间长度" maybe they refer to the **menu** or **status bar**; our fix freezes status bar. If they used menu to change timebase while in SINGLE DONE: menu `mi.tdiv_us = k_tdiv_us[s_st.tdiv_idx]` changes; after closing menu, status bar old + PEND. That is consistent. If they expected waveform change, explanation.

Could there be a simpler fix expected: **on timebase change, restart acquisition even in SINGLE DONE**, so waveform updates. But we chose freeze. Should we maybe implement an explicit **"PEND" plus a hint** that rearm is needed? The badge still shows SINGLE DONE; PEND at far right. User may not know. Could show `PEND` and perhaps menu hint. Not necessary.

Maybe `PEND` text color amber; status bar `HOLD` amber; good.

Need consider status bar `PEND` being drawn at x=292; on 320x240, `Lcd_DrawString` may not clip and draw beyond 320? It won't; 316 max. Good.

Need consider `StatusBar_Draw` is called from `View_DrawFrame`? Search earlier grep failed; let's run a proper grep to ensure no other caller with uninitialized `setting_pending`. Build would not catch runtime. `ops_grep` output earlier printed header only because maybe grep pattern had no results? Actually `StatusBar_Info` likely only in ScopeView.h and App_Scope.c; StatusBar.c uses parameter type. Let's run.
<!-- /reasoning -->

`run_code(call_00_0TLNDOI3TNJT6FmUlQqq7718)` args: {"code":"// plan: find all StatusBar_Draw callers and StatusBar_Info declarations to confirm initialization safety\nconst [calls, decls] = await Promise.all([\n  tools.ops_grep({ pattern: \"StatusBar_Draw\\\\s*\\\\(\", outputMode: \"content\", glob: [\"User/**/*.c\"], limit: 20 }),\n  tools.ops_grep({ pattern: \"StatusBar_Info\", outputMode: \"content\", glob: [\"User/**/*.c\", \"User/**/*.h\"], limit: 30 })\n]);\nconsole.log(\"-- callers --\");\nfor (const l of (calls.data?.items || [])) console.log(`${l.path}:${l.line}: ${l.text}`);\nconsole.log(\"-- declarations --\");\nfor (const l of (decls.data?.items || [])) console.log(`${l.path}:${l.line}: ${l.text}`);\nreturn \"ok\";\n","description":"Find status bar callers"}

### tool

`run_code(call_00_0TLNDOI3TNJT6FmUlQqq7718)` → -- callers --
D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c:869:         StatusBar_Draw(&sb);
D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c:125: void StatusBar_Draw(const StatusBar_Info *info)
-- declarations --
D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c:840:     static StatusBar_Info s_sb_prev;   /* 上一次真正画到屏上的状态栏内容 */
D:\基于STM32F407ZGT6的简易示波器\User\App\Src\App_Scope.c:843:     StatusBar_Info sb;
D:\基于STM32F407ZGT6的简易示波器\User\View\Inc\ScopeView.h:95: } StatusBar_Info;
D:\基于STM32F407ZGT6的简易示波器\User\View\Inc\ScopeView.h:147: void StatusBar_Draw(const StatusBar_Info *info);
D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c:14:   * 本文件只画界面，不保存任何状态；状态由 App 层通过 StatusBar_Info 传入。
D:\基于STM32F407ZGT6的简易示波器\User\View\Src\StatusBar.c:125: void StatusBar_Draw(const StatusBar_Info *info)
ok

### assistant

_reasoning_: Safe.

Now, let's think if we should adjust `App_DrawBars` to use `s_view.sps` but status bar `sb.running` and `sb.rate_limited` from current. In SINGLE DONE, `running=0`, status shows HOLD; okay. In NORMAL WAIT with running=1, status shows RUN (green) even though waiting; existing. Badge shows NORMAL WAIT. Fine.

One more subtle issue: When `s_view.seq != 0` and `disp_sps` from old frame, `sb.setting_pending` compares old tdiv to `s_st.tdiv_us`. Suppose user changes timebase **while running**, and a new frame is acquired at old sps but not yet pulled; `s_st.tdiv_us` new; s_view old; pending true. UI shows PEND for a frame; next pull updates. Fine.
Suppose user changes timebase and then changes back before a new frame; pending false; status old matches. Good.
Suppose user changes timebase to a setting that changes `s_st.tdiv_us` but `s_view.sps` same effective (clamped); pending false; status unchanged; menu shows new requested but effective same. The user may see menu change but status not; but actual rate same, so no false. Could show PEND if requested differs from effective? The menu requested 20us, status 40us with LIMIT; that's existing. Fine.

Potential issue: `App_DisplaySps` returns `s_view.sps` even when `s_st.show_mode == FFT` and `s_view` old time-domain frame; but FFT `s_fft` computed from `s_view` at `s_view.sps`; okay.

Now, should we run a unit-like simulation of `App_DrawBars`? Not practical without hardware. We can calculate manually in final. Build suffices.

Need perhaps update `F2_TRIGGER_PLAN.md` because it says status bar maybe; but no.

Now, final answer should not claim bug fully fixed on hardware. We should say "代码已改并编译通过，硬件行为待你上板确认." The user reported a bug; likely wants a fix. We should be explicit that this fix **does not make the frozen waveform change**; it makes the display consistent and shows PEND. Is that acceptable? Maybe the user wanted waveform to change; we need explain why not and offer alternative. Could we instead ask before final? Let's reconsider expected response.

The user: "有个bug，在single模式下，捕获到信号后转动编码器2，参数栏显示的横轴单格时间长度确实变化了，但是波形区的波形并没有真的改变". They don't say "fix it". They might be reporting for diagnosis. A good response: identify root cause, explain that it's not a refresh bug but settings-vs-frame semantics, and propose fix. If we unilaterally change behavior to freeze status bar, they may say "that's not what I meant; I want waveform to zoom." Should we have asked? The coding agent should probably fix with a reasonable behavior. But because there are two valid interpretations, maybe we should state the chosen behavior and rationale, and offer alternative if they want. We already implemented. If they wanted zoom, they can respond; no harm? We changed code; reversible.

Could we implement both: freeze status bar **and** allow waveform horizontal zoom? No.

Maybe we should not have added PEND; but it's okay.

Let's examine the F2 plan and README to see how timebase semantics are described. In F2 plan, settings changes after capture? It may say "时基变化只在下一帧生效". If so, freeze is aligned. Search docs for "时基" and "SINGLE". Use grep; could provide rationale. But not necessary. However, if docs say "转动编码器2 立即改变时基", our UI now lags; but status bar displays frame timebase. Let's check.
<!-- /reasoning -->

`run_code(call_00_StEQzODdIXi78Nvn5yXi2923)` args: {"code":"// plan: check documentation wording for timebase changes after stop\nconst r = await tools.ops_grep({ pattern: \"时基|Time/div|Time/div|SINGLE\", outputMode: \"content\", glob: [\"*.md\"], limit: 60, caseInsensitive: true });\nfor (const l of (r.data?.items || [])) console.log(`${l.path}:${l.line}: ${l.text}`);\nreturn \"ok\";\n","description":"Check docs on timebase semantics"}

### tool

`run_code(call_00_StEQzODdIXi78Nvn5yXi2923)` → D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:17: | 编码器2 | PB6 / PB7 (TIM4_CH1/CH2) | 编码器模式，x4 计数 | 主界面调 Time/div，菜单里改选中行的值 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:43: | **KEY4** | 运行 / 停止；SINGLE 完成后重新武装 | 绿色 `RUN` ↔ 琥珀色 `HOLD`，停止时保留最后一帧波形。SINGLE 抓到一帧后会自动停采（角标 `SINGLE DONE`），再按一次 KEY4 清掉完成状态、重新武装 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:45: | **编码器2 旋转** | 调 **Time/div** | 同时改变实际采样率 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:50: > AUTO 模式**会自动改用信号中点重试，接上就能钉住；NORMAL / SINGLE 严格使用
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:69: ### Time/div 档位（12 档）
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:76: 采样率和 Time/div 的换算关系（每格 40 px，一列一个采样点）：
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:79: 采样率 = 40 / Time/div
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:82: | Time/div | 设定采样率 | 实际采样率 | 备注 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:97: > 采样率被钳位时，状态栏会显示 `LIMIT`，并且 Time/div 显示的是**实际值**而不是你选的档位值。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:104: - **横轴**：8 格 = 0 … 采样率/2，每格 = **采样率/16**；状态栏 Time/div 的位置会显示
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:124: > （1000 / 2500 = 0.4 格）；把 Time/div 调到 200 us（200 kSa/s）后每格变成 12.5 kHz，
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:137:   Time/div       1.00ms
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:157: | **编码器2 旋转** | 修改选中行的数值：V/div（当前通道）、Time/div、Trig mode、Trig src、Trig edge、Trig level、Trig pre、Holdoff；`Auto set` / `Cal` 行不改值 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:163: - 菜单里的 `Time/div` 修改后，退出菜单回到主界面即可看到新的采样率。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:165: - 改 `Trig mode` / `Trig pre` / `Holdoff` 会立即**重新武装**触发布局：清掉 SINGLE 的完成状态和旧 Holdoff，但**不改 RUN/HOLD**；如果当时是 HOLD，仍要按 KEY4 才开始采集。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:171: | `Trig mode` | AUTO / NORMAL / SINGLE | 触发策略，默认 AUTO；三者的区别见下表 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:184: | **SINGLE** | 发布一帧后立即停采（`SINGLE DONE`），等待 KEY4 重新武装 | **不发布新帧**，保持上一帧并继续等待（`SINGLE ARMED`） | 不会，严格使用菜单电平 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:186: > `SINGLE ARMED` 表示"已武装、还在等触发"，不是"已经抓到"；抓到后角标变成
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:187: > `SINGLE DONE`。改 `Trig mode` / `Trig pre` / `Holdoff` 会重新武装；HOLD 状态下
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:206:    慢时基下一帧本身就可能超过 Holdoff 值（1 kSa/s 时一帧约 640 ms），此时以帧周期为准。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:211:    NORMAL / SINGLE 不会改写电平，单极性信号需要先把 `Trig level` 调进幅度范围。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:212:    纯直流信号没有穿越点：AUTO 下显示自由滚动，NORMAL / SINGLE 下保持上一帧。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:228: NORMAL / SINGLE 未触发时不会发布新帧，屏幕上可能保留上一帧的标记，直到下一次发布或改设置；
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:229: 此时以角标 `NORMAL WAIT` / `SINGLE ARMED` 判断“正在等触发”，不要只看标记。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:237: | `TRIG OFF` | 灰 | `Trig edge = OFF`，自由采样；三种模式都不找触发点，SINGLE 也不会停 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:238: | `HOLD` | 琥珀 | 已停止（RUN/HOLD = HOLD），且不是 SINGLE 完成状态 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:244: | `SINGLE ARMED` | 琥珀 | SINGLE 已武装，正在等待触发 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:245: | `SINGLE DONE` | 绿 | SINGLE 已抓到一帧并停采，按 KEY4 重新武装 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:251:   NORMAL / SINGLE 未触发时**不发布新帧**，虚线保持上一帧的颜色，此时以角标
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:252:   `NORMAL WAIT` / `SINGLE ARMED` 为准，不要只看虚线颜色。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:260: 或者当前是 NORMAL / SINGLE 而电平还停在默认 `+0mV`（这两种模式不会自动电平）。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:264: > 三种模式在这个设置下都自由运行，SINGLE 也不会停。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:272: 把 **V/div 和 Time/div** 交给固件按当前波形各选一次（菜单第 9 行，`Auto set`）。触发源、边沿、触发模式、预触发和 Holdoff 都不动。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:275:    实际显示的通道；FFT 模式下只按当前通道算），用 **KEY1** 决定测量通道（Time/div 用它的周期）。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:277: 3. 菜单里的 V/div、Time/div 立刻更新（触发电平越界时会被夹回新档位的 ±5 格内）；
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:286: | Time/div | 取"屏幕至少能放下 2 个周期"的**最快**档（1-2-5 步进 ⇒ 实际落在 2~5 个周期）；测不到周期（直流 / 幅度 < 60 mV）时保持当前时基 |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:288: **为什么不止判断一次**：按下时用的是屏幕上已有的那一帧，可能正好处在新旧量程/时基的
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:289: "错误状态"里——量程太灵敏时波形被削顶，"峰峰值"会偏小；时基太慢时一帧装不下几个周期，
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:294:   信号很小（几十 mV）时会往 100 mV/div 调，但幅度低于 60 mV 时频率测不出来、Time/div 保持不动。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:297:   中点写回 `Trig level`（见上一节）；NORMAL / SINGLE 不会自动电平，需要手动把电平调进幅度范围。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:362: - **状态栏**：当前测量通道、两路各自的 V/div（CH1 色在左、CH2 色在右，两个值并列）、实际采样率、Time/div、**两路各自的量程字母**（`S` = 小量程插 MID、`W` = 大量程不插；CH1 色 / CH2 色各一个，跳线位置由用户手动对应）、运行状态、`LIMIT` 提示。**FFT 模式下** V/div 位置改成 `FFT`、Time/div 位置改成"频率/格"（采样率/16）。耦合方式由跳线甲决定，状态栏不显示。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:401: A：红虚线（本机因面板 R/B 顺序反了，实际偏青/偏蓝）= **最近发布的帧没找到触发点**。先看左上角角标，再依次检查：① `Trig level` 是否落在波形电压范围内；② `Trig edge` 是否选对（正弦波用 `RISE` 即可）；③ `Trig src` 是否选了有信号的那一路；④ 信号幅度是否太小（小于迟滞带 `触发通道的 V/div ÷ 20` 时无法稳定触发）；⑤ 当前是不是 NORMAL / SINGLE 而电平还停在默认 `+0mV`（这两种模式不会自动电平）。想快速恢复，先切到 AUTO 让它自动找中点，再切回 NORMAL 手动微调。AUTO 下红虚线会按自由滚动继续刷新，所以看起来还在抖；NORMAL / SINGLE 未触发时不发布新帧，红线可能停在上一帧的颜色，以角标为准。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:404: A：这是 **AUTO 模式**的自动电平。当前电平找不到触发点时，固件会自动取信号中点重试，成功后把实际使用的电平**写回** `Trig level`，所以菜单里的数值会跟着变。这个行为只在 AUTO 模式发生；NORMAL / SINGLE 不会改写电平，也永远不会“自己变”。之后想手动指定电平，直接调 `Trig level` 即可；AUTO 下新值找不到触发点时还会再介入一次。纯直流信号没有穿越点，不会锁定。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:406: **Q：SINGLE 模式按了 KEY4，怎么只更新一帧就不动了？**
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:407: A：这是 SINGLE 的正常行为：抓到第一帧后立即停采，角标 `SINGLE DONE`，RUN/HOLD 变成 HOLD，画面保留这一帧。再按一次 KEY4 会清掉完成状态、重新武装（`SINGLE ARMED`）。如果一直停在 `SINGLE ARMED` 不更新，说明还没等到触发：检查电平/边沿/触发源，或先切 AUTO 找到合适电平再切回来。`SINGLE DONE` 后按 KEY4 是重新武装；正在等待触发时按 KEY4 是停止，再按一次才重新开始。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:409: **Q：SINGLE 模式下 `Trig edge = OFF`，怎么一直刷新、也不停？**
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:410: A：这是有意设计：`Trig edge = OFF` 表示不做边沿触发，三种模式都按自由采样运行，SINGLE 也不会停采（角标 `TRIG OFF`）。想要“抓一帧就停”，必须选 `RISE` 或 `FALL` 并给出可触发的电平。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:416: A：不是。Holdoff 是“一次成功触发后强制封锁多久”，封锁期内不发布新帧，所以画面会停住一段时间；角标 `NORMAL HOLD` / `AUTO TRIG`（封锁期仍显示触发成功状态）。它以 1 ms 节拍计时，但只在帧边界检查：快速档最小约 20 ms（一帧），慢时基下一帧本身就可能比 Holdoff 长（1 kSa/s 约 640 ms/帧），此时实际间隔由帧周期决定，调大 Holdoff 也看不出额外变化。想确认差异，把 Time/div 调快、`Trig mode` 设 NORMAL，再比较 OFF 与 100 ms。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:421: **Q：按了 `Auto set`，V/div 和 Time/div 怎么变了两下才停？**
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:422: A：正常。第一次只用按下时屏幕上的那一帧；换档后固件还会拿随后 1~2 帧的新数据再判几遍——量程太灵敏时波形被削顶、"峰峰值"偏小，时基太慢时一帧装不下几个周期，多判几次才能收敛。稳定后数值就不再变。HOLD 状态下按 AUTO 只用最后一帧判断，想更准就先 RUN。`Auto set` 不会改 `Trig mode` / `Trig pre` / `Holdoff`，也不会改触发源和边沿。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:430: **Q：触发打开后，慢时基下按键/菜单变迟钝了？**
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:431: A：触发需要采 **640 点**（320 显示 + 320 触发窗口），慢时基下整帧耗时翻倍（1 kSa/s 时约 640 ms 一帧），而采集与刷屏是互斥的，界面要等这一帧采完。这是拿响应速度换波形稳定的正常现象；把 Time/div 调快即可恢复。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:434: A：先看角标。`AUTO FREE` = AUTO 本帧没触发，画面按自由滚动发布：每帧起始相位随机，增量刷新几乎每行都要重画，刷新率自然低——调 `Trig level` 让它落进波形幅度范围即可。`AUTO TRIG` / `NORMAL TRIG` = 已锁定：正常情况下相邻帧的波形只差 ADC 噪声，行指纹绝大多数命中，刷新率应恢复到正常水平；若仍明显卡顿，优先怀疑信号噪声大（噪声会把曲线抖到相邻行），或 V/div 放得过大让噪声占了好几行。NORMAL / SINGLE 等待触发时本来就不发布新帧，看起来“不刷新”是保持上一帧，不是掉帧。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:437: A：按 KEY4 切回 RUN。HOLD 状态下不采集，只保留最后一帧。若角标是 `SINGLE DONE`，说明是 SINGLE 已经抓到一帧后主动停采，按 KEY4 会重新武装；这不是故障。
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:454: | F2 触发状态机（AUTO / NORMAL / SINGLE、预触发、Holdoff） | `User/App/Src/App_Scope.c`（`App_TriggerPolicyStep()` / `App_TriggerRearm()` / `App_ToggleRun()`） |
D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md:456: | 自动设置（AUTO 选 V/div、Time/div） | `User/App/Src/App_Scope.c`（`App_AutoSetup()` / `App_AutoVdiv()` / `App_AutoTdiv()`） |
D:\基于STM32F407ZGT6的简易示波器\F2_TRIGGER_PLAN.md:23: 4. **明确的能力边界**：触发判定发生在整帧采完之后，因此单次触发的“冻结时刻”最多比真实触发点晚一帧；Holdoff 以 1 ms tick 计时、按帧粒度生效，最快档位下最小有效值约 20 ms，慢时基下可能被一帧时长（例如 1 kSa/s 时 640 ms）吞掉。若要求“采样点级 Holdoff”或“触发后立即停采”，需要第二阶段改用环形 DMA，见 §3.1 和 §13。
D:\基于STM32F407ZGT6的简易示波器\F2_TRIGGER_PLAN.md:33: - **模式**：AUTO / NORMAL / SINGLE 已实现；SINGLE 抓到一帧后 `running=0`、`single_done=1`，主界面 KEY4 重武装；
D:\基于STM32F407ZGT6的简易示波器\F2_TRIGGER_PLAN.md:34:   NORMAL 未命中不发布、保持上一帧；AUTO 保留自动电平与自由滚动；Edge=OFF 三模式自由运行且 SINGLE 不停。
D:\基于STM32F407ZGT6的简易示波器\F2_TRIGGER_PLAN.md:36: - **Holdoff**：0/20/50/100/200/500 ms，1 ms tick、帧级量化，最快档实际约 20 ms；慢时基会被帧长吞掉。
ok

### assistant

_reasoning_: Docs say `CONTROLS.md:163`: "菜单里的 Time/div 修改后，退出菜单回到主界面即可看到新的采样率." This is now false in SINGLE DONE/HOLD: status bar shows old frame sample rate and PEND until new frame. We should update docs because user earlier asked sync docs, and this change makes a doc statement wrong. The user's current request is bug; but maintaining docs is good. Should we update CONTROLS.md? We need be careful not to overdo. The statement is under menu behavior; it likely refers to running mode. But now if stopped, it won't show new rate. We should qualify. Also status bar description line 362 should mention PEND. This is directly affected. The user previously asked docs sync; likely expects docs accurate. Let's update `CONTROLS.md`:
- Line 163: "菜单里的 Time/div 修改后，退出菜单回到主界面即可看到新的采样率。" -> "菜单里的 Time/div 修改后，新值会在下一次采集生效；运行中下一帧到达后状态栏更新，HOLD / SINGLE DONE 时状态栏保持当前冻结帧的时基并显示 PEND，按 KEY4 重新武装并采集后才更新。"
- Line 362: add `PEND` description and explain status bar shows current frame timebase; pending setting in menu.
- Maybe add Q&A "SINGLE 停采后改 Time/div 波形不变?" with answer. This is exactly the bug; documenting behavior is valuable.
- F2 plan maybe update? It's a plan; could add note. But not necessary.
- README maybe not.
- TROUBLESHOOTING maybe add. Could add one Q in CONTROLS enough.

However, the user asked "有个bug" and likely expects fix, not docs. Updating docs is a plus. But each edit and build not needed; docs don't affect build. We can do after code. But we're at final? We need maybe do docs to keep consistency. Let's inspect CONTROLS.md around 155-170 and 355-365 to make precise edits. Use read.
<!-- /reasoning -->

`run_code(call_00_TY3ZCOooRODSUYHl1lGc3850)` args: {"code":"// plan: read the two documentation sections affected by displayed-vs-pending timebase\nconst r = await tools.ops_read_files({ files: [\n  { path: \"CONTROLS.md\", offset: 155, limit: 20 },\n  { path: \"CONTROLS.md\", offset: 355, limit: 14 }\n]});\nfor (const it of (r.data.items || [])) {\n  console.log(`\\n== ${it.path} ==`);\n  for (const l of (it.items || [])) console.log(`${l.line}: ${l.text}`);\n}\nreturn \"ok\";\n","description":"Read controls docs sections"}

### tool

`run_code(call_00_TY3ZCOooRODSUYHl1lGc3850)` → 
== D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md ==
155: | :--- | :--- |
156: | **编码器1 旋转** | 上下移动选中行（10 行循环；窗口随选中行滚动，一次显示 6 行） |
157: | **编码器2 旋转** | 修改选中行的数值：V/div（当前通道）、Time/div、Trig mode、Trig src、Trig edge、Trig level、Trig pre、Holdoff；`Auto set` / `Cal` 行不改值 |
158: | **KEY1** | **任何一行都有效**：切换当前通道（CH1 ↔ CH2），参数栏、触发源、编码器1 的 V/div、Cal 行都跟着走 |
159: | **KEY4** | 选中 `Auto set` 行时执行一次自动设置；选中 `Cal` 行时启动两点标定；其他行不响应 |
160: | **KEY2** | 退出菜单，回到主界面 |
161: 
162: - 菜单打开时，**KEY3 不响应**；KEY1 在每一行都有效，KEY4 只在 `Auto set` / `Cal` 行有定义。
163: - 菜单里的 `Time/div` 修改后，退出菜单回到主界面即可看到新的采样率。
164: - **V/div 按当前通道分别设置**：菜单 `V/div` 行改的是 KEY1 选中的那一路，行内同时显示两路值（`500m/2.0V`），方便对照；主界面编码器1 改的也是当前通道。两路各自有独立的前端量程与跳线对应关系。
165: - 改 `Trig mode` / `Trig pre` / `Holdoff` 会立即**重新武装**触发布局：清掉 SINGLE 的完成状态和旧 Holdoff，但**不改 RUN/HOLD**；如果当时是 HOLD，仍要按 KEY4 才开始采集。
166: 
167: ### 触发（TRIGGER）设置
168: 
169: | 菜单行 | 可选值 | 说明 |
170: | :--- | :--- | :--- |
171: | `Trig mode` | AUTO / NORMAL / SINGLE | 触发策略，默认 AUTO；三者的区别见下表 |
172: | `Trig src` | CH1 / CH2 | 用哪一路的波形去找触发点（默认 CH1） |
173: | `Trig edge` | OFF / RISE / FALL | 关闭 / 上升沿 / 下降沿（默认 RISE） |
174: | `Trig level` | ±5 格内，步进 = 触发通道的 V/div ÷ 10 | 触发电平，带符号显示（如 `+500mV`、`-1.20V`）；步进随 `Trig src` 那一路的 V/div 变化 |

== D:\基于STM32F407ZGT6的简易示波器\CONTROLS.md ==
355: │          中间十字为 0 V 基准轴                │
356: │                                              │
357: ├──────────────────────────────────────────────┤
358: │ F 1.00kHz  T 1.00ms  Vpp 3.30V  RMS 1.17V DC 1.65V │  参数栏 28 px
359: └──────────────────────────────────────────────┘
360: ```
361: 
362: - **状态栏**：当前测量通道、两路各自的 V/div（CH1 色在左、CH2 色在右，两个值并列）、实际采样率、Time/div、**两路各自的量程字母**（`S` = 小量程插 MID、`W` = 大量程不插；CH1 色 / CH2 色各一个，跳线位置由用户手动对应）、运行状态、`LIMIT` 提示。**FFT 模式下** V/div 位置改成 `FFT`、Time/div 位置改成"频率/格"（采样率/16）。耦合方式由跳线甲决定，状态栏不显示。
363: - **波形区**：8 × 10 网格；中间十字为 0 V 基准轴。
364:   **触发电平标记**是横贯波形区的一条 2 亮 2 灭虚线（左端带小方块）：
365:   **灰色 = 已锁定**、**红色 = 未触发**（自由滚动），触发关闭时不显示。
366:   KEY3 切到 FFT 时，波形区画的是当前通道的幅度谱（横轴 0 … 采样率/2、纵轴 0 … −60 dB），
367:   不再画时域波形，也不画触发电平线。
368: - **参数栏**：`F` 频率、`T` 周期、`Vpp` 峰峰值、`RMS` 有效值、`DC` 直流分量。测不到（如直流信号）显示 `---`。
ok

### assistant

_reasoning_: We should update docs. But wait: We already changed code; build passed. Docs edits don't require build. Should we also update `F2_TRIGGER_PLAN.md`? It might state status bar behavior in tests. Search for `状态栏` and `PEND`. But plan is design; not necessary. `CONTROLS.md` is user manual; must be accurate. Update two bullets and add Q&A maybe. The user didn't ask docs now, but it's good.

However, changing docs could be seen as scope creep; but they earlier asked docs sync and this fix changes documented behavior. We'll do minimal:
- Line 163: qualify.
- Line 362: add `PEND` and current-frame semantics.
- Add Q&A at end under Q&A? Search section around 400; add question near SINGLE Q&A. We can append after line 407 (SINGLE behavior). This is useful and directly answers bug. But adding a Q&A is optional; the status bar bullet may suffice. Maybe add:
```
**Q：SINGLE 抓到一帧后转 Time/div，状态栏不变、只出现 PEND？**
A：正常。SINGLE 已停采，波形是冻帧；新时基只对下一次采集生效。状态栏保留冻帧的时基/采样率并显示 PEND，菜单里显示待生效值；按 KEY4 重新武装并等触发后，新帧和状态栏一起更新。HOLD 同理。
```
Need ensure question location; around line 406-407. Good.

- Line 163: "菜单里的 Time/div 修改后，新值在下一次采集生效；运行中下一帧到达后状态栏更新，HOLD/SINGLE DONE 时状态栏保留冻帧时基并显示 PEND，按 KEY4 重新武装后更新。"
- Line 362: "...运行状态、`LIMIT` 提示、`PEND` 提示（待生效时基）。状态栏的采样率/Time/div 跟随当前显示帧，不是待生效设置；SINGLE/HOLD 停采后改 Time/div，旧帧保持原时基并显示 `PEND`，新值在下一帧生效。**FFT 模式**..." Need fit.
- Maybe `CONTROLS.md` top status bar ASCII doesn't show PEND; fine.

Do docs edit in one program with two edits (same file parallel unsafe; sequential). Use one edit for line 163, one for line 362, one for Q&A. They are independent textual; same file sequential. We can do sequential awaits. But the system nudge says batch independent; we can do Promise.all on different strings? Same file, avoid. One `tools.edit` with a larger old/new block spanning line 163 and line 362? They are far apart; can't in one. Could use `Promise.all` with three edits same file; risk conflicts/ReplaceFileW. Better sequential, but nudge may complain about single operation. We can do one program with three sequential edits; plan line says shape. The nudge is about round trips; a program with multiple sequential edits is fine though not parallel. It said "keep a dependent call as a second await"; same-file edits are dependent (avoid conflict), so sequential okay. But "spent a round trip on a single operation" only if one call. We'll do three awaits in one program. Need exact old strings.

Let's craft Q&A insertion. Need read around 400-410 to place. We saw line 406-407. Add after line 407:
old:
```
**Q：SINGLE 模式按了 KEY4，怎么只更新一帧就不动了？**
A：这是 SINGLE 的正常行为：抓到第一帧后立即停采，角标 `SINGLE DONE`，RUN/HOLD 变成 HOLD，画面保留这一帧。再按一次 KEY4 会清掉完成状态、重新武装（`SINGLE ARMED`）。如果一直停在 `SINGLE ARMED` 不更新，说明还没等到触发：检查电平/边沿/触发源，或先切 AUTO 找到合适电平再切回来。`SINGLE DONE` 后按 KEY4 是重新武装；正在等待触发时按 KEY4 是停止，再按一次才重新开始。
```
Append a new Q after it. Use exact text; could be long but okay.
New:
```
**Q：SINGLE 抓到一帧后转 Time/div，状态栏不变、只出现 PEND？**
A：正常。SINGLE 已停采，屏幕上是冻结帧；Time/div 的新值只对下一次采集生效。状态栏的采样率/Time/div 始终跟随当前显示帧，所以会保持旧值并显示 `PEND`；菜单里显示待生效值。按 KEY4 重新武装并等触发后，新帧到达时状态栏一起更新、`PEND` 消失。HOLD 状态下同理。
```
Good.

Docs edits with `tools.edit` no sandbox permission (danger full). Then no build needed. Should we run `git diff --check` after; yes maybe.

But wait: The user didn't explicitly ask docs; but previous docs sync objective completed. This bug fix changes UI; docs update is justified. Do it.

Before that, let's double-check our code fix's `PEND` field and status bar text fit; done.

One concern: `App_DrawBars` uses `disp_sps` from `s_view.sps`, but `s_view.sps` is only updated when **new frame is pulled**. In SINGLE DONE, the last frame is in `s_view`; good. In HOLD immediately after pressing KEY4 to stop during capture, `s_view` old; good. In AUTO/NORMAL running, if a new frame is published but not pulled, status bar may show PEND although new frame is in s_frame; one UI cycle later. Fine.
One concern: If `s_view.seq != 0` but `s_view.sps` is 0 due old initialization? Initial seq 0. No.
One concern: `s_view.sps` could be 0 if `App_PublishFrame` called with sps 0? App_Timebase clamps min 1000; no.
One concern: `APP_SPS_NUM / disp_sps` may not equal `s_st.tdiv_us` exactly for clamped rates; it computes effective. Good.

Could use `s_view.sps` in `StatusBar` but `sb.rate_limited` hidden during pending; okay.

Now docs.
<!-- /reasoning -->

`run_code(call_00_tIvAUkLdK7jxkmRccSBP7470)` args: {"code":"// plan: update CONTROLS menu note, status-bar description, and add SINGLE pending-timebase Q&A\nconst e1 = await tools.edit({\n  file_path: \"CONTROLS.md\",\n  old_string: \"- 菜单里的 `Time/div` 修改后，退出菜单回到主界面即可看到新的采样率。\",\n  new_string: \"- 菜单里的 `Time/div` 修改后，新值在**下一次采集**生效：运行中下一帧到达后状态栏更新；HOLD / SINGLE DONE 时状态栏保留冻结帧的时基并显示 `PEND`，按 KEY4 重新武装并采到新帧后才更新。\"\n});\nconsole.log(\"menu note updated\");\nconst e2 = await tools.edit({\n  file_path: \"CONTROLS.md\",\n  old_string: \"- **状态栏**：当前测量通道、两路各自的 V/div（CH1 色在左、CH2 色在右，两个值并列）、实际采样率、Time/div、**两路各自的量程字母**（`S` = 小量程插 MID、`W` = 大量程不插；CH1 色 / CH2 色各一个，跳线位置由用户手动对应）、运行状态、`LIMIT` 提示。**FFT 模式下** V/div 位置改成 `FFT`、Time/div 位置改成\\\"频率/格\\\"（采样率/16）。耦合方式由跳线甲决定，状态栏不显示。\",\n  new_string: \"- **状态栏**：当前测量通道、两路各自的 V/div（CH1 色在左、CH2 色在右，两个值并列）、实际采样率、Time/div、**两路各自的量程字母**（`S` = 小量程插 MID、`W` = 大量程不插；CH1 色 / CH2 色各一个，跳线位置由用户手动对应）、运行状态、`LIMIT` 提示、`PEND` 提示（有新时基待生效）。状态栏的采样率/Time/div 跟随**当前显示帧**，不是待生效设置；SINGLE/HOLD 停采后改 Time/div，旧帧保持原时基并显示 `PEND`，新值在下一帧生效。**FFT 模式下** V/div 位置改成 `FFT`、Time/div 位置改成\\\"频率/格\\\"（采样率/16）。耦合方式由跳线甲决定，状态栏不显示。\"\n});\nconsole.log(\"status bar note updated\");\nconst e3 = await tools.edit({\n  file_path: \"CONTROLS.md\",\n  old_string: \"**Q：SINGLE 模式按了 KEY4，怎么只更新一帧就不动了？**\\nA：这是 SINGLE 的正常行为：抓到第一帧后立即停采，角标 `SINGLE DONE`，RUN/HOLD 变成 HOLD，画面保留这一帧。再按一次 KEY4 会清掉完成状态、重新武装（`SINGLE ARMED`）。如果一直停在 `SINGLE ARMED` 不更新，说明还没等到触发：检查电平/边沿/触发源，或先切 AUTO 找到合适电平再切回来。`SINGLE DONE` 后按 KEY4 是重新武装；正在等待触发时按 KEY4 是停止，再按一次才重新开始。\",\n  new_string: \"**Q：SINGLE 模式按了 KEY4，怎么只更新一帧就不动了？**\\nA：这是 SINGLE 的正常行为：抓到第一帧后立即停采，角标 `SINGLE DONE`，RUN/HOLD 变成 HOLD，画面保留这一帧。再按一次 KEY4 会清掉完成状态、重新武装（`SINGLE ARMED`）。如果一直停在 `SINGLE ARMED` 不更新，说明还没等到触发：检查电平/边沿/触发源，或先切 AUTO 找到合适电平再切回来。`SINGLE DONE` 后按 KEY4 是重新武装；正在等待触发时按 KEY4 是停止，再按一次才重新开始。\\n\\n**Q：SINGLE 抓到一帧后转 Time/div，状态栏不变、只出现 `PEND`？**\\nA：正常。SINGLE 已停采，屏幕上是冻结帧；Time/div 的新值只对下一次采集生效。状态栏的采样率/Time/div 始终跟随当前显示帧，所以会保持旧值并显示 `PEND`；菜单里显示待生效值。按 KEY4 重新武装并等触发后，新帧到达时状态栏一起更新、`PEND` 消失。HOLD 状态下同理。\"\n});\nconsole.log(\"Q&A added\");\nreturn \"ok\";\n","description":"Document pending timebase behavior"}

### tool

`run_code(call_00_tIvAUkLdK7jxkmRccSBP7470)` → menu note updated
status bar note updated
Q&A added
ok

### assistant

_reasoning_: Now verify docs diff/check. Also maybe update README? Not necessary.

Need perhaps update `F2_TRIGGER_PLAN.md`? It may say "状态栏" in test; not needed. But `CONTROLS.md` is enough.

Now, do we need build again? Docs only no. Code build already passed. But docs edits don't affect. We might run `git diff --check` for docs and code; and maybe `git diff --stat` to report. Also perhaps `git status` to see only intended. Use one command.
<!-- /reasoning -->

`run_code(call_00_6Bx0Bl5MpEv3OIPyxXlW2723)` args: {"code":"// plan: verify docs edits and final whitespace/status after code and documentation changes\nconst r = await tools.ops_bash({\n  command: \"git diff --check -- User/App/Src/App_Scope.c User/View/Inc/ScopeView.h User/View/Src/StatusBar.c CONTROLS.md; printf '\\\\n--- stat ---\\\\n'; git diff --stat -- User/App/Src/App_Scope.c User/View/Inc/ScopeView.h User/View/Src/StatusBar.c CONTROLS.md; printf '\\\\n--- status ---\\\\n'; git status --short -- User/App/Src/App_Scope.c User/View/Inc/ScopeView.h User/View/Src/StatusBar.c CONTROLS.md\",\n  description: \"Final diff check and status\",\n  timeoutMs: 30000\n});\nconsole.log(r.stdout?.text ?? \"\");\nif (r.stderr?.text) console.log(\"STDERR:\\n\" + r.stderr.text);\nconsole.log(\"exit=\" + r.exitCode);\nreturn \"ok\";\n","description":"Final diff check"}

### tool

`run_code(call_00_6Bx0Bl5MpEv3OIPyxXlW2723)` → 
--- stat ---
 CONTROLS.md               | 162 ++++++++++---
 User/App/Src/App_Scope.c  | 569 +++++++++++++++++++++++++++++++++++++++++-----
 User/View/Inc/ScopeView.h |  13 ++
 User/View/Src/StatusBar.c |   8 +
 4 files changed, 662 insertions(+), 90 deletions(-)

--- status ---
 M CONTROLS.md
 M User/App/Src/App_Scope.c
 M User/View/Inc/ScopeView.h
 M User/View/Src/StatusBar.c

exit=0
ok

### assistant

_reasoning_: CONTROLS.md diff 162 lines because previous compression? Wait we edited 3 lines but diff shows 162 lines changed due CRLF? The docs may have line endings changed by edit? Hmm. `git diff --stat` 162 lines; our edits should be ~3 insertions. Why 162? The edit tool may normalize CRLF to LF for whole file, causing every line changed. This is a concern. Let's inspect diff of CONTROLS.md. It might show every line due CRLF. We shouldn't leave huge line-ending change. Need check. Use `git diff --numstat` and `git diff -- CONTROLS.md | head`. If whole file line endings changed, we should restore CRLF or accept? The project files may use CRLF; edit tool maybe converted. Earlier edits to C files could also but diff stat only 569 lines (F2 changes); C files likely CRLF? `edit` might preserve. CONTROLS.md 162 lines changed indicates line ending conversion. We need fix to avoid noise. Options:
- Use `git diff --ignore-space-at-eol`? But actual file may have LF; we want preserve CRLF.
- Check file type/line endings. Use `file` or `git diff --word-diff`. Let's inspect first lines of diff.
<!-- /reasoning -->

`run_code(call_00_foA5835dfEzZXlrh6Qge3913)` args: {"code":"// plan: inspect CONTROLS.md diff to see whether line endings caused the large stat\nconst r = await tools.ops_bash({\n  command: \"git diff --numstat -- CONTROLS.md; printf '\\\\n--- first diff ---\\\\n'; git diff -- CONTROLS.md | sed -n '1,80p'; printf '\\\\n--- file bytes ---\\\\n'; file CONTROLS.md\",\n  description: \"Inspect docs diff and line endings\",\n  timeoutMs: 30000\n});\nconsole.log(r.stdout?.text ?? \"\");\nconsole.log(\"exit=\" + r.exitCode);\nreturn \"ok\";\n","description":"Inspect docs line endings"}

### tool

`run_code(call_00_foA5835dfEzZXlrh6Qge3913)` → 125	37	CONTROLS.md

--- first diff ---
diff --git a/CONTROLS.md b/CONTROLS.md
index 8667f32..45ca1c3 100644
--- a/CONTROLS.md
+++ b/CONTROLS.md
@@ -40,14 +40,16 @@
 | **KEY1** | 切换当前通道 | 参数栏（F / T / Vpp / RMS / DC）测 CH1 还是 CH2，**同时把触发源切到同一路**（选中的那一路才会被“钉住”），编码器1 也改成调这一路的 V/div |
 | **KEY2** | 进入设置菜单 | 见下一节 |
 | **KEY3** | 切换显示模式 | 双通道 → 只看 CH1 → 只看 CH2 → **FFT 频谱** → 循环（频谱看的是“当前通道”，即 KEY1 选中的那一路） |
-| **KEY4** | 运行 / 停止 | 绿色 `RUN` ↔ 琥珀色 `HOLD`，停止时保留最后一帧波形 |
+| **KEY4** | 运行 / 停止；SINGLE 完成后重新武装 | 绿色 `RUN` ↔ 琥珀色 `HOLD`，停止时保留最后一帧波形。SINGLE 抓到一帧后会自动停采（角标 `SINGLE DONE`），再按一次 KEY4 清掉完成状态、重新武装 |
 | **编码器1 旋转** | 调**当前通道的 V/div** | 两路各自独立：状态栏同时显示两个值（CH1 色 / CH2 色）；哪一路跨过 1.00 V/div 与 2.00 V/div，就切换哪一路的前端量程 |
 | **编码器2 旋转** | 调 **Time/div** | 同时改变实际采样率 |
 
-> 上电默认 **上升沿触发**（`Trig src = CH1`、`Trig level = 0 mV`），所以 KEY4 跑起来
-> 波形通常已经是稳的。即使电平不在波形幅度范围内（比如单极性 PWM），固件的
-> **AUTO 电平**也会自动改用信号中点重试，接上就能钉住。想关闭触发、换触发源或
-> 手动指定电平，见第 4 节的触发设置。
+> 上电默认 **AUTO 模式、上升沿触发**（`Trig src = CH1`、`Trig level = 0 mV`、
+> `Trig pre = 50%`、`Holdoff = OFF`），所以 KEY4 跑起来
+> 波形通常已经是稳的。即使电平不在波形幅度范围内（比如单极性 PWM），**只有
+> AUTO 模式**会自动改用信号中点重试，接上就能钉住；NORMAL / SINGLE 严格使用
+> 菜单里的电平，不会自动改写。想切换模式、关闭触发、换触发源或手动指定电平，
+> 见第 4 节的触发设置。
 
 ### V/div 档位（7 档，与前端跳线联动）
 
@@ -126,15 +128,24 @@
 
 ## 4. 设置菜单（MENU）操作
 
-按 **KEY2** 进入，波形区中央弹出 `SETTINGS` 窗口，共 7 行：
+按 **KEY2** 进入，波形区中央弹出 `SETTINGS` 窗口。菜单共 **10 行**，一次只显示 **6 行**；
+选中行移出窗口时整页滚动，标题右侧显示当前页（如 `1-6/10`）：
 
 ```
-SETTINGS
+SETTINGS                          1-6/10
   V/div C1       500m/2.0V  ← 红底 = 当前选中行（C1 = 当前通道，斜杠后是 CH2）
   Time/div       1.00ms
+  Trig mode      AUTO
   Trig src       CH1
   Trig edge      RISE
   Trig level     +0mV
+KEY2: back   ROT: change
+
+SETTINGS                          5-10/10   ← 选中 Cal 行时
+  Trig edge      RISE
+  Trig level     +0mV
+  Trig pre       50%
+  Holdoff        OFF
   Auto set       KEY4
   Cal            CH1
 KEY2: back   ROT: change
@@ -142,23 +153,39 @@ KEY2: back   ROT: change
 
 | 操作 | 功能 |
 | :--- | :--- |
-| **编码器1 旋转** | 上下移动选中行（七行循环） |
-| **编码器2 旋转** | 修改选中行的数值（V/div 改当前通道、Time/div、触发源、边沿或电平；`Auto set` / `Cal` 行不改值） |
+| **编码器1 旋转** | 上下移动选中行（10 行循环；窗口随选中行滚动，一次显示 6 行） |
+| **编码器2 旋转** | 修改选中行的数值：V/div（当前通道）、Time/div、Trig mode、Trig src、Trig edge、Trig level、Trig pre、Holdoff；`Auto set` / `Cal` 行不改值 |
 | **KEY1** | **任何一行都有效**：切换当前通道（CH1 ↔ CH2），参数栏、触发源、编码器1 的 V/div、Cal 行都跟着走 |
-| **KEY4** | 选中 `Auto set` 行时执行一次自动设置；选中 `Cal` 行时启动两点标定 |
+| **KEY4** | 选中 `Auto set` 行时执行一次自动设置；选中 `Cal` 行时启动两点标定；其他行不响应 |
 | **KEY2** | 退出菜单，回到主界面 |
 
 - 菜单打开时，**KEY3 不响应**；KEY1 在每一行都有效，KEY4 只在 `Auto set` / `Cal` 行有定义。
-- 菜单里的 `Time/div` 修改后，退出菜单回到主界面即可看到新的采样率。
+- 菜单里的 `Time/div` 修改后，新值在**下一次采集**生效：运行中下一帧到达后状态栏更新；HOLD / SINGLE DONE 时状态栏保留冻结帧的时基并显示 `PEND`，按 KEY4 重新武装并采到新帧后才更新。
 - **V/div 按当前通道分别设置**：菜单 `V/div` 行改的是 KEY1 选中的那一路，行内同时显示两路值（`500m/2.0V`），方便对照；主界面编码器1 改的也是当前通道。两路各自有独立的前端量程与跳线对应关系。
+- 改 `Trig mode` / `Trig pre` / `Holdoff` 会立即**重新武装**触发布局：清掉 SINGLE 的完成状态和旧 Holdoff，但**不改 RUN/HOLD**；如果当时是 HOLD，仍要按 KEY4 才开始采集。
 
 ### 触发（TRIGGER）设置
 
 | 菜单行 | 可选值 | 说明 |
 | :--- | :--- | :--- |
+| `Trig mode` | AUTO / NORMAL / SINGLE | 触发策略，默认 AUTO；三者的区别见下表 |
 | `Trig src` | CH1 / CH2 | 用哪一路的波形去找触发点（默认 CH1） |
 | `Trig edge` | OFF / RISE / FALL | 关闭 / 上升沿 / 下降沿（默认 RISE） |
 | `Trig level` | ±5 格内，步进 = 触发通道的 V/div ÷ 10 | 触发电平，带符号显示（如 `+500mV`、`-1.20V`）；步进随 `Trig src` 那一路的 V/div 变化 |

--- file bytes ---
CONTROLS.md: Unicode text, UTF-8 text

exit=0
ok

### user

Your last program spent a round trip on a single operation.
Put independent operations in one program under `Promise.all`; keep a dependent call as a second `await` in the same program.
This is read from the program text alone: a loop or map counts as one dispatch site, so state the intended shape in the plan line.


### assistant

_reasoning_: CONTROLS.md diff is not line-ending noise; it's prior F2 doc changes already present in working tree, not our 3 edits. Right, earlier docs sync changes were uncommitted? The diff includes F2 doc updates from previous task; fine. CONTROLS.md was modified before. Our added docs are part of that. No issue.

But note `git diff` shows CONTROLS.md changes include F2 features; good. The docs sync was indeed not committed. Fine.

Now, need consider if `CONTROLS.md` line 407 Q&A insertion is in diff; likely. Good.

Do we need build again after docs? No.

Need perhaps verify `PEND` doesn't overlap `LIMIT` if both; our code hides `rate_limited` while pending. If not pending, PEND false, so never both. Thus no overlap. Good design. But is hiding LIMIT while pending correct? We set `sb.rate_limited = pending ? 0 : s_st.rate_limited`. So only one of LIMIT/PEND. This avoids overlap and false indicator. But if old frame was limited and pending new (not limited), LIMIT hidden; PEND shows. Fine. If old frame not limited and pending limited, LIMIT hidden; PEND shows, but user won't know pending is limited until new frame then LIMIT. Acceptable.
- If no pending but old frame limited, LIMIT shows from s_st; s_st.rate_limited should match frame if no timebase change; yes.
- If timebase changed but effective same (pending false), s_st.rate_limited may be true; status old frame also likely same effective; fine.

Potential issue: `sb.setting_pending` uses `s_view.seq` and `disp_sps`; if s_view.seq != 0 but `disp_sps` is `s_st.sps` because `s_view.sps==0`, pending could compare s_st tdiv to itself false. Fine.
- `PEND` only appears when timebase effective differs. If user changes V/div, `App_HandleMain` redraw; `setting_pending` false; status bar vdiv changes immediately (not timebase). Waveform vertical scale changes immediately because WaveView uses vdiv; this is correct. In HOLD, vertical vdiv change affects waveform immediately; timebase not. The asymmetry remains but is physically correct: vdiv is display scaling of stored mV; timebase requires new samples. Good.

Now, is there a chance `App_Timebase` calls `ADC_Drv_SetSampleRate` while stopped and changes TIM2; when user presses KEY4, `App_Capture` starts with `s_st.sps`; okay. But if `App_Timebase` changed sample rate while `s_bus_lock` not held, and ADC idle; fine. If user changes encoder2 while running, `App_Timebase` writes TIM2 ARR while a capture may be in progress; this is a pre-existing race and could cause frame mismatch. Our fix doesn't address. Could be relevant: In AUTO running, rotating timebase may change hardware mid-frame; `App_Capture` snapshot sps old, but hardware new. The discard check does not include `sps`; it will publish a frame measured with `sps` old while samples maybe at new rate. This is a real bug but separate. The user's bug is in SINGLE after capture, no capture. Should we fix? Maybe not; but we could add `sps` to discard condition to avoid publishing mixed frame. F2 plan mentioned "帧内模式/预触发变化则丢弃", not timebase; but timebase change is similar. However, if we add `(sps != s_st.sps)` to discard, then when user rotates timebase while running, the current frame is discarded; next frame uses new setting. That is correct. It may increase latency one frame; fine. Should we do it? It strengthens correctness and relates to timebase. But more changes and build; not needed for reported bug. Yet a reviewer might notice `App_DisplaySps` and timebase semantics; no.
- Also `App_Capture` calls `ADC_Drv_CaptureStart` which uses current hardware sample rate; `sps` argument only for timeout `App_CaptureTimeoutMs(sps)`. If timebase changes during capture, timeout may be wrong. Discard doesn't prevent DMA from running at new rate. Not fixable easily without locking settings. Avoid.

Potential issue: `App_Timebase` changes `s_st.sps` and `s_st.tdiv_us` immediately; status bar now uses s_view, so during running the status bar lags one frame; but `PEND` shows. The user might see PEND briefly every time they rotate encoder2 in AUTO; since a new frame arrives quickly (20 ms), it may flicker. Is that acceptable? Maybe. But PEND at far right might flash. Could set `setting_pending` only when `running==0` or `acq_phase` DONE/HOLD, to avoid flicker during running. But then during NORMAL WAIT (running=1, no frames), pending would not show; status bar old and no indication. Hmm. The user bug is in SINGLE (running=0) and HOLD; we could restrict PEND to `s_st.running==0` to avoid flicker. But NORMAL WAIT also needs it; running=1 but waiting. PEND is useful there. Flicker in AUTO is 1 frame (20ms) and likely invisible; not a concern.
- In slow timebase (1 kSa/s), frame 640 ms; PEND shows for up to 640 ms while running; okay.

Potential issue: `App_DrawBars` status bar `sb.tdiv_us` uses `APP_SPS_NUM / disp_sps`; if FFT mode and `disp_sps` old, correct. If `s_view.sps` is actual sample rate but `s_st.tdiv_us` old? display uses s_view; good.
- `sb.sample_rate` old; `StatusBar` `LIMIT` now hidden during pending; okay.

Now, final answer should mention docs updated too:
- `CONTROLS.md` updated: menu Time/div note, status bar PEND, Q&A.
- Code files.
- Build results.
- Behavior and test steps.
- No hardware verification.

But before final, maybe we should run `stm32_doctor`? Not necessary; build. Hardware not connected. We can say "未上板验证（当前探针不可用）" if known from earlier; but no need to mention probe unless asked. We know doctor flash=false. Could state "只做了编译验证，未上板". Good.

Let's consider whether the fix should be different: Maybe instead of freezing status bar, we should allow the parameter bar to change but **force a new capture**; but we've decided. The final answer should be transparent: "这次不是让冻帧波形跟着缩放，而是让显示与数据源一致；SINGLE 停采后改时基只对下一次采集生效." If user wanted zoom, they'll say. We can offer "如果你希望停采后对旧波形做水平缩放，需要另做显示重采样，本次没做." Maybe add one sentence.

Need ensure final answer in Chinese, concise but enough. Structure:
1. 根因
2. 修复内容
3. 修改文件
4. 验证
5. 上板怎么测/预期
6. 注意（不是波形缩放）

Let's draft:

"根因已确认：SINGLE 命中后 `running=0`、`single_done=1`，AcqStep 不再采集；屏幕波形是 `s_view` 里最后一帧 320 点。编码器2 改的是 `s_st.tdiv_idx → App_Timebase()`，只是下一次采集的 ADC 采样率；旧帧没有对应时基信息，WaveView 只按采样点序号画，所以波形不可能变。状态栏原来又直接读 `s_st.tdiv_us/sps`，于是先变了。"

"修复：状态栏的时间/div、采样率改成跟当前显示帧 `s_view.sps` 走；没有帧才回退 `s_st`。菜单仍显示待生效值；若待生效时基与当前帧不同，状态栏显示 `PEND`（待生效），并且此时不再显示可能属于新设置的 `LIMIT`。这样 SINGLE/HOLD 冻帧时不会再出现‘参数栏变了、波形没变’；按 KEY4 重新武装，新帧到达后状态栏和波形一起更新，PEND 消失。"

"改动文件:
- User/App/Src/App_Scope.c: App_DisplaySps, App_DrawBars
- User/View/Inc/ScopeView.h: StatusBar_Info.setting_pending
- User/View/Src/StatusBar.c: STATUS_X_PEND, draw PEND
- CONTROLS.md: menu note, status bar PEND, Q&A"

"验证：stm32_build Debug 1.2s, 0 errors/0 warnings; FLASH 73,272 B (6.99%), RAM 59,704 B (45.55%), CCMRAM 0; +188 B FLASH vs prior 73,084. 未上板。"

"上板预期：
1. SINGLE 捕获后转编码器2：状态栏时间/div 与采样率保持冻帧值，右侧出现 PEND；波形不动；菜单显示新值。
2. KEY4 重新武装并触发：新帧使用新时基，状态栏更新，PEND 消失。
3. AUTO/NORMAL 运行中：最多一帧后更新；NORMAL 等触发时 PEND 保持到新帧。
4. HOLD 同样。"

"说明：这不是对已冻结的 320 点做横向拉伸/缩放；单次已停采，旧帧没有新时基的数据，强行缩放会伪造时间轴。如果你想要的是‘停采后水平缩放旧波形’，那需要另做显示重采样，我可以再评估."

This is good. But perhaps the user expected just a fix and not a long explanation; desired oververbosity 5. Keep it moderately detailed. Use file links with full paths? The instructions require markdown links for file mentions. The working directory has Chinese path; link target relative? We should link files with relative paths: [App_Scope.c](User/App/Src/App_Scope.c) maybe. Instructions: "Outside commands... link every mention of an existing file, including repeats and tables, to its full path relative to the working directory or absolute; append #L24..." So use `[App_Scope.c](User/App/Src/App_Scope.c)` etc. For line refs, `[App_Scope.c:826](User/App/Src/App_Scope.c#L826)`? The instruction says append `#L24` or `#L24-L30` to target for known lines. We can use `[App_Scope.c](User/App/Src/App_Scope.c)` no line; okay. Better include line numbers for key functions:
- `App_DisplaySps` now at line 829; `App_DrawBars` 838.
- `ScopeView.h` field line 93.
- `StatusBar.c` define line 30, draw lines 211-216.
- `CONTROLS.md` lines 163, 362, Q&A ~409.
Use links with line anchors. But line numbers may shift; we just read. Fine.
- Build report path not necessary.

Need mention code build before docs; docs don't affect.

Before final, check if any background jobs running; none. No need.

Wait: We must consider the user didn't explicitly ask to modify docs; adding docs changes is okay but we should mention. Fine.

One more thing: The final answer should not claim "修复完成" if hardware unverified. Say "代码已改完并编译通过，待上板确认." Good.

Let's ensure no final claim that the waveform will "change"; we explicitly say it won't in SINGLE DONE, which is the point. But the user reported a bug; is this a "fix"? It fixes inconsistency. We should frame:
"修复的是‘显示不一致’，不是让旧帧重采。"
Maybe the user will be disappointed; but honesty.

Could we instead make waveform change by **switching to a new acquisition** when timebase changes in SINGLE DONE? Let's revisit one last time. If user expects to see waveform at new timebase, our answer says "press KEY4"; they might accept. If they wanted immediate, they can ask. We won't over-engineer.

Potential alternative: We could add an explicit **"PEND"** indicator and perhaps change badge from `SINGLE DONE` to `SINGLE DONE` still; okay.

Need maybe mention "HOLD 下同样修复". Yes.

Let's final in Chinese with moderate detail.
<!-- /reasoning -->

根因已确认：**这是“待生效时基”和“冻结帧”被混在一起导致的显示错误，与波形刷新无关。**

SINGLE 命中后 `running=0`、`single_done=1`，采集任务停止；屏幕上的波形来自 `s_view` 里最后一帧 320 点。编码器2 修改的是 `s_st.tdiv_idx`，`App_Timebase()` 只改变下一次采集的 ADC 采样率，旧帧没有对应的新时基数据，`WaveView` 只按采样点序号画，所以波形不可能跟着变。状态栏原来直接读 `s_st.tdiv_us/sps`，因此参数栏先变了。

## 修复内容

- 状态栏的 Time/div、采样率改为跟随**当前显示帧** `s_view.sps`；没有帧时才回退到 `s_st`。
- 菜单仍显示待生效值；当待生效时基与当前帧不同时，状态栏显示 `PEND`。
- 有待生效时基时不再显示可能属于新设置的 `LIMIT`，避免两个提示混在一起。
- 按 KEY4 重新武装并采到新帧后，状态栏和波形一起更新，`PEND` 消失。
- HOLD 状态下同样生效。

修改文件：

- [App_Scope.c](User/App/Src/App_Scope.c)：新增 `App_DisplaySps()`，`App_DrawBars()` 使用显示帧时基并设置 `PEND`
- [ScopeView.h](User/View/Inc/ScopeView.h)：`StatusBar_Info` 增加 `setting_pending`
- [StatusBar.c](User/View/Src/StatusBar.c)：新增 `STATUS_X_PEND` 和 `PEND` 绘制
- [CONTROLS.md](CONTROLS.md)：补充菜单 Time/div 生效时机、状态栏 `PEND` 说明和 SINGLE 相关问答

## 验证

- 编译：成功，**0 错误、0 警告**，耗时 1.2 s
- FLASH：**73,272 B / 1 MB（6.99%）**，比修复前 73,084 B 增加 188 B
- RAM：**59,704 B / 128 KB（45.55%）**，CCMRAM 0
- 尚未上板验证

## 上板预期

1. SINGLE 捕获后转编码器2：状态栏 Time/div 和采样率保持冻帧值，右侧出现 `PEND`；波形保持不动；菜单里显示新值。
2. 按 KEY4 重新武装并触发：新帧按新时基采集，状态栏更新，`PEND` 消失。
3. AUTO/NORMAL 运行中：最多一帧后状态栏更新；NORMAL 等触发时 `PEND` 会保持到新帧到达。
4. HOLD 状态同理。

注意：这次修复的是“显示与数据源不一致”，**没有对已冻结的 320 点做横向拉伸**。SINGLE 已停采，旧帧没有新时基的数据，强行缩放会伪造时间轴；如果你希望实现“停采后水平缩放旧波形”，那需要另做显示重采样。

## Compressed block summaries

### Block b1 — F2 实施起点与已完成代码改动

tier 1 · ~162140 tokens compressed · 2026-12-03 12:46:31 UTC
messages m00886–m01042 · original 539358 chars · summary 4548 chars · active

_summary already shown in the conversation view above_

### Block b6 — F2 交付与 ARMED 解释

tier 1 · ~59632 tokens compressed · 2026-12-03 13:17:38 UTC
messages m01094–m01101 · original 202190 chars · summary 1225 chars · active

_summary already shown in the conversation view above_

### Block b8 — 文档同步任务起点

tier 1 · ~14755 tokens compressed · 2026-12-03 13:24:00 UTC
messages m01102–m01138 · original 35883 chars · summary 761 chars · active

_summary already shown in the conversation view above_

### Block b15 — F2 功能解释（已交付）

tier 1 · ~56353 tokens compressed · 2026-12-03 13:50:52 UTC
messages m01372–m01386 · original 155762 chars · summary 1149 chars · active

_summary already shown in the conversation view above_

### Block b16 — SINGLE 下改时基波形不更新的 bug 诊断

tier 1 · ~5511 tokens compressed · 2026-12-03 13:50:52 UTC
messages m01388–m01397 · original 20027 chars · summary 1500 chars · active

_summary already shown in the conversation view above_
