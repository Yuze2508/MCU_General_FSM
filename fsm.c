/**
 * @file    fsm.c
 * @brief   有限状态机框架实现 / Implementation of the FSM framework
 *
 * @note 纯 C89：仅用块注释，无动态内存，除调试回调外无全局可变状态。
 *       Strict C89: block comments only, no dynamic memory, and no mutable
 *       globals other than the debug trace callback.
 */

#include "fsm.h"

#if (FSM_DEBUG == ENA)
/**
 * @brief 调试追踪回调变量 / Debug trace callback variable
 *
 * 初值为 NULL；用 FSM_TRACE_SET(my_trace) 注册，传 NULL 即注销，未注册时不
 * 产生输出。
 * Initial value is NULL; register with FSM_TRACE_SET(my_trace) and pass NULL to
 * clear it. While NULL nothing is printed.
 */
FSM_trace_t FSM_trace = (FSM_trace_t)0;
#endif

#if (FSM_USE_ENTRY_EXIT == ENA)
/** @brief 前向声明：FSM_init 位于文件前部但会调用 FSM_fire / Forward declaration */
static void FSM_fire(FSM_machine_t *sm,
                     FSM_state_t st,
                     FSM_event_t evt,
                     void *arg);
#endif

#if (FSM_USE_TIMEOUT == ENA)
/** @brief 前向声明：FSM_init / FSM_dispatch 会调用 FSM_timeout_restart / Forward declaration */
void FSM_timeout_restart(FSM_machine_t *sm);
void FSM_timeout_on_state_change(FSM_machine_t *sm);

/** @brief 前向声明：FSM_run 位于文件后部但会调用 FSM_tick / Forward declaration */
static FSM_ret_t FSM_tick(FSM_machine_t *sm, void *arg);
#endif

/**
 * @brief 线性查找一条转移表项 / Find a transition entry by linear scan
 *
 * @param sm  实例指针 / machine instance
 * @param st  当前状态 / current state
 * @param evt 事件 ID / event ID
 * @return 首个匹配表项的地址，无匹配返回 NULL / first match, or NULL
 *
 * @note 无 static 局部变量、不依赖全局状态，多实例并发使用安全。
 *       No static locals and no global state, so concurrent instances are safe.
 */
static const FSM_trans_t FSM_ROM_PTR *FSM_find(FSM_machine_t *sm,
                                               FSM_state_t st,
                                               FSM_event_t evt)
{
    const FSM_trans_t FSM_ROM_PTR *p;
    u8 n;

    p = sm->trans_table;
    n = sm->table_size;
    while (n)
    {
        n--;
        if ((p->state == st) && (p->event == evt))
        {
            return p;
        }
        p++;
    }
    return (const FSM_trans_t FSM_ROM_PTR *)0;
}

/**
 * @brief 初始化状态机 / Initialize a state machine
 *
 * 详见 fsm.h 中的接口说明。/ See the declaration in fsm.h for details.
 */
void FSM_init(FSM_machine_t *sm,
              FSM_state_t initial_state,
              const FSM_trans_t FSM_ROM_PTR *table,
              u8 table_size,
              void FSM_DATA_PTR *user_data)
{
    sm->current_state = initial_state;
    sm->trans_table   = table;
    sm->table_size    = table_size;
    sm->user_data     = user_data;

    /* 待处理槽初始为空，避免上电后先派发一个垃圾事件 / clear the pending slot */
    sm->pending_event = FSM_EV_NONE;
    sm->pending_arg   = (void FSM_DATA_PTR *)0;

#if (FSM_USE_TIMEOUT == ENA)
    /* 清零超时字段并解绑超时表、注销时间源：两者都必须在 init 之后绑定 */
    sm->timeout_table      = (const FSM_timeout_t FSM_ROM_PTR *)0;
    sm->timeout_table_size = 0;
    sm->timeout_limit      = 0;
    sm->timeout_mark       = 0;
    sm->tick_src           = (FSM_tick_src_t)0;
#endif

#if (FSM_USE_ENTRY_EXIT == ENA)
    /* 初始状态的进入动作：arg 直接传 user_data，便于动作函数取用上下文。
     * FSM_init 是唯一的初始化入口，所以初始状态必然收到一次进入动作。 */
    FSM_fire(sm, initial_state, FSM_EV_ENTRY, sm->user_data);
#endif
}

/**
 * @brief 事件分发 / Dispatch an event
 *
 * 内部函数：只由 FSM_run 与 FSM_tick 调用。查找「当前状态 + evt」匹配的
 * 表项，执行动作，再按返回值决定是否转移。
 * Internal: called only by FSM_run and FSM_tick. Looks up the entry matching
 * (current_state, evt), runs the action and decides from its return value
 * whether to change state.
 */
static FSM_ret_t FSM_dispatch(FSM_machine_t *sm, FSM_event_t evt, void *arg)
{
    const FSM_trans_t FSM_ROM_PTR *t;
    FSM_ret_t ret;

    t = FSM_find(sm, sm->current_state, evt);
    if (t == (const FSM_trans_t FSM_ROM_PTR *)0)
    {
        return FSM_RET_UNHANDLED;
    }

    if (t->action != (FSM_action_t)0)
    {
        ret = t->action(arg);
    }
    else
    {
        /* NULL 动作：next 不是 SAME 时无条件转移，否则只吞掉事件 */
        ret = (t->next_state != FSM_SAME_STATE) ? FSM_RET_TRANSIT
                                                 : FSM_RET_HANDLED;
    }

    if ((ret == FSM_RET_TRANSIT) && (t->next_state != FSM_SAME_STATE))
    {
        FSM_state_t old_state;
        FSM_state_t new_state;

        old_state = sm->current_state;
        new_state = t->next_state;

#if (FSM_USE_ENTRY_EXIT == ENA)
        FSM_fire(sm, old_state, FSM_EV_EXIT, arg);   /* 退出旧状态 / leave old state */
#endif

        sm->current_state = new_state;

#if (FSM_USE_TIMEOUT == ENA)
        /* 换了状态，超时上限可能不同，必须重算 / the limit may differ */
        FSM_timeout_on_state_change(sm);
#endif

#if (FSM_USE_ENTRY_EXIT == ENA)
        FSM_fire(sm, new_state, FSM_EV_ENTRY, arg);  /* 进入新状态 / enter new state */
#endif

#if (FSM_DEBUG == ENA)
        if (FSM_trace != (FSM_trace_t)0)
        {
            FSM_trace_info_t info;

            info.sm   = sm;
            info.from = old_state;
            info.evt  = evt;
            info.to   = new_state;

            FSM_trace(&info);
        }
#endif
    }
#if (FSM_USE_TIMEOUT == ENA)
    else if (ret != FSM_RET_UNHANDLED)
    {
        /* 事件已处理但未换状态，同样算一次“操作”，重置计时；有了这条规则，
         * 动作函数无需拿到实例指针就能刷新计时。 */
        FSM_timeout_restart(sm);
    }
#endif

    return ret;
}

/**
 * @brief 查询当前状态 / Query the current state
 */
FSM_state_t FSM_current_state(const FSM_machine_t *sm)
{
    return sm->current_state;
}

/**
 * @brief 投递一个事件 / Post an event
 *
 * 详见 fsm.h 中的接口说明。/ See the declaration in fsm.h for details.
 */
u8 FSM_send_event(FSM_machine_t *sm, FSM_event_t evt, void *arg)
{
    /* 空事件无效；槽位已被占用时保留先到的事件，本次丢弃 */
    if ((evt == FSM_EV_NONE) || (sm->pending_event != FSM_EV_NONE))
    {
        return 0;
    }

    sm->pending_event = evt;
    sm->pending_arg   = (arg != (void *)0) ? arg : sm->user_data;
    return 1;
}

/**
 * @brief 执行当前状态的电平动作 / Run the level actions of the current state
 *
 * 线性扫描全表，凡 state 为当前状态、event 为 FSM_EV_NONE 且动作非空的表项，
 * 依次执行一次；返回值被丢弃，不影响状态与超时计时。
 * Scans the table and runs, in order, every entry whose state is the current
 * state, whose event is FSM_EV_NONE and whose action is not NULL. The return
 * value is discarded; neither the state nor the timing is affected.
 *
 * @param sm  实例指针 / machine instance
 * @param arg 传给动作函数的参数 / argument passed to the action
 *
 * @note 每个状态建议只写一条电平行，把该状态每轮要做的事合并到一个函数里，
 *       以减少扫描开销。
 *       Prefer one level entry per state to keep the scan cheap.
 */
static void FSM_run_level(FSM_machine_t *sm, void *arg)
{
    FSM_state_t st;
    u8 n;
    const FSM_trans_t FSM_ROM_PTR *p;

    /* 状态取快照：电平动作里若调用 FSM_goto，本轮剩余表项仍按旧状态匹配，
     * 与「下一轮 FSM_run 才按新状态执行」的承诺一致。
     * Snapshot the state so a FSM_goto inside a level action does not affect
     * the rest of this cycle's scan. */
    st = sm->current_state;
    p  = sm->trans_table;
    n  = sm->table_size;
    while (n)
    {
        n--;
        if ((p->event == FSM_EV_NONE) &&
            (p->action != (FSM_action_t)0) &&
            (p->state == st))
        {
            (void)p->action(arg);
        }
        p++;
    }
}

/**
 * @brief 主机函数：运转一次状态机 / Host function: run one FSM cycle
 *
 * 详见 fsm.h 中的接口说明。/ See the declaration in fsm.h for details.
 */
FSM_ret_t FSM_run(FSM_machine_t *sm)
{
    FSM_ret_t ret;
    void *arg;

    /* 电平动作与超时动作一律以 user_data 作为参数；待处理事件的参数在投递
     * 时就已定好，见 FSM_send_event。
     * Level and timeout actions always receive user_data; a pending event
     * carries the argument resolved when it was posted. */
    arg = sm->user_data;

    ret = FSM_RET_UNHANDLED;

    /* ① 先取出并清空待处理槽，再派发；动作里投递的新事件因此留到下一轮，
     *    既不会递归派发，也保证每轮最多处理一个事件。
     *    Take and clear the slot first, so events posted by actions wait one
     *    cycle; at most one event is handled per run. */
    if (sm->pending_event != FSM_EV_NONE)
    {
        FSM_event_t        evt;
        void FSM_DATA_PTR *a;

        evt = sm->pending_event;
        a   = sm->pending_arg;

        sm->pending_event = FSM_EV_NONE;
        sm->pending_arg   = (void FSM_DATA_PTR *)0;

        ret = FSM_dispatch(sm, evt, a);
    }

#if (FSM_USE_TIMEOUT == ENA)
    /* ② 推进超时：刚换过状态时计时已重置，不会立刻再次到期 / advance timing */
    {
        FSM_ret_t tret;

        tret = FSM_tick(sm, arg);
        if (tret != FSM_RET_UNHANDLED)
        {
            ret = tret;
        }
    }
#endif

    /* ③ 电平动作放在最后，使本轮新进入的状态也能立即刷新输出
     * level actions run last so a freshly entered state refreshes at once */
    FSM_run_level(sm, arg);

    return ret;
}

#if (FSM_USE_ENTRY_EXIT == ENA)
/**
 * @brief 派发进入/退出合成事件 / Fire a synthetic entry or exit event
 *
 * 只查表并执行动作，忽略返回值与 next_state，因此不会引发二次转移。
 * 进入/退出类表项的 next_state 必须写 FSM_SAME_STATE。
 * Only looks up the table and runs the action; the return value and next_state
 * are ignored, so no second transition can occur. Entry/exit entries must use
 * FSM_SAME_STATE as their next_state.
 *
 * @param sm  实例指针 / machine instance
 * @param st  目标状态 / target state
 * @param evt FSM_EV_ENTRY 或 FSM_EV_EXIT / entry or exit event
 * @param arg 传给动作函数的参数 / argument passed to the action
 */
static void FSM_fire(FSM_machine_t *sm,
                     FSM_state_t st,
                     FSM_event_t evt,
                     void *arg)
{
    const FSM_trans_t FSM_ROM_PTR *t;

    t = FSM_find(sm, st, evt);
    if ((t != (const FSM_trans_t FSM_ROM_PTR *)0) &&
        (t->action != (FSM_action_t)0))
    {
        (void)t->action(arg);   /* 忽略返回值，不触发二次转移 / ignore result */
    }
}
#endif

#if (FSM_USE_TIMEOUT == ENA)
/**
 * @brief 查询某状态的超时值 / Look up the timeout of a state
 *
 * @param sm 实例指针 / machine instance
 * @param st 状态 ID / state ID
 * @return 该状态的 tick 数；未绑定超时表或表中无此状态时返回 0（不限时）
 *         ticks of the state; 0 (unlimited) when unbound or absent
 */
static FSM_tick_t FSM_timeout_lookup(FSM_machine_t *sm, FSM_state_t st)
{
    const FSM_timeout_t FSM_ROM_PTR *p;
    u8 n;

    p = sm->timeout_table;
    if (p == (const FSM_timeout_t FSM_ROM_PTR *)0)
    {
        return 0;
    }
    n = sm->timeout_table_size;
    while (n)
    {
        n--;
        if (p->state == st)
        {
            return p->ticks;
        }
        p++;
    }
    return 0;
}

/**
 * @brief 只重置计时游标，不重算超时上限 / Reset the cursor only
 *
 * 记录此刻的时间源读数作为游标，之后用 now - mark 求已过 tick；未注册
 * 时间源时无法计时，游标置 0。本函数不查表，timeout_limit 保持原值；
 * 需要按当前状态重算上限时请用 FSM_timeout_on_state_change。
 * Stores the current sample as the cursor; elapsed = now - mark. The limit is
 * left untouched; use FSM_timeout_on_state_change to refresh it.
 */
void FSM_timeout_restart(FSM_machine_t *sm)
{
    FSM_tick_src_t src;

    src = sm->tick_src;
    sm->timeout_mark = (src != (FSM_tick_src_t)0) ? src() : 0;
}

/**
 * @brief 状态切换后重算超时上限并重新计时 / Reload the limit after a state change
 *
 * 按当前状态查超时表更新 timeout_limit，再重置游标。状态切换、绑定超时表、
 * 注册时间源三处都调用本函数；只重置游标时用 FSM_timeout_restart。
 * Looks the limit up for the current state and then resets the cursor. Used on
 * a state change and when binding the table or the time source.
 */
void FSM_timeout_on_state_change(FSM_machine_t *sm)
{
    sm->timeout_limit = FSM_timeout_lookup(sm, sm->current_state);
    FSM_timeout_restart(sm);
}

/**
 * @brief 绑定状态超时表 / Bind the state timeout table
 */
void FSM_timeout_attach(FSM_machine_t *sm,
                        const FSM_timeout_t FSM_ROM_PTR *table,
                        u8 table_size)
{
    sm->timeout_table      = table;
    sm->timeout_table_size = table_size;
    FSM_timeout_on_state_change(sm);
}

/**
 * @brief 注册时间源函数 / Register the time source
 */
void FSM_tick_source_attach(FSM_machine_t *sm, FSM_tick_src_t src)
{
    sm->tick_src = src;
    /* 以当前读数为基准，否则首次 FSM_tick 会把开机至今整段算成经过时间 */
    FSM_timeout_on_state_change(sm);
}

/**
 * @brief 推进超时计时 / Advance the timeout
 *
 * 内部函数：由 FSM_run 每轮调用。
 * Internal: called by FSM_run every cycle.
 */
static FSM_ret_t FSM_tick(FSM_machine_t *sm, void *arg)
{
    FSM_tick_t now;

    if ((sm->tick_src == (FSM_tick_src_t)0) || (sm->timeout_limit == 0))
    {
        return FSM_RET_UNHANDLED;
    }

    now = sm->tick_src();
    if ((FSM_tick_t)(now - sm->timeout_mark) < sm->timeout_limit)
    {
        return FSM_RET_UNHANDLED;        /* 未到期：游标不动，差值天然递增 / not yet due */
    }

    /* 到期就把游标前移到此刻：若超时事件在表里没有匹配项，dispatch 会返回
     * UNHANDLED，本行仍让 now - mark 归零，否则差值一直 >= limit，会每轮
     * 重复派发。
     * Advancing the cursor here keeps a timeout with no matching entry from
     * re-firing every cycle. */
    sm->timeout_mark = now;
    return FSM_dispatch(sm, FSM_EV_TIMEOUT, arg);
}
#endif
