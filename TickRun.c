/**
 * @file    tickrun.c
 * @brief   TickRun 实现文件
 */
#include "tickrun.h"

/* ==================== 静态数据 ==================== */

/* 中断状态备份（保存/恢复式临界区使用） */
volatile unsigned char TICKRUN_XDATA tickrun_ie_backup;

/* 标志位数组（ISR 写，主循环读写，须 volatile） */
static volatile unsigned char TICKRUN_XDATA tickrun_flags[TICKRUN_TICK_L];

/* tick计数器数组（仅主循环访问，无需 volatile） */
static unsigned int TICKRUN_XDATA tickrun_counters[TICKRUN_TASK_MAX];

/* ==================== API 实现 ==================== */

void tickrun_tick(void)
{
    unsigned char i = 0;

    /* 置位所有任务标志。ISR 上下文中无需关中断 */
    for (i = 0; i < TICKRUN_TICK_L; i++)
    {
        tickrun_flags[i] = 0xFF;
    }
}

void tickrun_run(unsigned char id, void (*func)(void), unsigned int period)
{
    /* 1. 检查ID是否超出任务数量；任务函数是否存在；周期是否为0 */
    if (id >= TICKRUN_TASK_MAX || func == NULL || period == 0)
    {
        return;
    }

    /* 2. 检查标志位是否置位（只读操作，无需临界区） */
    if (!(tickrun_flags[SUBSCRIPT_CALCULATION(id)] & (1 << FLAG_POSITION(id))))
    {
        return;
    }

    /* 3. 对应的tick计数器自增并消费标志位 */
    tickrun_counters[id]++;

    /* 4. 清标志位属于"读-改-写"，若在读写之间 ISR 置位了本字节
     *    的其他位，写回时会覆盖丢失。用保存/恢复式临界区保护：
     *    - 保存 IE 再关 EA：即使外层本就关着中断，退出时也
     *      恢复为关闭状态，不会误开中断（可重入安全）
     *    - 本字节内的其他任务标志在临界区内由 ISR 置位也不会丢失 */
    TICKRUN_ENTER_CRITICAL();
    tickrun_flags[SUBSCRIPT_CALCULATION(id)] &= ~(unsigned char)(1 << FLAG_POSITION(id));
    TICKRUN_EXIT_CRITICAL();

    /* 5. 目标任务到期，执行并清零tick计数器 */
    if (tickrun_counters[id] >= period)
    {
        func();
        tickrun_counters[id] = 0;
    }
}
