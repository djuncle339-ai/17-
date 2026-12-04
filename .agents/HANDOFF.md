# Agent 协作交接文档（Antigravity ↔ Codex）

> 本文件用于 **Antigravity** 与 **Codex** 在本项目（`17_zimiaoxiaoche`，2025 电赛自瞄小车复现）中的状态同步、分工协作与上下文交接。

---

## 1. 协作规则与 `hardware/` 共维约定

1. **共同维护 `hardware/` 目录（单一事实来源）**
   - 项目的全部硬件资料、原理图、引脚映射、实测数据、硬件风险与待办均集中在 [`hardware/`](../hardware/)，核心文档为 [`hardware/硬件信息.md`](../hardware/硬件信息.md)。
   - **双方共同维护**：无论 Antigravity 还是 Codex，只要获取到新的用户实测数据、确认接线/极性/器件参数、修改外设引脚分配、完成硬件验证或解决硬件风险，**必须同步更新 [`hardware/硬件信息.md`](../hardware/硬件信息.md)**。
   - 严格区分信息可信度：**「用户确认 / 实测值」**、**「原理图连接（未测通断）」**、**「待确认项」**，禁止把未实测的假设或型号猜测直接写成代码常量。

2. **固件与配置修改规范**
   - 固件工程位于 [`empty_LP_MSPM0G3507_nortos_ticlang/`](../empty_LP_MSPM0G3507_nortos_ticlang/)。
   - 引脚、时钟与外设配置统一修改 [`empty.syscfg`](../empty_LP_MSPM0G3507_nortos_ticlang/empty.syscfg)，**不要直接手改**自动生成的 `Debug/ti_msp_dl_config.c` 和 `Debug/ti_msp_dl_config.h`。
   - 用户代码写在 [`empty.c`](../empty_LP_MSPM0G3507_nortos_ticlang/empty.c) 或后续新增的模块源文件中（注意保持 `.ccs/project.json` 自动扫描规则兼容）。
   - 使用 EmberProbe / XDS110 重新烧录前，需先**停止实时变量采样**，避免探针占用冲突。

3. **交接动作**
   - 每次完成阶段性代码修改、SysConfig 变更、烧录实测或硬件排查后，在本文件第 5 节「交接日志」追加一条记录（时间、执行方、改动/实测结果、遗留问题与下一步建议）。

4. **Git 版本管理规范**
   - 仓库根目录位于工作区根路径，远程仓库为 `https://github.com/djuncle339-ai/17-.git`，当前底盘调试独立分支为 `chassis-debug`（不直接修改远程 `main` 分支）。
   - 重要里程碑（外设调通、参数固化、功能模块完成）后及时执行 `git commit`（可酌情打 Tag）；`.gitignore` 已排除 `Debug/` 编译产物、`tmp/` 临时文件、`debug.log` 与 `.agents/skills/`，提交前确认勿将构建产物误纳入版本控制。

---

## 2. 当前工程快照（截至 2026-12-04）

- **项目目标**：复现 2025 年电赛自瞄小车；当前阶段优先调通**循迹**与**电机驱动**，再逐步加入编码器闭环、控制算法与自瞄云台/视觉模块。
- **主控与工具链**：
  - 主控：立创·天猛星 MSPM0G3507（LQFP-64 PM 封装，Cortex-M0+，No RTOS）
  - 开发环境：VS Code + TI CCS 插件，TI Arm Clang `4.0.2.LTS`，MSPM0 SDK `2.11.00.07`，SysConfig `1.29.0`（工程元数据声明 `1.26.2`，自动兼容解析）
  - 调试/烧录：XDS110（SWD）+ EmberProbe（配置见 [`.vscode/settings.json`](../.vscode/settings.json)）
- **时钟配置**：内部 32MHz SYSOSC → SYSPLL → **CPUCLK/MCLK = 80MHz**，**ULPCLK = 40MHz**（外部晶振未启用；已启用 Flash 2 等待周期与 `SYSPLL_ERR_01` 锁定检查）。
- **已配置外设（[`empty.syscfg`](../empty_LP_MSPM0G3507_nortos_ticlang/empty.syscfg)）**：
  - **电机 PWM (`PWM_MOTOR` / `TIMG0`)**：时钟源 BUSCLK (ULPCLK=40MHz)，边沿对齐向下计数，周期 `1999`，频率 **20kHz**，初始占空比 0%，**初始化不启动计数器**。
    - `PA12` (`TIMG0_C0`) → `PWMA`（MOTOR2）
    - `PA13` (`TIMG0_C1`) → `PWMB`（MOTOR1）
    - *注意*：向下计数模式下比较值与高电平占空比非正比关系，写占空比接口时需注意换算。
  - **电机方向 GPIO**：`PB17` (`AIN1`)、`PB19` (`AIN2`)、`PA16` (`BIN1`)、`PB24` (`BIN2`)，均配置为数字输出且初始低电平（TB6612 `STBY` 在扩展板上直连 `+5V`，无软件引脚）。
  - **编码器输入 (`GPIO_ENCODER`)**：`PA25` (`MOTOR1_A`)、`PA14` (`MOTOR1_B`)、`PA26` (`MOTOR2_A`)、`PA27` (`MOTOR2_B`)，当前均为普通数字输入（无上下拉、无中断）。注：SDK 硬件 QEI 不支持 TIMG12，解码方案待后续确定。
  - **八路循迹 (`GPIO_LINE_PA` / `GPIO_LINE_PB`)**：无上下拉、不反相、无中断数字输入；实测黑线=高电平（3.21V）=1，白底=低电平（0.13V）=0；车后向前看 CH1 最左 → CH8 最右：
    - CH1~CH8：`PB14`、`PB11`、`PB10`、`PB1`、`PB0`、`PA30`、`PB18`、`PB25`。
- **当前固件运行状态（[`empty.c`](../empty_LP_MSPM0G3507_nortos_ticlang/empty.c)）**：
  - `SYSCFG_DL_init()` 后每约 1ms 轮询读取 `PB14`（CH1）更新 `volatile uint8_t g_line1`，并递增 `volatile uint32_t g_sample_count`。
  - 已构建并经 EmberProbe 烧录校验通过，已观测到 `g_sample_count` 递增及 `g_line1 = 0`。

---

## 3. 硬件安全红线与待确认事项（详情见 `hardware/硬件信息.md`）

1. **7.4V 电机 vs 12.17V VM 供电不匹配**：实测 TB6612 `VM = 12.17V`，电机铭牌为 `WHEELTEC MG310P20_7.4V`。**确认供电/降压匹配方案前，严禁 12V 全占空比试转**。
2. **TB6612 逻辑电平门限风险**：实测 TB6612 `VCC = 5.06V`（高电平门限 `0.7×VCC ≈ 3.54V`），高于 MSPM0 的 3.3V GPIO 输出，需确认板上是否存在电平转换或调整逻辑供电方案。
3. **编码器电气与参数待确认**：原理图编码器供电为 `+5V`，输出电平是否兼容 3.3V GPIO、线数/减速比/每转脉冲数、计数正方向均待确认。
4. **机械与极性待确认**：`MOTOR1` / `MOTOR2` 与左右轮的对应关系、正转方向、轮径与轮距待测。
5. **预留接口避让**：`PB14`（循迹 CH1）与扩展板 RGB U1 冲突；`PB10`/`PB11`（循迹 CH3/CH2）与板载 SPI 屏接口重叠；`PA19`/`PA20` 保留给 SWD；`PA2` 接 ROSC、`PA18` 涉及 BSL。

---

## 4. 下一步计划（Next Steps）

1. **循迹软件验证**：确认最左侧 1 号探头在黑线/白底切换时 `g_line1` 正确在 `1` / `0` 间翻转 → 扩展代码为 8 路循迹位图读取，逐路验证 CH1~CH8。
2. **硬件供电与电平处理**：与用户确认 7.4V 电机供电匹配方案、TB6612 逻辑电平方案及编码器输出电平实测。
3. **电机基础试转**：供电与电平安全后，车轮架空，分别测试 A/B 通道方向与低占空比 PWM，确认左右轮与正反转极性并回填 `hardware/硬件信息.md`。
4. **编码器与控制**：在硬件安全前提下实现编码器计数与低速循迹控制，后续再接入自瞄相关外设。

---

## 5. 交接日志（Handoff Log）

### 2026-12-04 15:51 — Antigravity
- **已完成**：
  - 在工作区根目录初始化 Git 仓库，配置 `.gitignore`（排除 `Debug/`、`Release/`、编译产物、`tmp/`、`debug.log`、`.agents/skills/`），纳入源码、CCS/SysConfig 配置、`.vscode/`、`hardware/` 与 `.agents/HANDOFF.md`。
  - 在本地仓库配置作者 `djuncle339-ai <wjx20070524@gmail.com>`，关联远程仓库 `https://github.com/djuncle339-ai/17-.git`，创建独立分支 `chassis-debug` 并推送首个基线提交与里程碑标签 `v0.1-closed-loop-track`（未触碰远程 `main` 分支）。

### 2026-12-04 15:27 — Antigravity
- **已完成**：
  - 针对直道轻微晃动问题，在 `car_control.h` / `car_control.c` 新增中心段柔化函数 `shape_line_error()`（`|err| <= 5` 按 `g_line_center_scale = 0.5` 缩放，消除中心对称点 `0 ↔ ±5` 离散阶跃冲击）以及一阶低通微分滤波（`g_line_d_alpha = 0.3`）。
  - 闭环默认参数微调为 `g_closed_line_kp = 0.50f`、`g_closed_line_kd = 1.8f`；Ninja 编译零错误零警告，已检查 XDS110 连接并准备烧录（烧录后保持停止采样，方便直接拔线跑车）。

### 2026-12-04 15:20 — Antigravity
- **已完成**：
  - 根据用户架空实测结果（`g_motor_a_cmd = g_motor_b_cmd = 200` 时，`g_enc_left_dir = -1`、`g_enc_right_dir = 1`，两轮速度均稳定为 `28 counts/10ms`），固化 `encoder.c` 默认方向 `g_enc_left_dir = -1`、`g_enc_right_dir = 1`。
  - 根据 `200 PWM ≈ 28 counts/10ms` 增益特性，更新 `car_control.c` 闭环默认参数（`g_closed_base_speed=22.0f`、`g_closed_line_kp=0.7f`、`g_closed_line_kd=1.5f`、`g_vel_kp=6.0f`、`g_vel_ki=1.0f`），并将板载 `PB21` 按键默认启动模式 `g_key_run_mode` 设为 `CAR_MODE_TRACK_CLOSED (3)`。
  - 同步更新 `hardware/硬件信息.md` 记录编码器极性与 20% 占空比参考脉冲速度；Ninja 编译零错误零警告，烧录校验并确认变量读取正常。
- **待进行**：用户拔掉 XDS110 放地上按 `PB21` 键进行闭环循迹试跑，并根据赛道表现微调循迹 PD / 速度参数。

### 2026-12-04 15:07 — Antigravity
- **已完成**：
  - 修改 `empty.syscfg`：开启 `GPIO_ENCODER` 4 路双边沿中断（`RISE_FALL`），新增 `TIMER_CTRL`（`TIMG6` 10ms 周期中断）和 `GPIO_BOARD`（`PB21` 上拉按键、`PB22` LED）。
  - 新增 `encoder.h` / `encoder.c`：实现 `GROUP1_IRQHandler` 软件 4 倍频正交编码解码与 10ms 测速采样（暴露 `g_enc_left_total`、`g_enc_right_total`、`g_enc_left_speed`、`g_enc_right_speed`、`g_enc_left_dir`、`g_enc_right_dir`）。
  - 增强 `line_sensor.h` / `line_sensor.c`：增加丢线方向记忆 `g_line_last_err` 与丢线计时 `g_line_lost_ticks`。
  - 新增 `car_control.h` / `car_control.c`：实现 4 种模式切换（`0=STOP` 默认、`1=MANUAL`、`2=TRACK_OPEN` 开环 PD、`3=TRACK_CLOSED` 外环循迹 PD + 内环速度 PI），支持 `PB21` 按键启停、`PB22` 状态灯与丢线超时自动停车保护。
  - 更新 `empty.c` 由 10ms `TIMG6` 定时中断驱动主循环；Ninja 编译零错误零警告，EmberProbe `flash_program` 烧录校验通过（`verified: true`），已开启持续采样并将核心控制与编码器变量加入侧栏监视。
- **待实测确认**：
  1. 手转左右轮验证编码器信号及 4 倍频计数；
  2. 架空设为 `g_car_mode=1` 并以 `g_motor_a/b_cmd=200` 试转，校准 `g_enc_left_dir` / `g_enc_right_dir` 并测出参考速度脉冲（`counts/10ms`）；
  3. 切至 `g_car_mode=2`（开环 PD）或 `g_car_mode=3`（闭环 PI+PD）下地循迹调参，并将编码器极性/分辨率实测回填 `hardware/硬件信息.md`。

### 2026-12-04 15:01 — Antigravity
- **已完成**：
  - 用户架空试转实测确认：**A 通道 (`MOTOR2`) = 右轮，B 通道 (`MOTOR1`) = 左轮，正值均向前转**，且 3.3V GPIO 可正常驱动当前 TB6612。
  - 在 `motor.h` / `motor.c` 新增 `motor_set_lr(left_cmd, right_cmd)`，并同步更新 `hardware/硬件信息.md`。
- **下一步**：可开始编写低速开环/差速循迹控制代码，或先接入编码器脉冲计数与速度闭环。

### 2026-12-04 14:56 — Antigravity
- **已完成**：
  - 用户确认 8 路循迹全部正常。
  - 新增 `motor.h` / `motor.c`，实现 TB6612 双通道（TIMG0 20kHz 向下计数占空比换算 + AIN1/AIN2/BIN1/BIN2 方向控制），内置 `MOTOR_PWM_SAFE_MAX = 500`（50% 安全限幅，保护 7.4V 电机免受 12.17V VM 过压损伤），暴露 `g_motor_a_cmd`、`g_motor_b_cmd` 调试指令变量（上电默认 0）。
  - 更新 `empty.c` 调用 `motor_init()` 与 `motor_set(g_motor_a_cmd, g_motor_b_cmd)`，编译通过、烧录校验成功，已开启 EmberProbe 实时采样并加入侧栏监视。
- **待验证**：用户架空车轮后，通过修改 `g_motor_a_cmd` / `g_motor_b_cmd`（建议 `±200`）验证左右轮对应关系、正反转极性，以及 3.3V GPIO 能否可靠触发当前 5.06V VCC 的 TB6612；测完后需回填 `hardware/硬件信息.md`。

### 2026-12-04 14:53 — Antigravity
- **已完成**：
  - `UART4` 第 2、3 脚短接回环测试通过（`g_wifi_rx_bytes = 121`、`g_wifi_rx_len = 4`），确认 MSPM0 `UART3` 与扩展板 `UART4` 正常；WiFi 调试暂时搁置。
  - 新增 `line_sensor.h` / `line_sensor.c`，实现 8 路循迹同时读取（`g_line[0..7]`、`g_line_mask`、`g_line_err`、`g_line_count`），并更新 `empty.c` 每 1ms 轮询一次。
  - 编译通过、烧录校验成功、已开启 EmberProbe 实时采样并将 `g_line_mask`、`g_line_err`、`g_line_count`、`g_line[0..7]` 加入侧栏监视。
- **当前状态**：`g_sample_count = 6835` 正常递增，当前 8 路全为 `0`（白底/悬空状态），等待用户逐路测试黑线/白底翻转及调电位器阈值。

### 2026-12-04 14:48 — Antigravity
- **已完成**：
  - 将 WiFi（ESP8266-12F）AT 握手、AP 热点（`ZIMIAO_CAR` / `12345678`）、TCP Server（`192.168.4.1:8080`）与遥测收发代码模块化拆分为 `wifi.h` 和 `wifi.c`，`empty.c` 主循环精简为调用 `wifi_init_ap_server()` 与 `wifi_task_1ms()`。
  - 编译通过并烧录校验成功，已开启 EmberProbe 实时采样。
- **当前问题**：主循环 `g_sample_count` 正常运行，WiFi 模块红灯常亮但 `g_wifi_rx_bytes = 0` 且电脑 WiFi 列表暂未见默认热点；待用户短接扩展板 `UART4` 第 2、3 脚做串口回环自检，排查是扩展板排针还是模块固件/波特率问题。

### 2026-12-04 14:39 — Antigravity
- **已完成**：
  - 配置 `.vscode/c_cpp_properties.json` 解决编辑器 IntelliSense 找不到 `ti_msp_dl_config.h` 的假报错。
  - 在 `empty.syscfg` 新增 `UART_WIFI`（`UART3`：`PB2=TX`、`PB3=RX`，`115200bps`，启用 FIFO，暂未启用中断），并通过 Ninja 完整构建通过（零错误零警告）。
  - 核对野火小智 `ESP8266-12F` 原理图（内置 `RT9013-33GB` 稳压、`RESET`/`GPIO_0` 内部已上拉、支持 AT 透传，默认波特率 `115200`）及扩展板 `UART4` 连接器接线，同步更新 `hardware/硬件信息.md`。
- **当前状态**：`UART_WIFI` 引脚和时钟已配置并编译通过，尚未编写 `UART_WIFI` 收发代码及烧录测试；固件仍只运行 `empty.c` 原有的单路循迹读取。
- **待接手项**：编写 `UART_WIFI` 初始化与 AT 透传收发测试代码（或先测 8 路循迹）。

### 2026-12-04 14:08 — Antigravity
- **已完成**：
  - 全面读取并盘点了工程目录、`empty.c`、`empty.syscfg`、`Debug/ti_msp_dl_config.{h,c}`、CCS/CMake 构建配置与 `hardware/硬件信息.md`。
  - 创建本交接文件 `.agents/HANDOFF.md`，明确 Antigravity 与 Codex 的协作规范及 `hardware/` 目录共维约定。
- **当前状态**：未修改任何固件代码与硬件文档，当前固件保持已烧录验证的单路循迹（CH1）读取状态。
- **待接手项**：等待用户指示推进循迹 1 号黑白切换验证 / 扩展 8 路循迹读取，或先排查电机供电与电平问题。
