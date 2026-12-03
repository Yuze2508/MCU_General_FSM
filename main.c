/**
 * @file    main.c
 * @brief   空模板：状态机骨架 / Empty template: state machine skeleton
 *
 * 这里只做三件事：初始化状态机、在主循环里运转它、把事件投递进来。
 * 外设、定时器、串口都留空，按自己的板子补上即可。
 * This file only initialises the machine, runs it in the main loop and posts
 * events. Peripherals, timers and the UART are left blank on purpose.
 *
 * 分工 / Division of labour:
 *   - 状态相关的一切（显示什么、灯怎么亮、收到事件去哪）写在动作里，
 *     由 FSM_run 调用；
 *   - 与状态无关的周期性工作（扫描、采样、计时）交给调度器（如 TickRun），
 *     在定时器中断里给节拍，在主循环里按周期执行；
 *   - 两者互不认识，事件由主循环从任务那边搬到状态机这边。
 *   State-dependent behaviour lives in the actions called by FSM_run;
 *   periodic work that does not depend on the state belongs to a scheduler
 *   (e.g. TickRun) ticking from a timer ISR; the main loop carries events
 *   from the tasks to the machine.
 *
 * 用法 / Usage:
 *   1) 在 fsm_app.h 里写状态、事件和动作原型；
 *   2) 在 fsm_app.c 里写转移表、超时表和 app_fsm_init；
 *   3) 在这里实现动作函数，补上外设初始化和主循环。
 *   1) declare states, events and actions in fsm_app.h;
 *   2) write the transition table, the timeout table and app_fsm_init in
 *      fsm_app.c;
 *   3) implement the actions here and add your peripherals and main loop.
 */

#include <REGX52.H>
#include "fsm.h"
#include "fsm_app.h"

/* ===== 状态机实例 / Machine instance =====
 * 实例由使用者声明，框架不参与，所以存放区也在这里自己写。xdata 是 8051 的
 * 关键字，把结构体放进片外数据区，内部 RAM 只留给栈和临时变量。若所用型号
 * 没有可用的 xdata 空间，去掉该关键字即可。
 * The instance is declared by the user, so its storage class is spelled out
 * here: xdata is an 8051 keyword placing the struct in external data memory and
 * leaving internal RAM to the stack. If the part in use has no usable xdata
 * space, just drop the keyword.
 */
static FSM_machine_t xdata sm;

/* ===== 动作函数 / Actions =====
 * 动作放在这里、表放在 fsm_app.c：两个编译单元分开，链接器就不会把表里的
 * 函数指针和动作函数连成调用环。
 * Actions live here while the table lives in fsm_app.c, so the linker does not
 * see a call cycle through the table's function pointers.
 */
FSM_ACT_DEF(act_example)
{
    /* arg 就是 app_fsm_init 里传的 ctx（即 FSM_init 的 user_data），通常转成
     * 自己的上下文指针：
     *     my_ctx_t *c = (my_ctx_t *)arg;
     * 这里没有上下文可用，先判空返回；这个写法同时用到了 arg，不会产生未引用
     * 形参告警。
     * arg is the ctx given to app_fsm_init (the user_data of FSM_init),
     * normally cast to your own context pointer. Nothing to do without one, so
     * return early; this form also references arg, which keeps the compiler
     * from warning about an unused parameter.
     */
    if (arg == (void *)0)
    {
        return FSM_RET_HANDLED;
    }

    /* 在这里刷新输出，或者投递后续事件：FSM_post(&sm, EV_KEY) */

    return FSM_RET_HANDLED;
}

/* ===== 主函数 / main ===== */

void main(void)
{
    /* 先初始化外设（定时器、串口、端口），再初始化状态机：app_fsm_init
     * 会绑好状态表与超时表，并立刻为初始状态派发一次进入动作。
     * Initialise the peripherals first, then the machine: app_fsm_init binds
     * the tables and fires one ENTRY action for the initial state right away. */
    app_fsm_init(&sm, (void *)0);

    while (1)
    {
        /* 有事件就投递；投递只登记，真正的派发在下面这轮 FSM_run 里。
         * Post the event if any; posting only queues it, dispatch happens
         * inside the FSM_run call below. */
        /* FSM_post(&sm, EV_KEY); */

        /* 运转一次：处理事件、推进超时、执行当前状态的电平动作 */
        FSM_run(&sm);
    }
}
