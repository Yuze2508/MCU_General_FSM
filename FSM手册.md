# FSM 手册

**语言 / Language：** [中文](FSM手册.md) | [English](FSM_Manual.md)

> 一句话：**你写「表」和「动作函数」，框架负责查表、调函数、决定要不要换状态。**
>
> 框架本体：`fsm.h` / `fsm.c` / `fsm_platform.h` —— 换项目一行不用改
> 你的三个文件：`fsm_app.h` / `fsm_app.c` / `main.c` —— 工程里已备好空白模板，每个占位处都有注释说明该填什么
>
> 本手册分两部分：**第一部分 使用指南**（第 1~4 章）讲怎么用、为什么这么用；**第二部分 API 详解**（第 5~12 章）只讲签名、参数、返回值与副作用。第 2 章是一个**能直接编译运行的完整例子**，第 3 章把这个例子逐块拆开讲。先照抄，再理解。

---

## 目录

**第一部分 使用指南**

- 第 1 章 [快速开始](#第-1-章-快速开始)
  - 1.1 [从一段 if 到一张表](#11-从一段-if-到一张表)
  - 1.2 [主循环只有两句](#12-主循环只有两句)
- 第 2 章 [完整例子：按键切换 LED 三档](#第-2-章-完整例子按键切换-led-三档)
  - 2.1 [需求与状态图](#21-需求与状态图)
  - 2.2 [三个文件各写什么](#22-三个文件各写什么)
  - 2.3 [第一步：头文件 fsm_app.h](#23-第一步头文件-fsm_apph)
  - 2.4 [第二步：表文件 fsm_app.c](#24-第二步表文件-fsm_appc)
  - 2.5 [第三步：主程序 main.c](#25-第三步主程序-mainc)
- 第 3 章 [核心概念：把例子拆开讲](#第-3-章-核心概念把例子拆开讲)
  - 3.1 [状态编号与事件编号](#31-状态编号与事件编号)
  - 3.2 [三类表项：靠事件列区分](#32-三类表项靠事件列区分)
  - 3.3 [动作函数的返回值](#33-动作函数的返回值)
  - 3.4 [主机函数 FSM_run](#34-主机函数-fsm_run)
  - 3.5 [转移表：一行一条规则](#35-转移表一行一条规则)
  - 3.6 [超时：两张表分工](#36-超时两张表分工)
  - 3.7 [进入与退出动作的取舍](#37-进入与退出动作的取舍)
- 第 4 章 [工程实践](#第-4-章-工程实践)
  - 4.1 [多个状态机与模板复制](#41-多个状态机与模板复制)
  - 4.2 [功能开关](#42-功能开关)
  - 4.3 [移植到其他平台](#43-移植到其他平台)
  - 4.4 [排错清单](#44-排错清单)
  - 4.5 [文件职责](#45-文件职责)

**第二部分 API 详解**

- 第 5 章 [初始化](#第-5-章-初始化)
  - 5.1 [app_fsm_init](#51-app_fsm_init)
  - 5.2 [FSM_init](#52-fsm_init)
- 第 6 章 [事件投递](#第-6-章-事件投递)
  - 6.1 [FSM_send_event](#61-fsm_send_event)
  - 6.2 [FSM_post](#62-fsm_post)
- 第 7 章 [主机函数](#第-7-章-主机函数)
  - 7.1 [签名与参数](#71-签名与参数)
  - 7.2 [内部顺序与返回值](#72-内部顺序与返回值)
- 第 8 章 [状态查询](#第-8-章-状态查询)
  - 8.1 [FSM_current_state](#81-fsm_current_state)
- 第 9 章 [超时 API](#第-9-章-超时-api)
  - 9.1 [绑定超时表与时间源](#91-绑定超时表与时间源)
  - 9.2 [重置与重算](#92-重置与重算)
  - 9.3 [表长与调用顺序](#93-表长与调用顺序)
- 第 10 章 [宏参考](#第-10-章-宏参考)
  - 10.1 [转移表宏](#101-转移表宏)
  - 10.2 [超时表宏](#102-超时表宏)
  - 10.3 [动作声明与定义宏](#103-动作声明与定义宏)
  - 10.4 [语句宏](#104-语句宏)
  - 10.5 [工具宏](#105-工具宏)
  - 10.6 [事件列与行类型对照](#106-事件列与行类型对照)
- 第 11 章 [类型参考](#第-11-章-类型参考)
  - 11.1 [整数类型](#111-整数类型)
  - 11.2 [框架类型](#112-框架类型)
- 第 12 章 [调试追踪](#第-12-章-调试追踪)
  - 12.1 [注册追踪回调](#121-注册追踪回调)
  - 12.2 [回调字段](#122-回调字段)
  - 12.3 [三条约束](#123-三条约束)
- 第 13 章 [表校验](#第-13-章-表校验)
  - 13.1 [校验什么](#131-校验什么)
  - 13.2 [怎么看结果](#132-怎么看结果)
  - 13.3 [时机与开销](#133-时机与开销)

**附录**

- [附录 A 编写约定](#附录-a-编写约定)

---

# 第一部分 使用指南

## 第 1 章 快速开始

### 1.1 从一段 if 到一张表

同一个需求：**按下按键，LED 从灭变亮**。

不用框架，你会这么写：

```c
u8 state = 0;                    /* 0 = 灭，1 = 亮 */

void on_key(void)
{
    if (state == 0)
    {
        state = 1;
        LED = 1;
    }
}
```

两个状态一个按键，这样写挺好。但状态变成 3 个、事件变成 5 个，`if` 就套成一片，每加一个状态都要回头改好几处。

用框架，你把「规则」从代码里抽出来写成一张表：

```c
FSM_TRANS_NULL(ST_OFF, EV_KEY, ST_ON)   /* 灭 + 按键 → 亮，无动作 */
```

这一行替代了上面那段 `if`。以后加状态、加事件，只是多写一行表项，`if` 不会变多。

`FSM_TRANS_NULL` 是转移表的简写之一（不带动作的转移），展开后仍是一条四列的表项；本书的示例一律优先用简写，完整形态 `FSM_TRANS` 只留给「转移 + 动作」和讲原理的场合。

**框架本身不写业务逻辑。** 业务逻辑全在你的动作函数里。

### 1.2 主循环只有两句

**主循环只调一个函数，事件用另一个函数投递。** 表填好、动作写好，主循环就剩两句：

```c
while (1)
{
    if (有事件) { FSM_post(&sm, 事件号); }   /* 投递事件 */
    FSM_run(&sm);                            /* 状态机本体 */
}
```

`FSM_post` 是 `FSM_send_event` 的简写，只把事件登记进实例的待处理槽，**不查表、不执行动作、不改状态**；真正的派发发生在下一句 `FSM_run` 里。`FSM_run` 是「状态机本体」，内部按固定顺序做完三件事：

1. 有待处理事件就派发它，每轮最多一个；
2. 推进超时计时，到期就自动派发 `FSM_EV_TIMEOUT`；
3. 执行当前状态的**电平动作**——停在这个状态期间每轮都要做的事。

事件与动作拆开之后，动作函数里就能安心地更新状态或投递后续事件：它们在**下一轮** `FSM_run` 才生效，不会递归派发，也不会打乱本轮顺序。这正是「在动作里改状态、下一次扫描才进入新状态」的写法。

---

## 第 2 章 完整例子：按键切换 LED 三档

三种状态、一个按键、带超时自动复位。照抄一遍就能跑，跑通了你就掌握了全部用法。

### 2.1 需求与状态图

硬件：以 8051 为例，LED 接 `P1.0`，按键接 `P3.2`（按下为低电平）。

规则：

- 按键每按一次，循环切换：**熄灭 → 常亮 → 慢闪 → 熄灭**
- 常亮、慢闪状态下，**10 秒没有按键就自动回到熄灭**（这就是「超时」）
- 熄灭状态不限时

状态图：

```
          按键              按键               按键
  ST_OFF ────────► ST_ON ────────► ST_BLINK ────────► ST_OFF
   (熄灭)   ▲        (常亮)            (慢闪)   ▲
            │                                  │
            └────────── 超时 10 秒 ─────────────┘
```

### 2.2 三个文件各写什么

| 文件 | 你要写的内容 | 本例子里的量 |
|---|---|---|
| `fsm_app.h` | 状态编号、事件编号、动作函数原型、初始化函数声明 | 3 个状态、1 个事件、4 个动作 |
| `fsm_app.c` | 转移表、超时表、初始化函数 `app_fsm_init` | 9 行转移、2 行超时 |
| `main.c` | 硬件驱动、动作函数、初始化、主循环 | — |

`fsm.h` / `fsm.c` / `fsm_platform.h` **一行都不用改**。

`fsm_app.h` / `fsm_app.c` 是一对模板，一个项目里通常不止一对：LED、按键、串口各一对，互不引用对方的编号。复制方法与必须改的名字见 [4.1](#41-多个状态机与模板复制)——**复制前务必读那一节**，漏改的名字往往不报错，只会静默地绑错表。

### 2.3 第一步：头文件 fsm_app.h

```c
#ifndef FSM_APP_H
#define FSM_APP_H

#include "fsm.h"

/* 状态编号：0~254 可用；0xFF 被 FSM_SAME_STATE 占用，不能用 */
enum { ST_OFF = 0, ST_ON = 1, ST_BLINK = 2 };

/* 事件编号：0x01~0xFB 可用；0x00 与 0xFC~0xFF 被框架保留，不能用 */
enum { EV_KEY = 0x01 };

/* 动作函数原型：签名固定，用 FSM_ACT_PROTO 声明，且不能加 static */
FSM_ACT_PROTO(act_enter_off);
FSM_ACT_PROTO(act_enter_on);
FSM_ACT_PROTO(act_enter_blink);
FSM_ACT_PROTO(act_level_blink);

/* 时间源：定义在 main.c，超时功能要用到它 */
FSM_tick_t app_tick_source(void);

/* 表用不完整类型声明：表长由 fsm_app.c 里的定义决定，不用维护计数宏 */
extern const FSM_trans_t   FSM_CODE trans_table[];
extern const FSM_timeout_t FSM_CODE timeout_table[];

/* 初始化入口：表长、初始状态、超时表与时间源都在 fsm_app.c 里一并绑好 */
void app_fsm_init(FSM_machine_t *sm, void *ctx);

#endif
```

这个文件只做三件事：**给状态和事件起名字**、**声明动作函数**、**声明两张表和初始化函数**。没有任何逻辑。

### 2.4 第二步：表文件 fsm_app.c

```c
#include "fsm_app.h"

/* 转移表：一行一条规则。事件列决定这一行属于哪一类：
 *   业务事件 / FSM_EV_TIMEOUT  → 转移行
 *   FSM_EV_ENTRY / FSM_EV_EXIT → 边沿动作行（进入/离开那一刻执行一次）
 *   FSM_EV_NONE                → 电平动作行（停在该状态期间每轮执行） */
const FSM_trans_t FSM_CODE trans_table[] =
{
    /* ① 转移行：按键循环切换。FSM_TRANS_NULL 表示不执行动作，直接按目标状态转移 */
    FSM_TRANS_NULL(ST_OFF,   EV_KEY,         ST_ON),
    FSM_TRANS_NULL(ST_ON,    EV_KEY,         ST_BLINK),
    FSM_TRANS_NULL(ST_BLINK, EV_KEY,         ST_OFF),

    /* ② 转移行：超时。超时表只管「等多久」，等到了框架发一个 FSM_EV_TIMEOUT
     *    事件，去哪、做什么，就写在这里 */
    FSM_TRANS_NULL(ST_ON,    FSM_EV_TIMEOUT, ST_OFF),
    FSM_TRANS_NULL(ST_BLINK, FSM_EV_TIMEOUT, ST_OFF),

    /* ③ 边沿动作行：进入动作。FSM_TRANS_ENTRY 已经把 event 列填成 FSM_EV_ENTRY、
     *    next 列填成 FSM_SAME_STATE，意思是「不换状态，只跑动作」，进入那一刻跑一次 */
    FSM_TRANS_ENTRY(ST_OFF,   act_enter_off),
    FSM_TRANS_ENTRY(ST_ON,    act_enter_on),
    FSM_TRANS_ENTRY(ST_BLINK, act_enter_blink),

    /* ④ 电平动作行：慢闪的翻转。FSM_TRANS_LEVEL 已经把 event 填成 FSM_EV_NONE、
     *    next 填成 FSM_SAME_STATE，只要还停在 ST_BLINK，FSM_run 每轮调一次 */
    FSM_TRANS_LEVEL(ST_BLINK, act_level_blink)
};

/* 超时表：只写「每个状态最多待多久」，不写到哪去 */
const FSM_timeout_t FSM_CODE timeout_table[] =
{
    FSM_TIMEOUT(ST_ON,    10000),   /* 常亮 10000 tick 内没按键 → 超时 */
    FSM_TIMEOUT(ST_BLINK, 10000)    /* 慢闪同理；1 tick = 1ms，由时间源决定 */
};

/* 初始化：表长用 sizeof 自动取，超时表与时间源在这里一并绑好，调用方只传
 * 实例和上下文指针，不用记 attach 与 FSM_init 的先后顺序 */
void app_fsm_init(FSM_machine_t *sm, void *ctx)
{
    FSM_init(sm, ST_OFF, trans_table, FSM_TABLE_SIZE(trans_table), ctx);

#if (FSM_USE_TIMEOUT == ENA)
    FSM_timeout_attach(sm, timeout_table, FSM_TABLE_SIZE(timeout_table));
    FSM_tick_source_attach(sm, app_tick_source);
#endif
}
```

六个要点：

1. **表必须写 `FSM_CODE`**。它在 8051 上展开成 `code`，把表放进 ROM；漏了它表会落进内部 RAM，8051 那点 RAM 很快吃光。
2. **`(状态, 事件)` 不能重复**。查表是线性扫描，返回第一条匹配项，重复的那条永远查不到，而且编译、链接一声不吭。
3. **一个状态最多写一条电平动作行**。`FSM_run` 每轮都扫全表，电平行越多扫得越久；把这个状态每轮要做的事合并到一个函数里。
4. **初始化统一写在 `app_fsm_init` 里**。表长由 `sizeof` 自动取，`attach` 紧跟在 `FSM_init` 后面，调用方只传实例和上下文指针。**复制表文件时这个函数必须改名**（`app_fsm_init` → `led_fsm_init`），否则两份同名函数会在链接期冲突；改名清单见 [4.1](#41-多个状态机与模板复制)。
5. **本章例子用到了超时**，编译前先把 `fsm_platform.h` 里的 `FSM_USE_TIMEOUT` 改成 `ENA`（默认是 `DIS`），否则超时表和 `attach` 会被条件编译掉。
6. **超时表不要留空。** C89 不允许 `{}` 这样的空初始化列表；如果暂时一个限时状态都没有，把整张表连同上方的 `#if` 一起注释掉，而不是删光行留下空花括号。

### 2.5 第三步：主程序 main.c

```c
#include <REGX52.H>
#include "fsm.h"
#include "fsm_app.h"

sbit LED = P1^0;        /* 本例子按「低电平点亮」写 */
sbit KEY = P3^2;        /* 按下为低 */

/* 应用上下文：动作函数之间共享的数据，通过 arg 传进去，不用全局变量 */
typedef struct {
    FSM_tick_t blink_mark;   /* 上次翻转 LED 的时刻 */
} app_ctx_t;

FSM_MACHINE_DEF(sm);        /* 展开成 static FSM_machine_t xdata sm，见 4.3 */
static app_ctx_t     app;

/* ---------- 时间源：1ms 中断里累加，框架只来读它 ---------- */
static volatile u16 tick_ms;
static u8 flag_10ms;
static u8 key_last = 1;      /* 上一次采样到的按键电平，初始为「松开」 */

/* 定义在 main.c、声明在 fsm_app.h，因为 app_fsm_init 要用它 */
FSM_tick_t app_tick_source(void)
{
    FSM_tick_t v;
    u8 et = ET0;        /* 记住进来时中断是开是关 */
    ET0 = 0;            /* 关中断，保证 16 位读取不被打断（8051 读 u16 要读两次） */
    v = tick_ms;
    ET0 = et;           /* 原样还原，不能硬写 ET0 = 1 */
    return v;
}

void timer0_isr(void) interrupt 1
{
    static u8 div10;

    TH0 = 0xFC;         /* 按所用时钟频率填 1ms 重装值 */
    TL0 = 0x18;
    tick_ms++;
    if (++div10 >= 10) { div10 = 0; flag_10ms = 1; }
}

/* ---------- 按键扫描：每 10ms 采一次，只在「刚按下」那一刻返回 1 ---------- */
static u8 key_pressed(void)
{
    u8 now = KEY;
    u8 hit = 0;

    if (key_last && (now == 0))
    {
        hit = 1;        /* 1 → 0 的下降沿，即刚按下 */
    }
    key_last = now;
    return hit;
}

/* ---------- 动作函数：真正写业务的地方 ---------- */

/* 进入动作（边沿型）：只在进入 ST_OFF 那一刻执行一次 */
FSM_ACT_DEF(act_enter_off)
{
    (void)arg;                     /* 本动作不用 arg，强制转换仅为消除未引用形参告警 */
    LED = 1;                       /* 熄灭 */
    return FSM_RET_STAY;        /* 只做了动作，不换状态 */
}

/* 进入动作（边沿型）：只在进入 ST_ON 那一刻执行一次 */
FSM_ACT_DEF(act_enter_on)
{
    (void)arg;                     /* 本动作不用 arg，强制转换仅为消除未引用形参告警 */
    LED = 0;                       /* 点亮 */
    return FSM_RET_STAY;
}

/* 进入动作（边沿型）：只在进入 ST_BLINK 那一刻执行一次，记下慢闪起点 */
FSM_ACT_DEF(act_enter_blink)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;

    ctx->blink_mark = app_tick_source();
    LED = 0;
    return FSM_RET_STAY;
}

/* 电平动作：只要还停在 ST_BLINK，FSM_run 每轮都调它一次 —— 每 500ms 翻转 LED */
FSM_ACT_DEF(act_level_blink)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;
    FSM_tick_t now = app_tick_source();

    if ((FSM_tick_t)(now - ctx->blink_mark) >= 500)
    {
        ctx->blink_mark = now;
        LED = !LED;
    }
    return FSM_RET_STAY;        /* 返回值会被忽略，写什么都行 */
}

/* ---------- 主函数 ---------- */
void main(void)
{
    TMOD = 0x01;        /* 定时器 0，16 位模式 */
    TH0  = 0xFC;        /* 按所用时钟频率填 1ms 重装值 */
    TL0  = 0x18;
    ET0  = 1;
    EA   = 1;
    TR0  = 1;

    /* 表、初始状态、超时表、时间源一次绑好。attach 必须在 FSM_init 之后
     * 才不会被打回，这个顺序由 app_fsm_init 内部固定，调用方不用管 */
    app_fsm_init(&sm, (void *)&app);

    while (1)
    {
        if (flag_10ms)                     /* 10ms 节拍：扫按键 */
        {
            flag_10ms = 0;
            if (key_pressed())
            {
                /* 只投递，不在这里处理：派发由下面的 FSM_run 完成 */
                FSM_post(&sm, EV_KEY);
            }
        }

        FSM_run(&sm);        /* 状态机本体：派发 + 超时 + 电平动作 */
    }
}
```

这里有几处容易被忽略、但必须照抄的细节：

| 细节 | 为什么 |
|---|---|
| 用 `app_fsm_init` 而不是手写 `FSM_init` + `attach` | `FSM_init` 会清零超时字段，`attach` 必须在它之后；包装函数把顺序固定死了 |
| 读 `tick_ms` 前关中断、读完还原 | `u16` 在 8051 上要读两次，中断插在中间会拼出错误值 |
| 按键只在「刚按下」时投递 | 事件是「边沿」，不是「电平」，否则按住不放会连跳好几次 |
| 投递与运转分开 | `FSM_post` 只登记，`FSM_run` 才执行；两者各调一次，不要互相替代 |
| 慢闪的翻转写在动作里，不在主循环 | 状态的行为属于状态本身，写进表里主循环就不用知道任何状态细节 |

---
## 第 3 章 核心概念：把例子拆开讲

### 3.1 状态编号与事件编号

```c
enum { ST_OFF = 0, ST_ON = 1, ST_BLINK = 2 };
enum { EV_KEY = 0x01 };
```

- 状态取 `0~254`，`255`（`0xFF`）是 `FSM_SAME_STATE` 的专用值，表示「不改变状态」。
- 事件取 `0x01~0xFB`。`0x00` 和 `0xFC~0xFF` 被框架占用，你不能用：

| 保留事件 | 值 | 谁发出 / 用途 |
|---|---|---|
| `FSM_EV_NONE` | `0x00` | 表示「没有事件」；同时是**电平动作行**的事件标记 |
| `FSM_EV_TIMEOUT` | `0xFC` | 超时到了，`FSM_run` 内部发 |
| `FSM_EV_ENTRY` | `0xFD` | 进入某状态时，框架内部发 |
| `FSM_EV_EXIT` | `0xFE` | 离开某状态时，框架内部发 |

- 编号**不要求连续**，也不要求和事件一一对应。`EV_KEY = 0x01` 只是个名字。

### 3.2 三类表项：靠事件列区分

四个简写宏展开后都是同一条四列的表项 `FSM_TRANS(状态, 事件, 目标状态, 动作)`：**始终是四个参数，没有第五个「动作类型」参数**。一个动作是「边沿型」还是「电平型」，由事件列自己说明：

| 表项类型 | 用哪个宏 | 宏替你填死了什么 | 动作什么时候执行 |
|---|---|---|---|
| 转移行，带动作 | `FSM_TRANS`（完整形态） | 什么都不填，四列自己写 | 收到该事件时执行一次，再按返回值决定是否转移 |
| 转移行，无动作 | `FSM_TRANS_NULL` | 把 `action` 填成 `0` | 同上 |
| 边沿动作行 | `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` | `event` 与 `next` 两列 | 进入 / 离开该状态那一刻，执行**一次** |
| 电平动作行 | `FSM_TRANS_LEVEL` | `event` 与 `next` 两列 | 只要停在该状态，`FSM_run` **每轮**都执行一次 |

**逐个参数拆开看。** 每个宏都只是「预先填好两列的四列表项」；把展开后的样子摊开，每个参数落在哪一列、是什么意思就一目了然：

| 你写的 | 实际存进表里的 | 读法 |
|---|---|---|
| `FSM_TRANS(state, event, next, action)` | `{ state, event, next, action }` | 在 `state` 收到 `event` 时执行 `action`，它返回 `MOVE` 才去 `next` |
| `FSM_TRANS_NULL(state, event, next)` | `{ state, event, next, 0 }` | 在 `state` 收到 `event` 时不执行任何动作，直接去 `next` |
| `FSM_TRANS_ENTRY(state, action)` | `{ state, FSM_EV_ENTRY, FSM_SAME_STATE, action }` | 进入 `state` 那一刻执行一次 `action` |
| `FSM_TRANS_EXIT(state, action)` | `{ state, FSM_EV_EXIT, FSM_SAME_STATE, action }` | 离开 `state` 那一刻执行一次 `action` |
| `FSM_TRANS_LEVEL(state, action)` | `{ state, FSM_EV_NONE, FSM_SAME_STATE, action }` | 只要还停在 `state`，`FSM_run` 每轮执行一次 `action` |

三个动作行宏只收两个参数。`action` 就是动作函数本身——直接写用 `FSM_ACT_DEF` 定义的那个函数名，不是变量。`state` 既是「这是哪一行」，也决定了 `action` 什么时候被调用：`FSM_TRANS_ENTRY(ST_ON, act_enter_on)` 的意思是「**进入** `ST_ON` 时调 `act_enter_on`」，不是「在 `ST_ON` 里调」——那一刻调完就不会再调了，之后每轮维持这个状态的行为是电平行的活。这也正是宏把 `next` 填死成 `FSM_SAME_STATE` 的原因：这一行只负责跑动作，不负责搬状态。

对照例子，三类各挑一行：

```c
FSM_TRANS_NULL(ST_ON, EV_KEY, ST_BLINK);     /* 转移行，无动作 */
FSM_TRANS_ENTRY(ST_ON, act_enter_on);        /* 边沿动作行 */
FSM_TRANS_LEVEL(ST_BLINK, act_level_blink);  /* 电平动作行 */
```

三类动作行不必手写后两列，用简写宏就行——`FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` / `FSM_TRANS_LEVEL` 会把 `event` 与 `next` 填成固定值，省掉最容易写错的两处：`next` 忘了写 `FSM_SAME_STATE` 会跳到 0xFF 状态，`event` 写成业务事件号会把电平行变成一次性转移行。转移行没有「只改名」的简写：带动作直接写 `FSM_TRANS(state, event, next, action)`，不带动作写 `FSM_TRANS_NULL(state, event, next)`。

**简写与完整形态的分工。** 只有 `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` / `FSM_TRANS_LEVEL` 替你填死了 `event` 和 `next`；`FSM_TRANS_NULL` 只把动作填成 `0`，其余三列照样要自己写对。带动作的转移没有简写，就写 `FSM_TRANS`——它既让你看懂简写展开后的四列结构，也是「转移 + 动作」的唯一写法。

**怎么选：**

- 只在「跨过门槛」那一刻做一次的事（点灯、置标志、清计数器、打印一句）→ 边沿（`FSM_EV_ENTRY`）。
- 只要待在这个状态就要持续维持的事（每轮刷新输出、按时间翻转、轮询输入）→ 电平（`FSM_EV_NONE`）。
- 拿不准就问一句：**「这件事不做会怎样？」** 不做就错，放电平；只是「记录一下」，放边沿。

例子里 `ST_BLINK` 的 500ms 翻转就是电平动作：翻转逻辑写在 `act_level_blink` 里，主循环完全不知道「慢闪」这回事。**状态的行为被收进表里，这就是框架的意义。**

电平动作的三条约束：

| 约束 | 原因 |
|---|---|
| 返回值被忽略，也不重置超时 | 每轮都返回 `STAY` 的话，超时永远到不了期 |
| 改状态可以，但要清楚后果 | `FSM_goto` 立即改、不跑进出动作；`FSM_send_event` 投递事件，下一轮走完整转移流程 |
| 一个状态最多写一条 | `FSM_run` 每轮扫全表，条数越少开销越小 |

### 3.3 动作函数的返回值

动作签名固定为 `FSM_ret_t 名字(void *arg)`——声明处用 `FSM_ACT_PROTO(名字)`、定义处用 `FSM_ACT_DEF(名字)`，签名只在一处写，两边不可能写歪。返回三个值之一：

| 返回值 | 框架随后做什么 |
|---|---|
| `FSM_RET_MOVE` | **允许转移**。表项 `next_state` 不是 `FSM_SAME_STATE` 时，真的换过去 |
| `FSM_RET_STAY` | 已处理，**否决表项 `next_state`**，留在当前状态，但超时计时**重新开始** |
| `FSM_RET_UNHANDLED` | 当作没收到这个事件，不换状态，超时计时**继续走** |

这套规则**只对转移行的动作有意义**：

- **边沿动作行**（`FSM_EV_ENTRY` / `FSM_EV_EXIT`）：返回值被框架忽略，`next_state` 必须写 `FSM_SAME_STATE`，所以不会引发二次转移。按习惯写 `STAY`。
- **电平动作行**（`FSM_EV_NONE`）：返回值被直接丢弃，也不影响超时计时。

最常犯的错误：**表里写了 `next_state = ST_ON`，动作却返回 `STAY`** → 状态不会变。因为表项里的目标状态只是「允许去哪」，真正决定去不去的是返回值。

两个返回值的名字刻意取得互不相似：`MOVE`（走）/ `STAY`（留）。早期版本叫 `TRANSIT` / `HANDLED`，与 `STAY` 只差几个字母，扫代码时极易把「留在原地」误读成「允许转移」，症状就是状态永远卡在原地、反复重发同一事件。

对照例子：

```c
/* 进入动作：next_state 写的是 FSM_SAME_STATE，本来就不换状态，
 * 所以返回 STAY 是唯一正确的选择 */
FSM_ACT_DEF(act_enter_on)
{
    (void)arg;                     /* 本动作不用 arg，强制转换仅为消除未引用形参告警 */
    LED = 0;
    return FSM_RET_STAY;
}
```

如果某个业务事件需要「条件满足才转移」，就这样写：

```c
FSM_ACT_DEF(act_key_check)
{
    if (/* 条件不满足，本次不转移 */)
    {
        return FSM_RET_UNHANDLED;   /* 相当于没按，超时继续计时 */
    }
    return FSM_RET_MOVE;         /* 条件满足，按表里的 next_state 转移 */
}
```

三种情况小结：

| 表项 `action` | 动作返回值 | 结果 |
|---|---|---|
| 写 `0`（无动作） | —— | `next_state != SAME` 就转移，`== SAME` 就只吞掉事件 |
| 写了函数 | `MOVE` | 转移到 `next_state` |
| 写了函数 | `STAY` / `UNHANDLED` | 不转移 |

返回值只能决定「这一行允不允许转移」，目标状态永远是表里写死的那个。要在运行期换一条规则、或通知别的实例，就得靠 `FSM_send_event` 或 `FSM_goto`——三者的取舍见 [3.7 的「动作结束后怎么走」](#动作结束后怎么走三条路的取舍)。

### 3.4 主机函数 FSM_run

```c
FSM_ret_t FSM_run(FSM_machine_t *sm);
```

一轮里按固定顺序做完三件事：

```
① 有待处理事件 → 查表派发（可能转移，并跑 EXIT / ENTRY 动作），每轮最多一个
② 推进超时 → 到期就派发 FSM_EV_TIMEOUT，再走一次 ① 的流程
③ 执行当前状态的电平动作
```

顺序是刻意的：

- **① 在前**：按键、超时这类事件先处理，本轮的转移先发生。
- **② 在 ① 之后**：刚转移过的状态计时已被重置，不会同一轮又立刻超时。
- **③ 在最后**：本轮刚进入的新状态，这一轮就能刷新输出，不用等下一轮。

事件由 `FSM_send_event` 投递（不带参数时用简写 `FSM_post`），`FSM_run` 只是消费它。每轮最多处理一个事件：动作里又投递的新事件会留到下一轮。这条规则让「动作里改状态、下一轮才执行新状态动作」成立，也彻底避免了递归派发。

返回值：本轮事件（或超时事件）的派发结果；两样都没发生时返回 `FSM_RET_UNHANDLED`。绝大多数情况直接忽略，只有「超时时顺便干点别的事」才需要判断：

```c
if (FSM_run(&sm) != FSM_RET_UNHANDLED)
{
    /* 本轮有事件被处理了，或者是刚刚超时 */
}
```

`FSM_USE_TIMEOUT == DIS` 时第②步自动跳过，`FSM_run` 照常可用，主循环一行都不用改。

### 3.5 转移表：一行一条规则

写表一律用下面这组宏：

```c
FSM_TRANS(当前状态, 事件, 目标状态, 动作函数)   /* 转移行，带动作 */
FSM_TRANS_NULL(当前状态, 事件, 目标状态)        /* 转移行，不执行动作 */
FSM_TRANS_ENTRY(当前状态, 动作函数)             /* 进入动作行 */
FSM_TRANS_EXIT(当前状态, 动作函数)              /* 退出动作行 */
FSM_TRANS_LEVEL(当前状态, 动作函数)             /* 电平动作行 */
```

四个 `FSM_TRANS_*` 都是 `FSM_TRANS` 的特化：`FSM_TRANS_NULL` 把动作填成 `0`，后三个把 `event` 与 `next` 两列填死。带动作的转移没有简写——它的参数和 `FSM_TRANS` 一模一样，多一个名字只会多一次无意义的选择，所以直接写 `FSM_TRANS`。

查表规则：

- **线性扫描，从第一行开始，返回第一条 `(状态, 事件)` 匹配的行。** 所以同一组合写两遍，第二遍永远查不到。
- 表长上限 255（`table_size` 参数是 `u8`）。
- 找不到匹配行时，返回 `FSM_RET_UNHANDLED`，什么都不做。
- **电平行不参与事件派发**：只有事件号完全相同才算匹配，业务事件永远命中不到 `FSM_EV_NONE`（`0x00`），所以它只由 `FSM_run` 的第③步执行。

写表的习惯：

1. **业务转移写前面，边沿动作、电平动作写后面**（纯粹为了好读，查找顺序不影响结果）。
2. 无条件转移就把动作写 `0`，省一个函数。
3. `next_state` 只有两种写法：`FSM_SAME_STATE`（不换状态）、正常的状态 ID。**边沿 / 电平行必须写 `FSM_SAME_STATE`**；用 `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` / `FSM_TRANS_LEVEL` 时已经填好，不用自己写。

### 3.6 超时：两张表分工

超时由**两张表**配合完成，这是最容易糊涂的地方，分清它们：

| 表 | 回答的问题 | 例子里的内容 |
|---|---|---|
| 超时表 `timeout_table` | 「这个状态最多待多久」 | `ST_ON` 10000 tick、`ST_BLINK` 10000 tick |
| 转移表 `trans_table` | 「等到了往哪去、做什么」 | `FSM_TRANS_NULL(ST_ON, FSM_EV_TIMEOUT, ST_OFF)` |

**超时表只写时长，不写落点。** 时间一到，框架内部合成一个 `FSM_EV_TIMEOUT` 事件走一次普通派发，所以落点照常写在转移表里。

超时表里 `ticks` 写 `0`、或某个状态压根不在表里，都表示**该状态不限时**（例子里 `ST_OFF` 就不在表里）。

#### 计时由谁推进

**`FSM_run` 每轮自动推进**（第②步），你不用管。推进逻辑是 `FSM_run` 的内部函数，不对外暴露，所以也没有「重复推进」的机会——主循环里根本没有第二个入口。

#### 时间源

框架自己不产生时间，它只调用你注册的函数去读一个「自由运行的计数」：

```c
static FSM_tick_t app_tick_source(void)   /* 例子里就是读 1ms 中断累加的 tick_ms */
```

**1 tick 等于多长时间，完全由你的时间源决定**：例子里是 1ms，所以 10000 就是 10 秒。想省 Flash 可以改成 10ms 一拍，那么 1000 就是 10 秒。

时间源的要求：

- 自由运行，起点任意，**允许回绕**（框架用无符号减法求差值，回绕安全）；
- 短小无阻塞，通常就是读一个变量；
- 读取若不能单次完成（8051 上读 `u16` 就是两次），要保证原子性，见例子里那段关中断的写法。

#### 计时什么时候重新开始

| 时机 | 说明 |
|---|---|
| 两个 `attach` 之后 | 立即以当前时刻为起点 |
| 成功转移（含 `MOVE` + `FSM_SAME_STATE`） | 进入新状态，**按新状态重算上限**并重新计时 |
| 事件被处理但没换状态（`STAY`） | 算一次「有操作」，**只重置游标**，上限本来就不用变 |
| `FSM_goto` | 按新状态重算上限并重新计时 |
| 手动调 `FSM_timeout_restart` | 只重置游标，**上限保持旧值**；要按当前状态重算请用 `FSM_timeout_on_state_change` |
| **电平动作** | **不重置**，返回值被忽略 |

只有返回 `UNHANDLED` 的事件不重置计时。所以「常亮状态下按了键、但没换状态」这类操作，天然会把超时往后推，动作里不用自己再写重置。

#### 两个数量边界

- `FSM_run` 调得越勤越准时，但**调得慢不影响正确性**，只影响精度：100ms 调一次，10 秒超时最坏晚 100ms。
- 差值窗口受 `FSM_tick_t` 的宽度限制：`ticks` 与「两次 `FSM_run` 的最大间隔」之和必须落在该类型能表示的范围内，否则差值回绕，超时会被推迟整整一个回绕周期。需要更长的等待，要么放宽 `FSM_TICK_TYPE`（非 8051 平台默认已是 32 位），要么改用更粗的 tick（例如 1 tick = 10ms）。

### 3.7 进入与退出动作的取舍

进入动作（边沿型）在进入状态那一刻跑一次，例子里用它把输出设成该状态的初值：

```c
FSM_ACT_DEF(act_enter_blink)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;

    ctx->blink_mark = app_tick_source();   /* 记下起点，慢闪从这里开始算 */
    LED = 0;
    return FSM_RET_STAY;
}
```

进入之后，靠电平动作 `act_level_blink` 每轮维持。**「进入时设初值 + 停留期电平维持」是最常见的搭配。**

退出动作（`FSM_EV_EXIT`）同样是边沿型，在离开状态那一刻跑一次。例子没有用，因为三个状态的进入动作已经把输出完整设好了，不需要清理。

#### 退出动作值不值得保留

值得，但真正不可替代的只有两类场景：

| 场景 | 为什么电平动作替代不了 |
|---|---|
| 离开时刻的统计 / 记录 | 「离开」是一个瞬间，电平动作只能表达「还在」。比如算某状态停留时长、串口打印一句「离开 RUN」 |
| 安全互锁 / 反向清理 | 有些输出必须在离开时立刻撤掉，不能等下一个状态的动作来撤。比如继电器必须在离开 `ST_HEAT` 的瞬间断开 |

其余场景都被电平动作覆盖了。所以三者的分工是：

- 进入动作 → 设初值（常用）
- 电平动作 → 停留期维持（常用）
- 退出动作 → 只在「离开这一刻必须做事」时用（少见）

写法：

```c
FSM_TRANS_EXIT(ST_RUN,  act_exit_run),    /* next 列由宏填成 FSM_SAME_STATE */
FSM_TRANS_ENTRY(ST_RUN, act_enter_run),
```

一次成功转移的完整执行顺序：

```
业务动作 → EXIT(旧状态) → 改 current_state → 重算上限 + 重启超时 → ENTRY(新状态) → 追踪回调
```

| 规则 | 说明 |
|---|---|
| 边沿 / 电平行表项的 `next_state` 必须写 `FSM_SAME_STATE` | 它们由内部派发，忽略返回值、不做二次转移 |
| 初始状态的 ENTRY | 由 `FSM_init`（或 `app_fsm_init`）触发，`arg` 是 `user_data`；转移过程中的 ENTRY / EXIT 拿到的同样是 `user_data`，与触发这次转移的事件无关 |
| `FSM_goto` | 强制改状态，**不触发 EXIT / ENTRY**，适合「悄悄改状态」 |

#### 动作结束后怎么走：三条路的取舍

动作里「想换状态」有三种手段，它们管的其实是不同的事，别混用：

| 手段 | 它回答的问题 | 代价 |
|---|---|---|
| `return FSM_RET_MOVE` | 这一行规则**允许**转移，去表里写好的那个 `next_state` | 无额外开销，**首选** |
| `FSM_send_event(sm, 事件, arg)` / `FSM_post(sm, 事件)` | 投递一个新事件，下一轮去命中**另一条**规则 | 多占一行表、多耗一轮扫描 |
| `FSM_goto(sm, 新状态)` | 直接改写 `current_state`，并按新状态重算超时上限 | **不查表、不跑 EXIT / ENTRY、不产生追踪** |

**判定口诀**：问一句「我接下来要走的这条规则，已经在当前表项里写好了吗？」

- **写好了** → `return FSM_RET_MOVE`。这是默认答案，绝大多数场景到此为止。
- **没写好** → 投递事件。典型情形：要换另一条规则、要带不同的 `arg`、要推迟一轮、要通知**另一个实例**。
- **要绕过 EXIT / ENTRY 悄悄换** → `FSM_goto`。只在「进出动作确实不该跑」时用。

为什么 `MOVE` 有时不够用——两条硬边界：

1. **目标状态是编译期常量。** 框架在 `FSM_dispatch` 里按 `new_state = t->next_state` 取目标，动作的返回值只能表达「允许 / 不允许」，**永远选不了动态目标**。要在运行期按数据分流到不同状态，只能投递事件去命中不同的规则行，或 `FSM_goto`。
2. **返回值只管自己这个实例。** 多状态机协作时「A 机在动作里通知 B 机」，A 返回什么都在 A 自己的 `current_state` 上生效，通知 B 必须 `FSM_send_event(&sm_b, ...)`。

反过来说，`FSM_send_event` 的价值**不在**做转移决策，而在它是事件的**唯一入口**：按键扫描、串口中断、定时到期、其他模块、其他实例，这些源头都不是动作函数，没有返回值可给，只能靠投递把事件送进来。所以它和返回值是一条流水线的两端——投递是入口的门，返回值是出口的闸门。

**什么时候别用 `FSM_send_event`**：动作里要走的规则已经在当前表项写好了。这时投递纯属绕远路——多一行表、多一轮扫描、多一个事件号，什么都没换来：

```c
/* 对：返回值，1 行表项，本轮完成 */
FSM_TRANS(ST_MEASURE, EV_DONE, ST_REPORT, act_measure)

FSM_ACT_DEF(act_measure)
{
    /* ... 测量、出结果 ... */
    return FSM_RET_MOVE;        /* 按表里的 ST_REPORT 走 */
}

/* 错：同样的需求，自己投递，2 行表项，还多耗一轮 */
FSM_TRANS(ST_MEASURE, EV_DONE,     FSM_SAME_STATE, act_measure)   /* 这行永不转移，故意写畸形 */
FSM_TRANS_NULL(ST_MEASURE, EV_INTERNAL, ST_REPORT)              /* 纯为兜圈子 */

FSM_ACT_DEF(act_measure)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;   /* 实例地址放在上下文里 */
    /* ... 测量、出结果 ... */
    FSM_send_event(ctx->sm, EV_INTERNAL, arg);
    return FSM_RET_STAY;              /* 本轮不转移，下一轮才走 */
}
```

上面那个畸形行别无选择：带动作的转移只有 `FSM_TRANS` 一种写法，没有能替你把 `next` 填成目标状态的简写，所以 `FSM_SAME_STATE` 必须手写出来，一眼就能看出「这条规则本身有问题」。这正是删掉「只改名」那种简写的好处——名字不再许诺它做不到的事。

三者都**不会**在当轮继续执行新状态的动作：`FSM_run` 每轮最多处理一个事件，动作里投递的事件必然留到下一轮。这正是「在动作里更新状态、下次扫描才进入新状态」的写法。

> 动作签名是 `FSM_ret_t f(void *arg)`，拿不到 `sm`。要用 `FSM_send_event` 或 `FSM_goto`，把实例地址放进 `arg` 指向的应用上下文里即可。

---

## 第 4 章 工程实践

### 4.1 多个状态机与模板复制

`fsm_app.h` 和 `fsm_app.c` 是**一对模板**，不是项目里唯一的表文件。项目里有多个外设、多个互不相干的状态机时，按同样的结构复制成多对：`fsm_led.h/.c`、`fsm_key.h/.c`、`fsm_uart.h/.c`，每对自成一个编译单元，各写各的状态、事件和表，互不引用对方的编号。

这样做是为了文件结构上的解耦：

- 加一个外设只动它自己那对文件，不碰别人的表；
- 编号各自独立，一个外设的表改大改小不影响其他外设；
- 编译单元分开，改 A 的表不会让 B 重新编译。

**复制模板前必读：哪些必须改名。** 直接复制 `fsm_app.h/.c` 却不改名，是本框架最常见、也最难查的错误——它的症状往往不是报错，而是**静默地用了另一张表**。复制成第二对文件时，按下表逐项改完再编译：

| 项目 | 必须改吗 | 不改的后果 | 改名示例 |
|---|---|---|---|
| **头文件的包含保护宏** | **必须** | 两份头文件都叫 `FSM_APP_H`，第二份会被预处理器**整份跳过**，你写的状态和事件编号凭空消失，报出一堆「未定义标识符」 | `FSM_APP_H` → `FSM_LED_H`、`FSM_KEY_H` |
| **枚举名、宏名** | **必须** | 同一个编译单元里不能重名。`main.c` 若同时包含两份头文件，两边的 `EV_KEY` 会冲突，直接编译报错 | 加前缀：`LED_EV_KEY`、`KEY_EV_KEY`、`LED_ST_IDLE` |
| **表名与初始化函数名** | **必须** | 两者都是外部链接的，重名在链接期报「重复定义」；若侥幸没报，两个实例会绑到同一张表 | `trans_table` → `led_trans_table`、`timeout_table` → `led_timeout_table`、`app_fsm_init` → `led_fsm_init` |
| **状态编号的数值** | 不必 | 每个实例的 `current_state` 是独立的，编号重复不会串状态 | 各自从 0 开始即可 |

一份完整的改名清单（以 LED 那对文件为例）：

| 原模板 | 改后 | 出现位置 |
|---|---|---|
| `#ifndef FSM_APP_H` / `#define FSM_APP_H` | `#ifndef FSM_LED_H` / `#define FSM_LED_H` | `fsm_led.h` 首尾两行 |
| `EV_KEY`、`ST_INIT` 等枚举 | `LED_EV_KEY`、`LED_ST_INIT` 等 | 头文件枚举 + 表 + 动作函数 |
| `act_example` 等动作名 | `led_act_example` 等 | 头文件原型 + `.c` 定义 + 表项 |
| `trans_table` / `timeout_table` | `led_trans_table` / `led_timeout_table` | `.c` 定义 + `.h` 声明 + `init` 函数体 |
| `app_fsm_init` | `led_fsm_init` | `.c` 定义 + `.h` 声明 + `main.c` 调用 |

`#include "fsm_app.h"` 也要跟着改成 `#include "fsm_led.h"`——这一行最容易被忘，而忘了它，`main.c` 里就会出现「函数隐式声明」的告警，运行时行为未定义。

多个实例的声明统一用 `FSM_MACHINE_DEF(name)`，它展开成 `static FSM_machine_t FSM_RAM name`，存放区由平台决定（8051 上 `FSM_RAM` 是 `xdata`，ARM 上为空），所以同一个 `main.c` 换内核不用改一个字。

### 4.2 功能开关

三个开关都在 `fsm_platform.h` 里常驻定义，取值只有 `ENA` / `DIS`：

```c
#define FSM_USE_ENTRY_EXIT   ENA    /* 进入/退出动作，当前默认 */
#define FSM_USE_TIMEOUT      DIS    /* 状态超时，当前默认；第 2 章的例子要改成 ENA */
#define FSM_DEBUG            DIS    /* 迁移追踪，需要时改 ENA */
```

判断一律写 `#if (FSM_XXX == ENA)`，**不要写 `#ifdef`**：宏永远有定义，`#ifdef` 恒为真。

改开关之前先分清两类东西：**模板里已经包在 `#if` 里的**，改开关就自动消失；**你自己写在 `#if` 外面的**，要连配套的一起删，否则会留下没人调用的代码或链接警告。

| 想关掉 | 改开关即可 | 还需要自己删的 |
|---|---|---|
| 进入 / 退出动作 | `FSM_USE_ENTRY_EXIT = DIS`：`FSM_fire` 被编掉，`FSM_EV_ENTRY` / `FSM_EV_EXIT` 行不再被派发 | 表里那几行 ENTRY / EXIT 表项——不删也能跑，删掉只是省 ROM |
| 状态超时 | `FSM_USE_TIMEOUT = DIS`：超时表、两个 `attach` 调用和 `FSM_run` 的第②步一起被编掉，主循环不用改 | 自己写的时间源函数（如 `app_tick_source`）及它在 `fsm_app.h` 里的声明 |
| 迁移追踪 + 表校验 | `FSM_DEBUG = DIS`（当前默认）：`FSM_trace`、`FSM_validate`、`FSM_valid_err` / `FSM_valid_row` 一起被编掉 | 不用删；`FSM_TRACE_SET(...)` 自动展开成空语句，回调函数留着也不影响链接，包 `#if` 只是省 ROM |

三个开关都是零成本条件编译：关掉的功能不生成代码，也不占实例 RAM。关掉超时之后，`FSM_run` 里第②步连同计时推进函数一起被编掉，主循环一个字都不用改。

`FSM_DEBUG` 同时管着表校验：`ENA` 时 `FSM_init` 与 `FSM_timeout_attach` 末尾各自动校验一次，结果写进 `FSM_valid_err` / `FSM_valid_row`（见[第 13 章](#第-13-章-表校验)）。调试期把它开成 `ENA`，「表写错了」就从「行为诡异」变成「一个变量里写着的错误码」。

### 4.3 移植到其他平台

存储区限定词全部集中在 `fsm_platform.h`，取值如下：

| 宏 | C51 | SDCC | 其他平台 |
|---|---|---|---|
| `FSM_CODE` | `code` | `__code` | 空 |
| `FSM_ROM_PTR` | `code` | `__code` | 空 |
| `FSM_DATA_PTR` | 空 | 空 | 空 |
| `FSM_RAM` | `xdata` | `__xdata` | 空 |

`FSM_CODE` / `FSM_ROM_PTR` / `FSM_DATA_PTR` / `FSM_RAM` 都按平台自动展开，也都可以在包含 `fsm_platform.h` 之前用编译选项覆盖（都有 `#ifndef` 保护），例如 `-DFSM_CODE=`、`-DFSM_RAM=`。超时计时类型的宽度由 `FSM_TICK_TYPE` 决定（定义在 `fsm.h`）：8051 默认 `u16`，其他平台默认 `unsigned long`，1ms 粒度下约 49.7 天。

**`.c` / `.h` 一行都不用改**，改的只是这几个宏的取值。在 32 位平台上 `FSM_CODE` / `FSM_ROM_PTR` 展开为空，`const` 由声明处提供，类型自动变成普通指针，`const` 数组也自然落进只读段。

8051 上两条实用建议：

- 模板 `main.c` 用 `FSM_MACHINE_DEF(sm)` 声明实例，展开后就是 `static FSM_machine_t xdata sm;`：8051 上实例落进片外数据区，内部 RAM 只留给栈和临时变量。现代 8051 内核普遍带片内 XRAM；若所用型号确实没有可用的 XRAM，在 `fsm_platform.h` 里把 `FSM_RAM` 定义成空（或编译选项 `-DFSM_RAM=`），实例改落内部 RAM，代价是更吃紧。
- 实例的存放区只在一处定义：`fsm_platform.h` 的 `FSM_RAM`。要改存放区（`data`、`xdata` 或留空），改这一处即可，`main.c` 和所有实例声明都不用动。

### 4.4 排错清单

| 现象 | 最可能的原因 |
|---|---|
| 事件发出去没反应 | 表里没有 `(当前状态, 该事件)` 这一行；或状态 / 事件 ID 写错；或只调了 `FSM_send_event` 却忘了在之后调 `FSM_run` |
| `FSM_send_event` 返回 0 | 上一轮投递的事件还没被 `FSM_run` 处理，槽位只存一个事件；先调 `FSM_run` 再投递 |
| 事件投递了却晚了一轮才生效 | 正常现象：`FSM_send_event` 只登记，派发在下一次 `FSM_run` |
| 有反应但状态不变 | 动作返回了 `STAY`，或返回 `MOVE` 但表项写的是 `FSM_SAME_STATE` |
| 动作里投递了事件，却多耗一轮才转移 | 那条规则已在当前表项写好时不该投递，直接 `return FSM_RET_MOVE` 即可 |
| 进错状态 | 同一 `(状态, 事件)` 写了两行，命中的是第一行；`FSM_DEBUG = ENA` 时 `FSM_valid_err` 会报 `FSM_VAL_DUP_RULE` |
| 上电后行为不对，怀疑是表本身写错 | `FSM_DEBUG = ENA` 后看 `FSM_valid_err` / `FSM_valid_row`，非 0 即表有问题（见[第 13 章](#第-13-章-表校验)） |
| 超时永远不来 | ① `app_fsm_init` 里那两个 `attach` 还是注释状态；② 该状态 `ticks` 是 0 或不在超时表里；③ 主循环没调 `FSM_run`；④ 转移表里没有 `FSM_EV_TIMEOUT` 那一行 |
| 电平动作每轮都在跑，但输出不刷新 | 电平行的 `next_state` 没写 `FSM_SAME_STATE`；或事件列误写成业务事件号，被当成转移行 |
| 电平动作里改了状态，进入/退出动作却没跑 | 电平动作里用了 `FSM_goto`，它故意不触发 ENTRY / EXIT |
| 主循环调了 `FSM_run`，超时还是不准 | 时间源没在跑（定时器未启动），或 `ticks` 单位与时间源单位不一致 |
| 一进状态立刻超时 | 手写 `FSM_init` + `attach` 时把 `attach` 写在前面了；改用 `app_fsm_init` 不会出现 |
| 超时偶发提前几百毫秒 | 时间源读取不能单次完成又没做临界区保护（如 8051 上读 `u16`），发生撕裂读 |
| 超时该来却不来 | 长时间没调 `FSM_run`，时间差值超出了 `FSM_tick_t` 的表示范围 |
| 超时被莫名推迟 | 期间有事件被 `STAY` 了，按设计会重置计时 |
| 手动调 `FSM_timeout_restart` 后，换了状态的超时值没生效 | 它只重置游标、不重算上限；改 `current_state` 后要用 `FSM_timeout_on_state_change` |
| 按住按键连跳好几个状态 | 事件是边沿触发，不是电平；采样要做「刚按下」判断 |
| 进入动作不执行 | 用了 `FSM_goto`（它故意不触发 ENTRY / EXIT）；或表里漏了 `FSM_EV_ENTRY` 行 |
| 上电后进入动作没跑 | 没调 `app_fsm_init`（或 `FSM_init`），实例压根没初始化 |
| 表占了大量 RAM | 表定义漏了 `FSM_CODE`，落进了内部 RAM |
| 复制出第二对表文件后，链接报「重复定义」 | `trans_table` / `timeout_table` / `app_fsm_init` 没改名，两份外部链接符号撞名 |
| 第二份头文件里的状态、事件「未定义」 | 包含保护宏还是 `FSM_APP_H`，第二份头文件被整份跳过 |
| 两套状态机行为互相串了 | 两个实例绑到了同一张表：`app_fsm_init` 里写死的还是同一组表名 |

### 4.5 文件职责

| 文件 | 职责 | 换项目时 |
|---|---|---|
| `fsm.h` | 对外接口：类型、结构体、API 声明、宏 | 不改 |
| `fsm.c` | 实现：查表、事件投递、主机函数 `FSM_run`、超时、追踪、表校验 | 不改 |
| `fsm_platform.h` | 存储区宏 + 三个功能开关 | 按需改开关 |
| `fsm_app.h` | 状态 / 事件编号、动作原型、表声明、初始化函数声明 | 必改 |
| `fsm_app.c` | 转移表（含边沿 / 电平动作行）、超时表、初始化函数 `app_fsm_init` | 必改 |
| `main.c` | 硬件、动作函数、初始化、主循环（投递事件 + 调 `FSM_run`） | 必改 |

三个「必改」文件里每处占位都有注释说明该填什么。第 2 章的例子可以整段照抄，再按自己的硬件改。

---
# 第二部分 API 详解

## 第 5 章 初始化

### 5.1 app_fsm_init

**平时只调这个**（模板里的 `app_fsm_init`，每个表文件各有一个）：

```c
void app_fsm_init(FSM_machine_t *sm, void *ctx);
```

| 参数 | 含义 |
|---|---|
| `sm` | 状态机实例 |
| `ctx` | 上下文指针，动作函数里以 `arg` 收到 |

返回：无。

它内部依次做三件事：`FSM_init` 绑表与初始状态、`FSM_timeout_attach` 绑超时表、`FSM_tick_source_attach` 绑时间源。表长由 `sizeof` 在编译期算出，`attach` 与 `FSM_init` 的先后顺序也被它固定，所以调用方既不用写 `FSM_TABLE_SIZE`，也不会把 `attach` 写到 `FSM_init` 前面。

这个函数由模板提供、由你改名，不属于框架本体——**它存在的理由**是：表长必须由「定义表的那份文件」自己算（只有那里看得见数组定义），而 `attach` 又必须在 `FSM_init` 之后，两者天然属于同一个包装。所以调用方永远只看到这一个入口。

### 5.2 FSM_init

底层 API，只在需要自己控制初始化顺序时直接调用：

```c
void FSM_init(FSM_machine_t *sm,
              FSM_state_t initial_state,
              const FSM_trans_t FSM_ROM_PTR *table,
              u8 table_size,
              void FSM_DATA_PTR *user_data);
```

| 参数 | 含义 |
|---|---|
| `sm` | 状态机实例，一个普通结构体变量 |
| `initial_state` | 上电后从哪个状态开始 |
| `table` | 转移表，必须是常量区的数组名 |
| `table_size` | 表项条数，一律写 `FSM_TABLE_SIZE(table)` |
| `user_data` | 用户数据指针；初始 ENTRY 以及所有超时 / 电平 / 进入 / 退出动作都以它作为 `arg` |

返回：无。

开启 `FSM_USE_ENTRY_EXIT` 时，这里会给初始状态派发一次 `FSM_EV_ENTRY`。
开启 `FSM_USE_TIMEOUT` 时，这里会**清零超时字段并解绑**，所以两个 `attach` 必须写在它后面。

**初始化只有这一条路径**：`FSM_init`（平时通过 `app_fsm_init` 调）。

---

## 第 6 章 事件投递

### 6.1 FSM_send_event

```c
u8 FSM_send_event(FSM_machine_t *sm, FSM_event_t event, void *arg);
```

| 参数 | 含义 |
|---|---|
| `sm` | 状态机实例 |
| `event` | 事件 ID，取值 `0x01~0xFB`；传 `FSM_EV_NONE` 无效果 |
| `arg` | 传给动作函数的指针；传 `NULL` 时改用 `user_data` |

只登记事件，不查表、不执行动作、不改状态。返回 `1` 表示已登记，`0` 表示上一个事件还没被 `FSM_run` 处理（槽位只存一个事件）。

**中断里投递、动作里投递都是安全的**，它们只会留到下一轮 `FSM_run` 处理。

### 6.2 FSM_post

`FSM_send_event` 的简写，省掉最后一个 `NULL`：

```c
FSM_post(&sm, EV_KEY);      /* 等价于 FSM_send_event(&sm, EV_KEY, (void *)0) */
```

`arg` 传 `NULL` 时动作里拿到的就是 `user_data`，所以绝大多数投递直接用 `FSM_post` 就够了；只有「这条事件要带一份与上下文不同的数据」时才写全 `FSM_send_event`。

---

## 第 7 章 主机函数

### 7.1 签名与参数

```c
FSM_ret_t FSM_run(FSM_machine_t *sm);
```

| 参数 | 含义 |
|---|---|
| `sm` | 状态机实例 |

返回：本轮事件或超时事件的派发结果；都没触发时返回 `FSM_RET_UNHANDLED`。

超时动作、电平动作和进入/退出动作收到的 `arg` 一律是 `user_data`，即 `FSM_init` / `app_fsm_init` 传进去的上下文指针，没有第二个参数能覆盖它；只有转移动作收到的是 `FSM_send_event` 投递时携带的事件参数。

### 7.2 内部顺序与返回值

内部顺序：**派发待处理事件 → 推进超时 → 执行当前状态的电平动作**。每轮最多处理一个事件。

`FSM_USE_TIMEOUT == DIS` 时自动跳过「推进超时」这一步。

**主循环里每轮调一次就够了，这是唯一的必需调用。** 投递事件用 6.1 的 `FSM_send_event`。

---

## 第 8 章 状态查询

### 8.1 FSM_current_state

```c
FSM_state_t FSM_current_state(const FSM_machine_t *sm);
```

| 参数 | 含义 |
|---|---|
| `sm` | 状态机实例 |

返回当前状态 ID，只读。**有了电平动作，绝大多数「按状态刷新输出」的场景已经不需要它**；只在调试或统计时用。

---

## 第 9 章 超时 API

全部需要 `FSM_USE_TIMEOUT == ENA`。

### 9.1 绑定超时表与时间源

```c
void FSM_timeout_attach(FSM_machine_t *sm,
                        const FSM_timeout_t FSM_ROM_PTR *table,
                        u8 table_size);
void FSM_tick_source_attach(FSM_machine_t *sm, FSM_tick_src_t src);
```

| 函数 | 参数 | 作用 |
|---|---|---|
| `FSM_timeout_attach` | `table` 超时表、`table_size` 表项数 | 绑定超时表，并立即按当前状态开始计时。传 `NULL` 或 0 表示不启用超时 |
| `FSM_tick_source_attach` | `src` 时间源函数 | 注册时间源，以它此刻的读数为基准。传 `NULL` 注销 |

返回：无。

### 9.2 重置与重算

```c
void FSM_timeout_restart(FSM_machine_t *sm);
void FSM_timeout_on_state_change(FSM_machine_t *sm);
```

| 函数 | 作用 |
|---|---|
| `FSM_timeout_on_state_change` | **按当前状态重算超时上限，再重新计时**。转移、`FSM_goto`、两个 `attach` 内部都会调它 |
| `FSM_timeout_restart` | **只重置计时游标，不重算上限**。框架在「事件已处理但没换状态」时自动调用；自己改过 `current_state` 后要用上面那个 |

返回：无。

### 9.3 表长与调用顺序

`table_size` 就是「这张表有几行」，别手写数字，写 `FSM_TABLE_SIZE(timeout_table)`。宏展开是 `sizeof(数组)/sizeof(元素)`，编译期算好，不花运行时间。手写数字的后果：表里加了行却忘改数字，多出来的行永远查不到，而且不报错。

两个 `attach` 都必须在 `FSM_init` 之后——用 `app_fsm_init` 时这条已经由包装函数满足，不用自己操心。

---

## 第 10 章 宏参考

宏的用法与取舍在第一部分（[3.2](#32-三类表项靠事件列区分)、[3.5](#35-转移表一行一条规则)），这里只列签名与落点，写表时对照用。

### 10.1 转移表宏

| 宏 | 说明 |
|---|---|
| `FSM_TRANS(state, event, next, action)` | 在 `state` 收到 `event` 时执行 `action`，它返回 `MOVE` 才去 `next` |
| `FSM_TRANS_NULL(state, event, next)` | 在 `state` 收到 `event` 时不执行动作（`action` 填 `0`），直接去 `next` |
| `FSM_TRANS_ENTRY(state, action)` | 进入 `state` 时执行一次 `action`；`event` 与 `next` 由宏填死 |
| `FSM_TRANS_EXIT(state, action)` | 离开 `state` 时执行一次 `action`；`event` 与 `next` 由宏填死 |
| `FSM_TRANS_LEVEL(state, action)` | 停在 `state` 期间每轮执行一次 `action`；`event` 与 `next` 由宏填死 |

### 10.2 超时表宏

| 宏 | 说明 |
|---|---|
| `FSM_TIMEOUT(state, ticks)` | `ticks` 写 0 表示该状态不限时；不属于 `FSM_TRANS_` 家族 |

### 10.3 动作声明与定义宏

| 宏 | 用在哪 | 说明 |
|---|---|---|
| `FSM_ACT_PROTO(name)` | 头文件 | 声明一个动作函数 |
| `FSM_ACT_DEF(name)` | `.c` 文件 | 定义一个动作函数，后面直接跟函数体 |

### 10.4 语句宏

| 宏 | 用在哪 | 说明 |
|---|---|---|
| `FSM_post(sm, evt)` | 语句 | `FSM_send_event(sm, evt, NULL)` 的简写 |
| `FSM_goto(sm, new_state)` | 语句 | 强制改状态，不触发 ENTRY / EXIT，同时按新状态重算超时上限并重新计时 |
| `FSM_TRACE_SET(fn)` | 语句 | 注册 / 注销追踪回调；`FSM_DEBUG == DIS` 时展开为空语句 |

### 10.5 工具宏

| 宏 | 用在哪 | 说明 |
|---|---|---|
| `FSM_TABLE_SIZE(tbl)` | `u8` 参数位置 | 求表长，`tbl` 必须是数组名，不能是指针 |

### 10.6 事件列与行类型对照

简写展开后，`event` 一列怎么写决定了这一行的类型：

| `event` 写什么 | 这一行是 | `next` 写什么 |
|---|---|---|
| 业务事件（`0x01~0xFB`） | 转移行 | 目标状态 |
| `FSM_EV_TIMEOUT` | 转移行（超时触发） | 目标状态 |
| `FSM_EV_ENTRY` / `FSM_EV_EXIT` | 边沿动作行 | `FSM_SAME_STATE` |
| `FSM_EV_NONE` | 电平动作行 | `FSM_SAME_STATE` |

---

## 第 11 章 类型参考

### 11.1 整数类型

| 类型 | 实际类型 | 用途 |
|---|---|---|
| `u8` / `s8` / `u16` / `s16` | 8 / 16 位整数 | 框架基础类型只提供这些，没有 32 位；超时计时类型由 `FSM_TICK_TYPE` 决定 |

### 11.2 框架类型

| 类型 | 实际类型 | 用途 |
|---|---|---|
| `FSM_state_t` | `u8` | 状态 ID |
| `FSM_event_t` | `u8` | 事件 ID |
| `FSM_ret_t` | `u8` | 动作返回值 |
| `FSM_action_t` | `FSM_ret_t (*)(void *arg)` | 动作函数指针 |
| `FSM_tick_t` | `FSM_TICK_TYPE`（8051 默认 `u16`，其余平台默认 `unsigned long`） | tick 计数 |
| `FSM_tick_src_t` | `FSM_tick_t (*)(void)` | 时间源函数 |
| `FSM_trace_t` | `void (*)(const FSM_trace_info_t *)` | 追踪回调 |

---

## 第 12 章 调试追踪

默认关闭。需要看「状态是怎么跳的」，把 `fsm_platform.h` 里的 `FSM_DEBUG` 改成 `ENA`，然后注册一个回调。

### 12.1 注册追踪回调

```c
static void my_trace(const FSM_trace_info_t *info)
{
    uart_puts("[");    uart_put_dec(info->from);
    uart_puts(" --");  uart_put_hex(info->evt);
    uart_puts("--> "); uart_put_dec(info->to);
    uart_puts("]\r\n");
}

FSM_TRACE_SET(my_trace);    /* 注册；FSM_TRACE_SET(0) 取消追踪 */
```

`FSM_TRACE_SET` 在 `FSM_DEBUG == DIS` 时展开成空语句，所以这一行不用包 `#if`，开关只在 `fsm_platform.h` 改一处。回调函数本身也可以不包 `#if`：关掉追踪后没有任何代码引用它，包起来只是省 ROM。

### 12.2 回调字段

| 字段 | 类型 | 含义 |
|---|---|---|
| `sm` | `FSM_machine_t *` | 哪个实例（多实例时区分用） |
| `from` | `FSM_state_t` | 迁移前状态 |
| `to` | `FSM_state_t` | 迁移后状态 |
| `evt` | `FSM_event_t` | 触发这次迁移的事件号 |

### 12.3 三条约束

- **只在真的换了状态之后触发一次。** 事件没人处理、动作返回 `STAY`、`MOVE` 但目标是 `FSM_SAME_STATE`，这三种都不产生追踪。
- `evt` 是分辨「超时跳转」和「按键跳转」的唯一依据：

```
[TRACE] 1 --0xFC--> 0      ← 0xFC 是 FSM_EV_TIMEOUT，超时跳的
[TRACE] 1 --0x01--> 2      ← 0x01 是 EV_KEY，按键跳的
```

- `info` 在派发过程的栈上，回调一返回就失效，**不能存指针留着以后用**；也不要在回调里再调 `FSM_run`（会重入派发）。在回调里投递事件（`FSM_send_event`）是安全的，它只会留到下一轮处理。

---

## 第 13 章 表校验

默认关闭，跟追踪一起由 `FSM_DEBUG` 控制。它针对的是框架最根子上的毛病：**表写错了不会报错，只会行为不对**。打开之后，`FSM_init` 与 `FSM_timeout_attach` 末尾各自动校验一次，把「查不出来的错」变成一个错误码。

### 13.1 校验什么

`FSM_validate(sm, &row)` 只读扫描两张表，不执行动作、不改动实例：

| 错误码 | 含义 | 典型成因 |
|---|---|---|
| `FSM_VAL_OK` | 通过 | —— |
| `FSM_VAL_EMPTY_TABLE` | 转移表为空或没绑定 | `FSM_init` 传了 NULL 或 0 |
| `FSM_VAL_BAD_STATE` | 状态列或初始状态写成 `FSM_SAME_STATE` | 行首状态漏填；`FSM_init` 初值传错 |
| `FSM_VAL_DUP_RULE` | 同一 `(状态, 事件)` 出现两次 | 复制行没改事件号。`FSM_find` 只认第一条，后一条永远查不到 |
| `FSM_VAL_DEAD_RULE` | 转移行既不换状态、也没有动作 | 写了 `FSM_TRANS_NULL` 而目标是 `FSM_SAME_STATE` |
| `FSM_VAL_EDGE_NEXT` | ENTRY / EXIT 行的 `next_state` 不是 `FSM_SAME_STATE` | 手写表项时 `next_state` 没填 `FSM_SAME_STATE` |
| `FSM_VAL_EDGE_NO_ACTION` | ENTRY / EXIT 行没有动作 | 写成 `FSM_TRANS_ENTRY(st, 0)` |
| `FSM_VAL_LEVEL_NEXT` | 电平行的 `next_state` 不是 `FSM_SAME_STATE` | 电平行被写成了转移行 |
| `FSM_VAL_LEVEL_NO_ACTION` | 电平行没有动作 | 写成 `FSM_TRANS_LEVEL(st, 0)` |
| `FSM_VAL_TIMEOUT_DUP` | 超时表里同一状态登记两次 | 复制超时行没改状态 |
| `FSM_VAL_TIMEOUT_NO_ROW` | 登记了超时，转移表却没有对应的 `FSM_EV_TIMEOUT` 行 | 只填了 `FSM_TIMEOUT(st, n)`，忘了写到期后去哪 |

下面这些**不算错**，不要照着错误码去改表：

- 电平行允许同一状态写多条，每轮全部执行，所以不参与重复判定；
- `FSM_TIMEOUT(st, 0)` 表示该状态不限时，合法；
- 没在超时表里登记的状态不报错，它只是不参与超时。

### 13.2 怎么看结果

不用自己调 `FSM_validate`，初始化之后直接看两个全局变量：

```c
if (FSM_valid_err != FSM_VAL_OK)
{
    /* FSM_valid_row 是出错位置：表项类错误为转移表下标，
     * FSM_VAL_TIMEOUT_* 为超时表下标，无具体位置时为 FSM_VAL_NO_ROW */
    uart_printf("FSM table error %d at row %d\r\n",
                FSM_valid_err, FSM_valid_row);
}
```

最省事的用法是在 `app_fsm_init` 之后打个断点看一眼，或者用 LED / 串口把错误码吐出来。**多实例共用这两个变量，值以最后一次初始化的实例为准**——多个实例时，初始化完一个就看一个，别等全部初始化完再一起看。

### 13.3 时机与开销

- **自动调用**：`FSM_init` 末尾一次，`FSM_timeout_attach` 末尾再一次（超时表相关的两项只有绑定之后才查得到）。
- **只在 `FSM_DEBUG == ENA` 时存在**：`DIS` 时函数体、两个结果变量和两处调用整段被编掉，正常固件 ROM / RAM 零占用。
- 复杂度 O(n²)，但只在初始化跑一次，与主循环无关；表上百行也只是上电时多花一点时间。

---

# 附录 A 编写约定

本手册的组织规则，改手册时照此执行：

| 约定 | 内容 |
|---|---|
| 两个部分各管一件事 | 第一部分写**原理、用法、取舍**；第二部分写**签名、参数、返回值、副作用**。同一事实只在归属它的那一节出现，别处只写交叉引用 |
| 一个事实只住一处 | 判据：读者查「为什么这么设计」翻第一部分，查「这个参数是什么」翻第二部分。两边都写，就是两处将来会不一致 |
| 编号 | 部分 / 章 / 节三级，**跨部分连续编号**（第二部分从第 5 章接下去），便于跨章引用 |
| 每节写法 | 先给结论（一句话），再展开，最后用表格或代码收口；标题用名词短语，不带口号 |
| 术语固定 | 表项、转移行、边沿动作行、电平动作行、实例、上下文，全篇不改叫法 |
| 中英对称 | 两份手册的章、节一一对应，节数与标题含义相同，不各自增删内容 |
| 例子只写一遍 | 完整例子集中在第 2 章；后面引用它时只写片段，并注明出自第 2 章 |
