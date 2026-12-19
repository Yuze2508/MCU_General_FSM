/**
 * @file    fsm.h
 * @brief   有限状态机框架对外接口 / Public interface of the FSM framework
 *
 * @note    目标平台：8051（Keil C51 / SDCC）及任意 8/32 位 MCU，严格 C89。
 *          Targets: 8051 (Keil C51 / SDCC) and any 8/32-bit MCU; strict C89.
 *
 * @note    功能开关在 fsm_platform.h 中常驻定义，取值只有 ENA / DIS：
 *          Feature switches live in fsm_platform.h, values are ENA / DIS only:
 *          - FSM_USE_ENTRY_EXIT  进入/退出动作 / entry and exit actions
 *          - FSM_USE_TIMEOUT     状态超时     / state timeout
 *          - FSM_DEBUG           迁移追踪     / transition tracing
 *          三个宏始终有定义，判断一律写 #if (FSM_XXX == ENA)，不要用 #ifdef。
 *          Always test with #if (FSM_XXX == ENA); never use #ifdef.
 */

#ifndef FSM_H
#define FSM_H

#include "fsm_platform.h"

/**
 * @brief 基础整数类型 / Basic integer types
 *
 * C89 没有 <stdint.h>，故在此手动定义。
 * C89 has no <stdint.h>, so these are defined manually.
 */
typedef unsigned char   u8;
typedef signed char     s8;
typedef unsigned short  u16;
typedef signed short    s16;

/**
 * @brief 超时计时类型宽度 / Width of the timeout tick type
 *
 * 决定 FSM_tick_t 的实际类型，可在包含 fsm.h 之前用 -DFSM_TICK_TYPE=... 覆盖。
 * 8051 默认保持 16 位：32 位算术要靠库函数，代码量与耗时都会明显上升。
 * 其余平台默认 32 位，1ms 粒度下可表示约 49.7 天。
 * Decides the actual type of FSM_tick_t and can be overridden with
 * -DFSM_TICK_TYPE=... before including fsm.h. On 8051 the default stays 16-bit
 * because 32-bit arithmetic needs library calls, raising code size and run
 * time noticeably. Elsewhere the default is 32-bit, about 49.7 days at 1 ms.
 */
#ifndef FSM_TICK_TYPE
  #if defined(__C51__) || defined(SDCC)
    #define FSM_TICK_TYPE   u16
  #else
    #define FSM_TICK_TYPE   unsigned long
  #endif
#endif

/**
 * @brief 超时计时类型 / Timeout tick type
 *
 * 单位为一个 tick，物理时长由时间源的计数频率决定：时间源每 1ms 加 1，
 * 则 1 tick = 1ms。能表示的 tick 数由 FSM_tick_t 的类型宽度决定。
 * One tick is one unit of the time source; at 1 kHz, 1 tick = 1 ms.
 * How many ticks fit depends on the width of FSM_tick_t.
 */
typedef FSM_TICK_TYPE FSM_tick_t;

#if (FSM_USE_TIMEOUT == ENA)
/**
 * @brief 超时时间源函数类型 / Time source function type
 *
 * 框架自身不产生时间：调用方注册一个“读计数”的函数，框架自行读取当前值，
 * 再与进入状态时的值求差，据此判断是否到期（见 FSM_run）。
 * The framework does not generate time. The caller registers a counter
 * reader; the framework samples it and compares samples (see FSM_run).
 *
 * 对时间源的约定 / Contract of the time source:
 *   - 返回自由运行的计数，起点任意，框架只关心两次读数之差。
 *     Free-running counter, arbitrary origin; only differences matter.
 *   - 允许回绕：内部用无符号减法求差，计数回绕到零也不会算错。
 *     Wrapping is allowed; unsigned subtraction keeps the difference correct.
 *   - 会被主循环频繁调用，必须短小、无阻塞，通常只是读一个变量。
 *     Called often from the main loop; must be short and non-blocking.
 *   - 若计数在中断中累加，读取若不能单次完成（例如 8051 上的 16 位要读两次）
 *     需自行保证原子性，例如读取期间短暂关闭该中断，避免读到半新半旧的组合。
 *     If updated in an ISR, a read that needs more than one access (a 16-bit
 *     read takes two on 8051) must be made atomic, e.g. by briefly disabling
 *     that interrupt, so no half-old half-new value is assembled.
 *
 * @return 当前 tick 计数 / current tick count
 */
typedef FSM_tick_t (*FSM_tick_src_t)(void);
#endif

/** @brief 状态 ID，合法范围 0~254，0xFF 由 FSM_SAME_STATE 占用 / State ID, 0..254; 0xFF is reserved */
typedef u8 FSM_state_t;

/** @brief 事件 ID / Event ID */
typedef u8 FSM_event_t;

/** @brief 动作函数返回值 / Action return value */
typedef u8 FSM_ret_t;

/** @brief 动作函数指针类型 / Action function pointer type */
typedef FSM_ret_t (*FSM_action_t)(void *arg);

/**
 * @brief 动作函数的声明与定义 / Declaration and definition of an action
 *
 * 签名只在此处写一次，声明处与定义处都用宏，两边不会写得不一致。
 * The signature is written once here; use these macros at both the declaration
 * and the definition site so the two can never drift apart.
 *
 * 用法 / Usage:
 *     FSM_ACT_PROTO(act_led_on);        头文件里声明 / declare in the header
 *     FSM_ACT_DEF(act_led_on) { ... }   .c 里定义 / define in the .c file
 */
#define FSM_ACT_PROTO(name)   FSM_ret_t (name)(void *arg)
#define FSM_ACT_DEF(name)     FSM_ret_t (name)(void *arg)

/**
 * @brief 状态转移表条目 / State transition table entry
 */
typedef struct {
    FSM_state_t  state;       /**< 当前状态 / Current state */
    FSM_event_t  event;       /**< 触发事件 / Triggering event */
    FSM_state_t  next_state;  /**< 目标状态；FSM_SAME_STATE 表示不转移 / Next state; FSM_SAME_STATE = no transition */
    FSM_action_t action;      /**< 动作函数；NULL 时按 next_state 决定是否转移 / Action; when NULL the transition follows next_state */
} FSM_trans_t;

/**
 * @brief 状态超时表条目 / State timeout table entry
 *
 * 表示某状态在无新事件时允许停留的 tick 数。到期后框架以合成事件
 * FSM_EV_TIMEOUT 走一次普通 dispatch，因此超时的转移与动作照常写在主转移表里。
 * Max ticks a state may stay without a new event. On expiry the framework
 * dispatches the synthetic event FSM_EV_TIMEOUT like any other event, so the
 * timeout transition is declared in the main transition table.
 *
 * ticks 为 0 表示该状态不设超时。/ ticks == 0 disables the timeout.
 */
typedef struct {
    FSM_state_t state;  /**< 状态 ID / State ID */
    FSM_tick_t  ticks;  /**< 允许停留的 tick 数，0 表示不限 / Max ticks, 0 = unlimited */
} FSM_timeout_t;

/** @brief 前向声明，供追踪信息结构体引用实例指针 / Forward declaration for the trace info struct */
struct FSM_machine_t;

/**
 * @brief 一次状态迁移的追踪信息 / Information about one transition
 *
 * 采用“结构体 + 单指针”而非多个参数，原因是 C51 通过函数指针的
 * 间接调用只能在寄存器中传参，参数个数受限；合并为一个指针参数
 * 可避免该限制，且将来新增字段无需修改回调签名。
 * A single pointer argument is used because C51 indirect calls may only pass
 * arguments in registers, which limits the argument count. Merging the fields
 * into one pointer also avoids that limit, and new members added later never
 * change the callback signature.
 */
typedef struct {
    struct FSM_machine_t *sm;    /**< 实例指针，多实例时可区分来源 / Machine instance */
    FSM_state_t           from;  /**< 迁移前状态 / State before the transition */
    FSM_event_t           evt;   /**< 触发本次迁移的事件 / Event that triggered it */
    FSM_state_t           to;    /**< 迁移后状态 / State after the transition */
} FSM_trace_info_t;

/**
 * @brief 迁移追踪回调 / Transition trace callback
 *
 * 仅在 FSM_DEBUG == ENA 时生效；只接收一个指针参数，以兼容 C51 间接调用限制。
 * Active only when FSM_DEBUG == ENA; one pointer argument for C51 compatibility.
 */
typedef void (*FSM_trace_t)(const FSM_trace_info_t *info);

/**
 * @brief 状态机实例 / State machine instance
 *
 * 所有运行状态都保存在该结构体中，框架不使用其他全局可变状态，因此同一份
 * 代码可创建多个互相独立的实例。
 * All runtime state lives here; the framework keeps no other mutable globals,
 * so multiple independent instances can coexist.
 */
typedef struct FSM_machine_t {
    FSM_state_t                    current_state;     /**< 当前状态 / Current state */
    const FSM_trans_t FSM_ROM_PTR *trans_table;       /**< 状态表，位于只读常量区 / Transition table in ROM */
    u8                             table_size;        /**< 表项数量 1~255 / Number of table entries, 1..255 */
    void FSM_DATA_PTR             *user_data;         /**< 用户私有数据指针 / User data pointer */
    FSM_event_t                    pending_event;     /**< 待处理事件；FSM_EV_NONE 表示无 / Pending event; FSM_EV_NONE = none */
    void FSM_DATA_PTR             *pending_arg;       /**< 待处理事件的参数 / Argument of the pending event */
#if (FSM_USE_TIMEOUT == ENA)
    const FSM_timeout_t FSM_ROM_PTR *timeout_table;     /**< 超时表，NULL 表示未绑定 / Timeout table, NULL = not bound */
    u8                               timeout_table_size;/**< 超时表项数 / Number of timeout entries */
    FSM_tick_t                       timeout_limit;    /**< 当前状态超时值，0 表示不限 / Current limit, 0 = unlimited */
    FSM_tick_t                       timeout_mark;     /**< 计时游标，也是唯一的“上次读数”：进入状态时写入，
                                                        *   事件已处理但未换状态时刷新为当前值，于是有操作就
                                                        *   重新计时；已过 tick = now - mark（无符号减法，回绕安全）。
                                                        *   Time cursor, the only stored sample: set on state entry
                                                        *   and refreshed when an event is handled without a state
                                                        *   change. Elapsed = now - mark (unsigned, wrap-safe). */
    FSM_tick_src_t                   tick_src;         /**< 时间源函数，NULL 表示未注册 / Time source, NULL = none */
#endif
} FSM_machine_t;

/**
 * @brief 定义一个状态机实例 / Define a state machine instance
 *
 * 展开为 static FSM_machine_t FSM_RAM name：存放区由平台头文件决定，C51 落在
 * xdata，ARM/GCC 就是普通静态区。把「实例该放哪个存储区」这件平台相关的事从
 * 用户代码里拿掉，同一份 main.c 可同时在 8051 与 Cortex-M 上编译。
 * Expands to static FSM_machine_t FSM_RAM name. The storage area comes from the
 * platform header: xdata on C51, a plain static on ARM/GCC. This keeps the
 * platform-specific part out of user code, so one main.c builds on both.
 *
 * @note 宏本身不含分号，用法与普通声明一致 / No semicolon inside the macro:
 *       FSM_MACHINE_DEF(sm);    ->    static FSM_machine_t xdata sm;
 * @note 需要跨文件可见时不用本宏，另行写 extern 声明。
 *       For cross-file visibility declare the instance with extern instead.
 */
#define FSM_MACHINE_DEF(name)   static FSM_machine_t FSM_RAM name

/**
 * @brief 动作返回值 / Action return values
 *
 * @note 返回值与表项 next_state 的优先级 / Priority over the table's next_state:
 *       动作的返回值比表里写好的 next_state 更高。返回 FSM_RET_STAY 会**否决**
 *       表里的 next_state，状态原地不动（只重启超时计时）；返回 FSM_RET_MOVE
 *       时才按 next_state 真正转移。
 *       The action's return value outranks the table's next_state. FSM_RET_STAY
 *       **vetoes** the written next_state and keeps the state (only the timeout
 *       restarts); FSM_RET_MOVE follows next_state and really transitions.
 * @note 为什么两个名字故意长得不像 / Why the two names are deliberately unlike:
 *       STAY 与 MOVE 作用相反，若名字相近（旧版 TRANSIT / HANDLED 只差几个
 *       字母），一眼扫过极易误读，症状是「动作返回了 STAY，状态永远卡在原
 *       地」。所以这里刻意用 MOVE（走）/ STAY（留）这两个互不相似的词。
 *       STAY and MOVE do opposite things; with look-alike names (the old
 *       TRANSIT / HANDLED) a glance could easily misread one for the other,
 *       whose symptom is "the action returned STAY and the state never left".
 *       MOVE (go) and STAY (stay) are therefore chosen to look unlike.
 * @note C89 中枚举常量的类型为 int，赋给 FSM_ret_t(u8) 属合法的隐式转换，无需强转。
 *       In C89 enum constants have type int; assigning to FSM_ret_t (u8) is a
 *       legal implicit conversion and needs no cast.
 */
enum FSM_ret_val {
    FSM_RET_MOVE      = 0,   /**< 动作成功，按表项 next_state 转移 / Success, follow next_state.
                              *   表项 next_state 写 FSM_SAME_STATE 时不换状态，但超时
                              *   计时仍会重启。With FSM_SAME_STATE no transition, but
                              *   the timeout is still restarted. */
    FSM_RET_STAY      = 1,   /**< 事件已处理，否决 next_state，留在当前状态 /
                              *   Handled; vetoes next_state, stays in current state */
    FSM_RET_UNHANDLED = 2    /**< 无匹配表项或动作声明不处理 / No match or action declined */
};

/** @brief 特殊状态值 / Special state values */
enum FSM_state_val {
    FSM_SAME_STATE = 0xFF    /**< 表示不改变状态，合法状态 ID 为 0~254 / No state change; valid IDs are 0..254 */
};

/**
 * @brief 框架保留事件 ID / Reserved event IDs
 *
 * FSM_EV_NONE 值为 0，表示“当前没有待处理事件”，同时用作电平动作表项的事件
 * 标记：事件列为 FSM_EV_NONE 的表项不参与事件派发，而是由 FSM_run 每轮对
 * 当前状态执行一次。业务事件请从 0x01 开始，用 FSM_send_event 投递。
 * FSM_EV_ENTRY 与 FSM_EV_EXIT 仅在 FSM_USE_ENTRY_EXIT == ENA 时使用，
 * FSM_EV_TIMEOUT 仅在 FSM_USE_TIMEOUT == ENA 时使用；0xFC~0xFF 均保留。
 * FSM_EV_NONE (0) means "no pending event" and also marks level-action
 * entries, which FSM_run executes once per cycle for the current state. User
 * events start at 0x01 and are posted with FSM_send_event. FSM_EV_ENTRY /
 * FSM_EV_EXIT are used only with FSM_USE_ENTRY_EXIT, FSM_EV_TIMEOUT only with
 * FSM_USE_TIMEOUT.
 */
enum FSM_evt_val {
    FSM_EV_NONE    = 0x00,   /**< 无事件；电平动作表项的事件值 / No event; level-action marker */
    FSM_EV_TIMEOUT = 0xFC,   /**< 状态停留超时 / State timeout */
    FSM_EV_ENTRY   = 0xFD,   /**< 进入某状态 / Enter a state */
    FSM_EV_EXIT    = 0xFE    /**< 离开某状态 / Leave a state */
};
/* ---- 核心 API / Core API ---- */

/**
 * @brief 初始化状态机 / Initialize a state machine
 *
 * 设置初始状态、绑定状态表与用户数据指针，表必须位于只读常量区。
 * Sets the initial state and binds the transition table (must be in ROM)
 * together with the user data pointer.
 *
 * @param sm            实例指针 / machine instance
 * @param initial_state 初始状态 / initial state
 * @param table         状态表，必须位于常量区 / transition table in ROM
 * @param table_size    表项数量 / number of entries
 * @param user_data     用户数据指针 / user data pointer
 *
 * @note 开启 FSM_USE_ENTRY_EXIT 时，本函数会为初始状态派发一次 FSM_EV_ENTRY，
 *       其 arg 为传入的 user_data 而非 NULL。
 *       With FSM_USE_ENTRY_EXIT the initial state receives one FSM_EV_ENTRY
 *       dispatch whose arg is user_data, not NULL.
 * @note 开启 FSM_USE_TIMEOUT 时，本函数会清零超时字段、解绑超时表并注销
 *       时间源，因此 FSM_timeout_attach / FSM_tick_source_attach 必须在
 *       FSM_init 之后调用。
 *       With FSM_USE_TIMEOUT this function clears the timeout fields and
 *       detaches the timeout table and time source, so both attach calls
 *       must follow FSM_init.
 */
void FSM_init(FSM_machine_t *sm,
              FSM_state_t initial_state,
              const FSM_trans_t FSM_ROM_PTR *table,
              u8 table_size,
              void FSM_DATA_PTR *user_data);

/**
 * @brief 投递一个事件 / Post an event
 *
 * 只把事件登记到实例的待处理槽中，不查表、不执行动作、不改状态；真正的
 * 派发发生在下一次 FSM_run。因此可以在动作函数里安全地投递后续事件：
 * 既不递归派发，也不会打乱本轮的执行顺序。
 * Only records the event in the instance's pending slot; no lookup, no action
 * and no state change happen here. Dispatch occurs on the next FSM_run, so
 * actions may safely post follow-up events.
 *
 * @param sm    实例指针 / machine instance
 * @param event 事件 ID，取值 0x01~0xFB；传 FSM_EV_NONE 无任何效果
 *              event ID in 0x01..0xFB; FSM_EV_NONE has no effect
 * @param arg   传给动作函数的参数；传 NULL 时改用 user_data
 *              argument passed to the action; NULL falls back to user_data
 * @return 1 = 已登记；0 = 已有事件尚未处理，本次被忽略
 *         1 = queued; 0 = a previous event is still pending, ignored
 *
 * @note 若本函数在中断中调用、而 FSM_run 在主循环调用，则「判断槽位 + 写入
 *       槽位」不是原子操作：两步之间被中断打断可能丢事件或写入半新半旧的
 *       参数。请用临界区保护，或在中断里关中断后调用。
 *       If this may run in an ISR while FSM_run runs in the main loop, the
 *       check-and-set on the slot is not atomic. Guard it with a critical
 *       section or disable interrupts around the call.
 */
u8 FSM_send_event(FSM_machine_t *sm, FSM_event_t event, void *arg);

/**
 * @brief 投递一个不带参数的事件 / Post an event without an argument
 *
 * FSM_send_event 的简写：arg 传 NULL，动作里收到的就是 user_data。
 * Shorthand for FSM_send_event with a NULL argument, so the action receives
 * user_data.
 */
#define FSM_post(sm, evt)   FSM_send_event((sm), (evt), (void *)0)

/**
 * @brief 查询当前状态 / Query the current state
 * @param sm 实例指针 / machine instance
 * @return 当前状态 ID / current state ID
 */
FSM_state_t FSM_current_state(const FSM_machine_t *sm);

/**
 * @brief 主机函数：运转一次状态机 / Host function: run one FSM cycle
 *
 * 主循环里每轮调用一次即可，内部按顺序完成三件事：
 *   ① 有 FSM_send_event 投递的待处理事件时，派发该事件（转移动作的返回值
 *      决定是否换状态）；每轮最多处理一个事件；
 *   ② 推进超时计时，到期则以 FSM_EV_TIMEOUT 再派发一次；
 *   ③ 执行当前状态的电平动作：表中 event 为 FSM_EV_NONE 且属于当前状态的
 *      表项，每轮调用一次，返回值被忽略。
 * Call once per main-loop iteration: dispatch the pending event (if any),
 * advance the timeout, then run the level actions of the current state.
 *
 * @note 事件在动作函数里投递（FSM_send_event）时会留到下一轮处理，因此
 *       「动作内更新状态、下一轮才执行新状态动作」是自然结果，不会递归派发。
 *       Events posted inside an action are handled on the next cycle, so a
 *       state updated inside an action takes effect on the next cycle.
 * @note 电平动作的返回值被忽略，也不影响超时计时，否则每轮返回 STAY 会让
 *       超时永不触发。
 *       Level action return values are ignored and never reset the timeout.
 * @note 超时功能关闭（FSM_USE_TIMEOUT == DIS）时自动跳过第 ② 步。
 *       Step ② is skipped when FSM_USE_TIMEOUT == DIS.
 *
 * @param sm 实例指针 / machine instance
 *
 * @note 超时动作、电平动作、进入/退出动作收到的 arg 一律是 sm->user_data，
 *       即 FSM_init 传入的上下文指针；只有「转移动作」拿到的是待处理事件在
 *       FSM_send_event 投递时携带的参数。因此进入/退出动作里可以放心把 arg
 *       当作上下文结构体指针使用。
 *       Timeout, level and entry/exit actions always receive sm->user_data, the
 *       context pointer given to FSM_init; only the transition action receives
 *       the argument carried by the pending event. Entry/exit actions may thus
 *       treat arg as the context struct pointer without any doubt.
 * @return 本轮事件或超时事件的派发结果；都没触发时返回 FSM_RET_UNHANDLED
 *         dispatch result of the event or timeout, else FSM_RET_UNHANDLED
 */
FSM_ret_t FSM_run(FSM_machine_t *sm);

#if (FSM_DEBUG == ENA)
/* ---- 表校验 / Table validation ---- */

/**
 * @brief 表校验结果 / Table validation results
 *
 * 这些错误都不会崩溃、不会报错，只会让行为不对，所以由本函数在启动时一次
 * 性扫出来。None of these errors crashes or warns; they merely misbehave, which
 * is why this function scans for them once at start-up.
 */
enum FSM_validate_err {
    FSM_VAL_OK              = 0,   /**< 通过 / Passed */
    FSM_VAL_EMPTY_TABLE     = 1,   /**< 转移表为空或未绑定 / table NULL or table_size 0 */
    FSM_VAL_BAD_STATE       = 2,   /**< 状态列或初始状态写成 FSM_SAME_STATE /
                                    *   state column or initial state is FSM_SAME_STATE */
    FSM_VAL_DUP_RULE        = 3,   /**< 同一 (状态, 事件) 出现两次，后一条永远查不到 /
                                    *   duplicate (state, event); the later row never matches */
    FSM_VAL_DEAD_RULE       = 4,   /**< 转移行的 next_state 为 SAME_STATE 且动作为 NULL，
                                    *   这一行什么也不做 / transition row with SAME_STATE and
                                    *   NULL action: it does nothing at all */
    FSM_VAL_EDGE_NEXT       = 5,   /**< ENTRY/EXIT 行的 next_state 不为 SAME_STATE /
                                    *   ENTRY/EXIT row with a next_state */
    FSM_VAL_EDGE_NO_ACTION  = 6,   /**< ENTRY/EXIT 行没有动作 / ENTRY/EXIT row without action */
    FSM_VAL_LEVEL_NEXT      = 7,   /**< 电平行的 next_state 不为 SAME_STATE /
                                    *   level row with a next_state */
    FSM_VAL_LEVEL_NO_ACTION = 8,   /**< 电平行没有动作 / level row without action */
    FSM_VAL_TIMEOUT_DUP     = 9,   /**< 超时表重复登记同一状态 / duplicate state in timeout table */
    FSM_VAL_TIMEOUT_NO_ROW  = 10,  /**< 超时表登记了某状态，转移表却没有对应的
                                    *   FSM_EV_TIMEOUT 行，到期后什么都不会发生 /
                                    *   timeout registered but no FSM_EV_TIMEOUT row, so
                                    *   expiry does nothing */
    FSM_VAL_NO_ROW          = 0xFF /**< 无具体出错位置 / no specific offending row */
};

/**
 * @brief 校验状态表与超时表 / Validate the transition and timeout tables
 *
 * 纯静态扫描：不执行动作、不改变实例状态，只在初始化阶段调用一次。检查项
 * 见 FSM_validate_err，逐条都是「写错了也不会报错、只会行为不对」的那类。
 * Pure static scan: runs no action and leaves the instance untouched. Call once
 * at start-up. The checks are listed in FSM_validate_err and are exactly the
 * kind that never warn but silently misbehave.
 *
 * @param sm      实例指针，必须已绑定转移表 / instance with a bound table
 * @param bad_row 出错位置：表项类错误为转移表下标，FSM_VAL_TIMEOUT_* 为超时表
 *                下标，无具体位置时为 FSM_VAL_NO_ROW；传 NULL 表示不关心
 *                Offending index: transition-table index, or timeout-table
 *                index for FSM_VAL_TIMEOUT_*; FSM_VAL_NO_ROW when not
 *                applicable. NULL means "not interested".
 * @return FSM_VAL_OK 表示表自洽，否则为 FSM_validate_err 之一
 *         FSM_VAL_OK when the tables are consistent, else a FSM_validate_err
 *
 * @note 超时表相关检查需要先绑定超时表，因此本函数在 FSM_init 与
 *       FSM_timeout_attach 末尾各自动调用一次，结果写入 FSM_valid_err /
 *       FSM_valid_row，调试时直接查看这两个变量即可，不必手工调用。
 *       The timeout checks need a bound timeout table, so this function is
 *       called automatically at the end of FSM_init and FSM_timeout_attach and
 *       stores its result in FSM_valid_err / FSM_valid_row. Inspecting those
 *       two variables is enough; no manual call is required.
 * @note 多实例共用这两个结果变量，以最后一次初始化的实例为准。
 *       The two result variables are shared, so they reflect the instance
 *       initialized last.
 */
u8 FSM_validate(const FSM_machine_t *sm, u8 *bad_row);

/** @brief 最近一次校验的错误码 / Error code of the latest validation run */
extern u8 FSM_valid_err;
/** @brief 最近一次校验的出错位置 / Offending row of the latest validation run */
extern u8 FSM_valid_row;
#endif

#if (FSM_USE_TIMEOUT == ENA)
/* ---- 超时 API / Timeout API ---- */

/**
 * @brief 绑定状态超时表 / Bind the state timeout table
 *
 * 必须在 FSM_init 之后调用；绑定后立即按当前状态重新计时。table 为 NULL
 * 或 table_size 为 0 表示不启用超时。
 * Must be called after FSM_init. Timing restarts for the current state
 * immediately. A NULL table or zero size disables the timeout.
 *
 * @param sm         实例指针 / machine instance
 * @param table      超时表，位于常量区 / timeout table in ROM
 * @param table_size 表项数量 / number of entries
 */
void FSM_timeout_attach(FSM_machine_t *sm,
                        const FSM_timeout_t FSM_ROM_PTR *table,
                        u8 table_size);

/**
 * @brief 只重置计时游标 / Reset the timing cursor only
 *
 * 把游标置为时间源当前读数，**不**重新查表求超时上限，因此当前状态的
 * 超时值与旧状态不同时，上限仍是旧值。需要重算请用
 * FSM_timeout_on_state_change。框架内部只在「事件已处理但未换状态」时
 * 调用本函数，那时上限本来就不用变。
 * Sets the cursor to the current reading without re-looking-up the limit.
 * Use FSM_timeout_on_state_change when the limit must be refreshed. The
 * framework itself calls this only when an event was handled without a state
 * change, where the limit does not change.
 *
 * @param sm 实例指针 / machine instance
 */
void FSM_timeout_restart(FSM_machine_t *sm);

/**
 * @brief 重算超时上限并重新计时 / Reload the limit and restart timing
 *
 * 按当前状态查超时表更新上限，再重置游标。状态切换、绑定超时表、注册
 * 时间源三处会自动调用；自己改过 current_state 之后也应调一次。
 * Looks the limit up for the current state, then resets the cursor. Called
 * automatically on a state change and when binding the table or the time
 * source; call it manually after changing current_state yourself.
 *
 * @param sm 实例指针 / machine instance
 */
void FSM_timeout_on_state_change(FSM_machine_t *sm);

/**
 * @brief 注册时间源函数 / Register the time source
 *
 * 必须在 FSM_init 之后调用；src 为 NULL 表示注销。注册时以时间源当前读数
 * 为基准，避免首次求差时把开机至今整段算进超时。
 * Must be called after FSM_init; NULL unregisters. The current reading is
 * taken as the baseline so the first comparison does not count uptime.
 *
 * @param sm  实例指针 / machine instance
 * @param src 时间源函数 / time source function
 */
void FSM_tick_source_attach(FSM_machine_t *sm, FSM_tick_src_t src);

#endif

/* ---- 表定义辅助宏 / Table helper macros ---- */

/**
 * @brief 定义一条状态转移表项 / Declare one transition entry
 *
 * 三类表项共用一个宏，靠 event 列区分：
 *   - event 为业务事件或 FSM_EV_TIMEOUT：转移，action 的返回值决定是否换状态；
 *   - event 为 FSM_EV_ENTRY / FSM_EV_EXIT：边沿动作，next 写 FSM_SAME_STATE；
 *   - event 为 FSM_EV_NONE：电平动作，next 写 FSM_SAME_STATE，每轮执行一次。
 * One macro covers three kinds of entry, told apart by the event column: a
 * business event or FSM_EV_TIMEOUT transitions; FSM_EV_ENTRY / FSM_EV_EXIT are
 * edge actions; FSM_EV_NONE is a level action run once per cycle. Edge and
 * level entries must use FSM_SAME_STATE as next.
 */
#define FSM_TRANS(state, event, next, action) \
    { (state), (event), (next), (action) }

/**
 * @brief 转移表表项的简写 / Shorthands for the transition-table entries
 *
 * 四个简写都以 FSM_TRANS_ 开头，表示它们都是 FSM_TRANS 的特化：
 *   - FSM_TRANS_NULL：转移行，把 action 填成 0，即「不执行动作」；
 *   - FSM_TRANS_ENTRY / FSM_TRANS_EXIT / FSM_TRANS_LEVEL：动作行，把 event、
 *     next 两列填死，省掉最容易写错的两处（next 写错会跳到 0xFF 状态，
 *     event 写成业务事件号会把电平动作行变成一次性转移行）。
 * 带动作的转移没有简写，直接写 FSM_TRANS；超时表用 FSM_TIMEOUT，不属于这个家族。
 * All four shorthands share the FSM_TRANS_ prefix and specialise FSM_TRANS:
 * FSM_TRANS_NULL fills action with 0 (no action); FSM_TRANS_ENTRY /
 * FSM_TRANS_EXIT / FSM_TRANS_LEVEL pin down the event and next columns,
 * removing the two error-prone spots. A transition with an action has no
 * shorthand - write FSM_TRANS directly. Timeout entries use FSM_TIMEOUT and
 * are not part of this family.
 */
#define FSM_TRANS_NULL(state, event, next)  FSM_TRANS((state), (event), (next), 0)
#define FSM_TRANS_ENTRY(state, action)      FSM_TRANS((state), FSM_EV_ENTRY, FSM_SAME_STATE, (action))
#define FSM_TRANS_EXIT(state, action)       FSM_TRANS((state), FSM_EV_EXIT, FSM_SAME_STATE, (action))
#define FSM_TRANS_LEVEL(state, action)      FSM_TRANS((state), FSM_EV_NONE, FSM_SAME_STATE, (action))

/** @brief 定义一条超时表项，仅在 FSM_USE_TIMEOUT == ENA 时使用 / Declare one timeout entry */
#define FSM_TIMEOUT(state, ticks) \
    { (state), (ticks) }

/** @brief 用 sizeof 求表长并统一转换为 u8 / Table length via sizeof, cast to u8 */
#define FSM_TABLE_SIZE(tbl)  ((u8)(sizeof(tbl) / sizeof((tbl)[0])))

/* ---- 便利宏 / Convenience macros ---- */

/**
 * @brief 强制跳转 / Force a state change
 *
 * 直接改写 current_state，不做表查找、不触发进入/退出动作；下一次 FSM_run
 * 就按新状态执行电平动作。可以在动作函数内安全使用，用来实现「动作里更新
 * 状态、但本轮不执行新状态动作」的效果。
 * 开启 FSM_USE_TIMEOUT 时同时按新状态重算超时上限并重新计时，逗号表达式
 * 结果为 void，只能作语句使用。
 * Rewrites current_state directly: no table lookup and no entry/exit actions;
 * the next FSM_run runs the level actions of the new state. Safe inside an
 * action. With FSM_USE_TIMEOUT it also reloads the limit of the new state and
 * restarts timing; the comma expression yields void, so use it as a statement.
 */
#if (FSM_USE_TIMEOUT == ENA)
  #define FSM_goto(sm, st)  ((sm)->current_state = (st), FSM_timeout_on_state_change(sm))
#else
  #define FSM_goto(sm, st)  ((sm)->current_state = (st))
#endif

/**
 * @brief 调试追踪回调变量 / Debug trace callback variable
 *
 * 声明无条件存在，extern 声明不产生代码或数据，零成本。定义在 fsm.c 中，
 * 且仅当 FSM_DEBUG == ENA 时生成；由于开关在 fsm_platform.h 中常驻定义，
 * 所有编译单元看到的取值必然一致。
 * The declaration is unconditional and costs nothing. The definition lives in
 * fsm.c and exists only when FSM_DEBUG == ENA; the switch is defined in
 * fsm_platform.h, so every translation unit sees the same value.
 *
 * @note 注册与注销统一走下面的 FSM_TRACE_SET，调用处不必写 #if；回调函数可以
 *       一直保留，FSM_DEBUG == DIS 时没人引用它，包不包 #if 都不影响链接，包起
 *       来只是省 ROM。
 *       Register and clear through FSM_TRACE_SET below, so call sites need no
 *       #if; the callback may stay in place — nothing references it with DIS,
 *       so wrapping it is optional and only saves ROM.
 */
extern FSM_trace_t FSM_trace;

/**
 * @brief 注册或注销追踪回调 / Register or clear the trace callback
 *
 * FSM_DEBUG == ENA 时展开为赋值，DIS 时展开为空语句；调用处不必再写 #if，
 * 关闭追踪只改 fsm_platform.h 一处。
 * Expands to an assignment with ENA and to an empty statement with DIS, so
 * call sites need no #if; disabling tracing touches fsm_platform.h only.
 */
#if (FSM_DEBUG == ENA)
  #define FSM_TRACE_SET(fn)   (FSM_trace = (fn))
#else
  #define FSM_TRACE_SET(fn)   do { } while (0)
#endif

#endif /* FSM_H */
