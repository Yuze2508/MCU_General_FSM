/**
 * @file    fsm_app.c
 * @brief   状态转移表与超时表 / Transition table and timeout table
 *
 * 本文件单独作为一个编译单元，不与动作函数写在同一个 .c 里，
 * 目的是避免链接器把表里的函数指针与动作函数连成调用环。
 * Kept in its own translation unit so the linker does not see a call cycle
 * through the table's function pointers.
 *
 * @note 本文件与 fsm_app.h 成对，是一份**模板**。项目里有多个外设、多个
 *       互不相干的状态机时，按同样的结构复制成多对文件（fsm_led.h/.c、
 *       fsm_key.h/.c……），每对自成一个编译单元，各写各的表。
 *       表名和初始化函数名要全局唯一，避免链接期重名；其余见 fsm_app.h。
 *       This file pairs with fsm_app.h and is a template. With several
 *       peripherals, copy the pair into fsm_led.h/.c, fsm_key.h/.c, etc.; each
 *       pair is its own translation unit with its own tables. Table and init
 *       names must be globally unique; see fsm_app.h for details.
 */

#include "fsm_app.h"

/**
 * @brief 状态转移表 / Transition table
 *
 * 一行一条规则，读法：在「当前状态」收到「事件」→ 去「目标状态」并执行「动作」。
 * One rule per line: (current state, event) -> next state + action.
 *
 * 写法 / Syntax:
 *     FSM_TRANS(当前状态, 事件, 目标状态, 动作函数)
 *     FSM_TRANS_NULL(当前状态, 事件, 目标状态)
 * 动作行另有 FSM_TRANS_ENTRY / FSM_TRANS_EXIT / FSM_TRANS_LEVEL 三个简写。
 * Action rows have three more shorthands: FSM_TRANS_ENTRY / _EXIT / _LEVEL.
 *
 * 三类表项 / Three kinds of entry:
 *   - 转移：事件写业务事件或 FSM_EV_TIMEOUT，目标状态写要去的状态，动作写 0
 *     表示无条件转移，写函数则表示由它的返回值决定是否转移。
 *     Transition: business event or FSM_EV_TIMEOUT; next is the target state;
 *     action 0 means unconditional, otherwise its return value decides.
 *   - 边沿动作：事件写 FSM_EV_ENTRY / FSM_EV_EXIT，目标状态写 FSM_SAME_STATE，
 *     只在进入 / 离开该状态时执行一次。
 *     Edge action: FSM_EV_ENTRY / FSM_EV_EXIT with FSM_SAME_STATE; runs once.
 *   - 电平动作：事件写 FSM_EV_NONE，目标状态写 FSM_SAME_STATE，只要停在该
 *     状态，FSM_run 每轮就执行一次。
 *     Level action: FSM_EV_NONE with FSM_SAME_STATE; runs every cycle.
 *
 * 注意 / Notes:
 *   - (状态, 事件) 组合不能重复，查表返回第一条匹配项。
 *     (state, event) pairs must be unique; the first match wins.
 *   - 本表只描述「收到事件去哪」，真正的输出动作大多写在电平动作里。
 *     This table only says where to go; most output work lives in level actions.
 */
const FSM_trans_t FSM_CODE trans_table[] =
{
    /* 示例：停在 ST_INIT 时每轮执行一次 act_example，不换状态。
     * 换成自己的状态、事件和动作即可，写法见上面的三类表项说明。
     * 表长由数组本身决定，不必再写条数。
     * Example: while in ST_INIT run act_example once per cycle without
     * changing state. Replace with your own states, events and actions;
     * the length follows from the array itself. */
    FSM_TRANS_LEVEL(ST_INIT, act_example),

    /* 超时行：停留超过 timeout_table 登记的 tick 数后，框架派发 FSM_EV_TIMEOUT；
     * 示例让它原地重进一次 ST_INIT，换成自己的目标状态即可。
     * Timeout row: after the limit in timeout_table the framework dispatches
     * FSM_EV_TIMEOUT; this example re-enters ST_INIT (replace with your own
     * target state). */
    FSM_TRANS_NULL(ST_INIT, FSM_EV_TIMEOUT, ST_INIT)
};

/**
 * @brief 超时表 / Timeout table
 *
 * 一行一个状态，只写「该状态最长停留多少个 tick」，不写超时后去哪。
 * 超时后框架派发合成事件 FSM_EV_TIMEOUT，落点仍写在上面那张转移表里。
 * One row per state: how many ticks it may stay. Where to go on timeout is
 * still declared in the transition table above via FSM_EV_TIMEOUT.
 *
 * 写法 / Syntax:
 *     FSM_TIMEOUT(状态, tick 数)
 *
 * 只登记需要限时的状态；没登记的状态视为不限时。ticks 写 0 同样表示不限时。
 * Only states that need a limit are listed; absent states are unlimited.
 * ticks == 0 also means unlimited.
 */
#if (FSM_USE_TIMEOUT == ENA)
const FSM_timeout_t FSM_CODE timeout_table[] =
{
    /* 示例：ST_INIT 最多停留 1000 个 tick（1ms 粒度下为 1 秒）
     * example: ST_INIT may stay up to 1000 ticks (1 s at 1 ms resolution) */
    FSM_TIMEOUT(ST_INIT, 1000)
};
#endif

/**
 * @brief 初始化本文件这一组状态机 / Initialise this file's machine
 *
 * 表长由 sizeof 在编译期算出，调用方不用关心；超时表与时间源也在这里一并
 * 绑好，因此不存在「attach 忘了调用」或「attach 写在 init 之前被清零」的问题。
 * 时间源取决于具体板子，由使用者补上并取消注释。
 * The length is computed with sizeof at compile time, and the timeout table
 * and time source are bound here as well, so there is no way to forget an
 * attach call or to place it before the init that would clear it. The time
 * source depends on the board; fill it in and uncomment it.
 *
 * @param sm  实例指针 / machine instance
 * @param ctx 上下文指针，动作函数里以 arg 收到 / context pointer, seen as arg
 */
void app_fsm_init(FSM_machine_t *sm, void *ctx)
{
    FSM_init(sm, ST_INIT, trans_table, FSM_TABLE_SIZE(trans_table), ctx);

#if (FSM_USE_TIMEOUT == ENA)
    FSM_timeout_attach(sm, timeout_table, FSM_TABLE_SIZE(timeout_table));
    /* FSM_tick_source_attach(sm, my_tick_source); */
#endif
}
