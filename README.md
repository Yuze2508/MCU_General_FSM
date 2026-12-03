# FSM + TickRun

> 极简查表式有限状态机框架 + 极简前后台调度器，面向 8051（Keil C51 / SDCC）及任意 8/32 位 MCU。
> A table-driven finite state machine framework plus an ultra-light foreground/background scheduler for 8051 (Keil C51 / SDCC) and any 8/32-bit MCU.

**语言 / Language：** [中文](#中文) | [English](#english)

---

## 中文

### FSM 是什么

FSM 是一个查表驱动的有限状态机框架：**你写「表」和「动作函数」，框架负责查表、调函数、决定要不要换状态。**

它把「什么状态下收到什么事件、做什么、去哪」从 `if/else` 里抽出来，变成一张常量表。加一个状态只是加几行表，不必回头改散落各处的判断逻辑。

适合按键、LED、串口协议、家电控制这类中小型嵌入式逻辑。

### 能做什么

| 功能 | 说明 |
|---|---|
| 查表驱动 | 一行表项 = 一条规则；线性查表，命中即停 |
| 三类表项 | 转移行、边沿动作行（进入/退出）、电平动作行（每轮执行） |
| 状态超时 | 超时表只写时长，到期合成 `FSM_EV_TIMEOUT` 走普通转移，目标写在转移表 |
| 进入 / 退出动作 | 可开关，默认开启 |
| 调试追踪 | 可开关，默认关闭；每次真实换状态回调一次 |
| 多实例 | 实例是普通结构体，复制模板即可做多台状态机 |
| 零开销开关 | 三个功能开关都在 `fsm_platform.h`，关掉即不生成代码 |
| 资源友好 | 无动态内存、无递归；表放 ROM（`code` 区），RAM 只留实例本身 |

### 看一眼

```c
/* fsm_app.c：一行一条规则 */
FSM_TRANS_NULL(ST_OFF, EV_KEY, ST_ON)        /* 灭 + 按键 -> 亮 */
FSM_TRANS_ENTRY(ST_ON, act_enter_on)         /* 进入 ON 时执行一次 */
FSM_TRANS_LEVEL(ST_BLINK, act_level_blink)   /* 在 BLINK 中每轮执行 */
FSM_TRANS_NULL(ST_ON, FSM_EV_TIMEOUT, ST_OFF)/* 超时回到 OFF */

/* main.c：初始化一次，主循环运转 */
app_fsm_init(&sm, (void *)0);

while (1)
{
    /* FSM_post(&sm, EV_KEY); */
    FSM_run(&sm);
}
```

### 文件结构

```
FSM/                                    ← 仓库根目录
├── fsm.h / fsm.c / fsm_platform.h       框架本体（换项目不用改）
├── fsm_app.h / fsm_app.c                模板：状态、事件、转移表、超时表
├── TickRun.h / TickRun.c                可选：极简前后台调度器
├── FSM手册.md                            完整中文手册
├── FSM_Manual.md                         完整英文手册
├── main.c                               空模板：动作函数 + 主循环
└── README.md                             本文件
```

### 文档

完整用法、核心概念与 API 详解见 [FSM手册.md](FSM手册.md) / [FSM_Manual.md](FSM_Manual.md)。

---

### TickRun 是什么

TickRun 是一个极简的前后台调度器：**定时器中断里给节拍，主循环里按周期执行任务。** 只有两个函数，没有结构体、没有配置表。

> **可选组件**：需要时可把 `TickRun.h` / `TickRun.c` 加入自己的工程，再按下面的写法调用。

> **此外，还有两款功能更完善的协作式任务调度器，感兴趣的请查看：**  
> [TES-Scheduler](https://github.com/Yuze2508/TES-Scheduler)  
> [TE-Scheduler_TES-Pro](https://github.com/Yuze2508/TE-Scheduler_TES-Pro)

| 函数 | 在哪里调用 | 作用 |
|---|---|---|
| `tickrun_tick()` | 定时器中断 | 置位所有任务标志，耗时恒定且极短 |
| `tickrun_run(id, func, period)` | 主循环 | 检查标志、累加计数，到期执行 `func` 并清零 |

### 怎么用

```c
/* 定时器中断：只给节拍 */
void Timer0_ISR(void) interrupt 1
{
    tickrun_tick();
}

/* 主循环：按周期执行任务，并与状态机并存 */
void main(void)
{
    app_fsm_init(&sm, (void *)0);

    while (1)
    {
        tickrun_run(0, led_blink,   50);   /* 每 50 tick 执行一次 */
        tickrun_run(1, key_scan,    20);
        tickrun_run(2, sensor_read, 100);

        FSM_run(&sm);
    }
}
```

| 配置项 | 默认值 | 说明 |
|---|---|---|
| `TICKRUN_TASK_MAX` | 15 | 任务数上限，范围 1~255；超过 8 个时标志自动扩展为多字节 |
| `period` | - | 周期，单位是 tick，范围 1~65535 |
| `TICKRUN_XDATA` | `xdata` | 存储区修饰符，其他平台覆写为空 |
| 临界区宏 | 保存/恢复 `IE` | 清标志时保护读-改-写，可重入安全；移植时覆写即可 |

### 注意

- 主循环单圈执行时间必须短于系统节拍周期。
- 若主循环过慢导致 tick 丢失，任务周期会等比变慢；**丢失的 tick 不补跑、不突发补执行**。
- `tickrun_tick()` 只允许在定时器中断中调用，内部不做任何任务判断。

### 分工

- **与状态无关的周期性工作**（扫描、采样、计时、闪烁节拍）交给 TickRun。
- **与状态相关的行为**（显示什么、灯怎么亮、收到事件去哪）写在 FSM 的动作里。
- 两者互不认识，事件由主循环从任务那边搬到状态机这边。

---

## English

### What FSM is

FSM is a table-driven finite state machine framework: **you write the "table" and the "action functions"; the framework does the lookup, calls the functions, and decides whether to change state.**

It pulls "in this state, on this event, do this, go there" out of `if/else` chains and turns it into one constant table. Adding a state means adding a few table rows, not hunting down scattered conditionals.

A good fit for small and mid-sized embedded logic: keys, LEDs, UART protocols, appliance control.

### What it does

| Feature | Description |
|---|---|
| Table-driven | One row = one rule; linear lookup, first match wins |
| Three row types | Transition row, edge action row (entry/exit), level action row (every round) |
| State timeout | The timeout table holds durations only; on expiry a synthetic `FSM_EV_TIMEOUT` goes through a normal transition, and the target lives in the transition table |
| Entry / exit actions | Switchable, enabled by default |
| Debug tracing | Switchable, disabled by default; one callback per real state change |
| Multiple instances | An instance is a plain struct; copy the template to run more machines |
| Zero-cost switches | Three feature switches in `fsm_platform.h`; disabled features generate no code |
| Resource-friendly | No dynamic memory, no recursion; tables live in ROM (`code` area), RAM holds only the instance |

### A quick look

```c
/* fsm_app.c: one row per rule */
FSM_TRANS_NULL(ST_OFF, EV_KEY, ST_ON)        /* off + key -> on */
FSM_TRANS_ENTRY(ST_ON, act_enter_on)         /* once on entering ON */
FSM_TRANS_LEVEL(ST_BLINK, act_level_blink)   /* every round in BLINK */
FSM_TRANS_NULL(ST_ON, FSM_EV_TIMEOUT, ST_OFF)/* timeout back to OFF */

/* main.c: initialise once, run it in the main loop */
app_fsm_init(&sm, (void *)0);

while (1)
{
    /* FSM_post(&sm, EV_KEY); */
    FSM_run(&sm);
}
```

### File layout

```
FSM/                                    (repo root)
├── fsm.h / fsm.c / fsm_platform.h       Framework core (unchanged per project)
├── fsm_app.h / fsm_app.c                Template: states, events, tables
├── TickRun.h / TickRun.c                Optional: ultra-light foreground/background scheduler
├── FSM手册.md                            Full Chinese manual
├── FSM_Manual.md                         Full English manual
├── main.c                               Blank template: actions + main loop
└── README.md                            This file
```

### Documentation

Full usage, core concepts and API reference: [FSM手册.md](FSM手册.md) / [FSM_Manual.md](FSM_Manual.md).

---

### What TickRun is

TickRun is an ultra-light foreground/background scheduler: **a timer ISR supplies the tick, and the main loop runs tasks at their periods.** Two functions only, no structs, no configuration tables.

> **Optional component**: add `TickRun.h` / `TickRun.c` to your own project when needed, then call it as shown below.

> **Besides, two more feature-rich cooperative task schedulers are available — take a look if interested:**  
> [TES-Scheduler](https://github.com/Yuze2508/TES-Scheduler)  
> [TE-Scheduler_TES-Pro](https://github.com/Yuze2508/TE-Scheduler_TES-Pro)

| Function | Called from | Effect |
|---|---|---|
| `tickrun_tick()` | timer ISR | Sets the flag of every task; constant, very short execution |
| `tickrun_run(id, func, period)` | main loop | Checks the flag, advances the counter, runs `func` when due, then clears |

### How to use it

```c
/* Timer ISR: supply the tick */
void Timer0_ISR(void) interrupt 1
{
    tickrun_tick();
}

/* Main loop: run tasks at their periods, alongside the state machine */
void main(void)
{
    app_fsm_init(&sm, (void *)0);

    while (1)
    {
        tickrun_run(0, led_blink,   50);   /* run every 50 ticks */
        tickrun_run(1, key_scan,    20);
        tickrun_run(2, sensor_read, 100);

        FSM_run(&sm);
    }
}
```

| Setting | Default | Notes |
|---|---|---|
| `TICKRUN_TASK_MAX` | 15 | Task count, 1-255; above 8 the flags automatically span multiple bytes |
| `period` | - | Period in ticks, 1-65535 |
| `TICKRUN_XDATA` | `xdata` | Storage qualifier; override to empty on other platforms |
| Critical-section macros | save/restore `IE` | Protect the read-modify-write when clearing flags; reentrancy-safe, override when porting |

### Caveats

- One main-loop pass must be shorter than the tick period.
- If the main loop is too slow and ticks are lost, task periods slow down proportionally; **lost ticks are neither replayed nor caught up in a burst**.
- `tickrun_tick()` may only be called from the timer ISR; it makes no task decisions.

### Division of labour

- **Periodic work that does not depend on state** (scanning, sampling, timing, blink cadence) goes to TickRun.
- **State-dependent behaviour** (what is displayed, how the LED is driven, where an event leads) lives in FSM actions.
- The two do not know each other; the main loop carries events from the tasks to the machine.