/**
 * @file    tickrun.h
 * @brief   TickRun - 极简前后台调度器
 *          Ultra-lightweight scheduler based on bit-flag and counter
 *
 * @details 只有两个核心函数：
 *          1. tickrun_tick() - 由定时器中断调用，置位所有任务标志
 *          2. tickrun_run()  - 在主循环中调用，检查标志、计数、执行任务
 *
 *          特点：
 *          - 代码量小
 *          - 无结构体、无配置表
 *          - 周期值上限 65535 tick（unsigned int，可通过修改计数器类型扩展）
 *
 * @note    最大任务数量由 TICKRUN_TASK_MAX 宏控制，
 *          标志位恒定按"字节数组"组织，修改 TASK_MAX 后重新编译即可生效。
 *
 * @warning 要注意的：
 *          1、主循环单圈执行时间必须短于系统节拍周期。
 *          2、若主循环过慢导致 tick 丢失，任务周期会等比例变慢。
 *          （丢失的 tick 不会被补跑，也不会突发补执行）
 *
 * @note    任务数量超过 8 时，标志操作会自动扩展到多字节，
 *          但清标志位时的临界区保护同样覆盖整个数组，无需额外处理。
 */
#ifndef __TICKRUN_H__
#define __TICKRUN_H__

#include <stddef.h>
#include <REGX52.H>

/* ==================== 用户配置宏 ==================== */

/**
 * @brief 最大任务数量
 * @note  必须为 1 ~ 255 之间的整数，修改后重新编译即可生效
 */
#ifndef TICKRUN_TASK_MAX
#define TICKRUN_TASK_MAX            (15)
#endif

/* 静态检查：拦截非法的 TASK_MAX 配置 */
#if (TICKRUN_TASK_MAX < 1) || (TICKRUN_TASK_MAX > 255)
#error "TICKRUN_TASK_MAX must be in range [1, 255]"
#endif

/**
 * @brief 计算任务ID所在的标志字节下标
 */
#ifndef SUBSCRIPT_CALCULATION
#define SUBSCRIPT_CALCULATION(n)    ((n) >> 3)
#endif

/**
 * @brief 计算任务ID在标志字节内的位位置
 */
#ifndef FLAG_POSITION
#define FLAG_POSITION(n)            ((n) & 7)
#endif

/**
 * @brief TICK标志数组的字节长度
 * @note  会根据 TASK_MAX 自动计算，随任务数自动扩展
 */
#ifndef TICKRUN_TICK_L
#define TICKRUN_TICK_L              (((TICKRUN_TASK_MAX - 1) >> 3) + 1)
#endif

/* ==================== 平台适配宏 ==================== */
/**
 * @brief 存储空间修饰符
 * @note  默认是 Keil C51 的 xdata；其他平台可覆写为空，或改为对应的修饰符
 */
#ifndef TICKRUN_XDATA
#define TICKRUN_XDATA               xdata
#endif

/**
 * @brief 临界区宏（保存/恢复式，可重入安全）
 *
 * @note  默认实现针对 8051：先保存 IE 寄存器再关 EA，
 *        退出时整体恢复 IE。即使外层已经关了中断，
 *        内层临界区退出后也不会误开中断。
 *
 * @note  移植到其他平台时覆写这两个宏即可，
 *        要求：ENTER 保存并关闭中断；EXIT 原样恢复。
 */
#ifndef TICKRUN_ENTER_CRITICAL
extern volatile unsigned char TICKRUN_XDATA tickrun_ie_backup;

#define TICKRUN_ENTER_CRITICAL()    do { tickrun_ie_backup = IE; EA = 0; } while (0)
#define TICKRUN_EXIT_CRITICAL()     do { IE = tickrun_ie_backup;            } while (0)
#endif

/* ==================== API 函数 ==================== */

/**
 * @brief 系统节拍函数（只允许在定时器中断中调用！）
 * @note  每个节拍周期调用一次，将所有任务的标志位置位。
 *        本函数运行于中断上下文，内部不做任何任务判断，
 *        耗时恒定且极短。
 *
 * 使用示例（以8051为例）：
 *      void Timer0_ISR(void) interrupt 1 {
 *          tickrun_tick();
 *      }
 */
void tickrun_tick(void);

/**
 * @brief 执行一个任务（在主循环中调用）
 * @param id     任务ID（0 ~ TICKRUN_TASK_MAX-1）
 * @param func   任务函数指针（void func(void)）
 * @param period 执行周期（单位：系统节拍数，1 ~ 65535）
 *
 * 使用示例：
 *      void main(void) {
 *          while (1) {
 *              tickrun_run(0, led_blink, 50);
 *              tickrun_run(1, key_scan, 20);
 *              tickrun_run(2, sensor_read, 100);
 *          }
 *      }
 */
void tickrun_run(unsigned char id, void (*func)(void), unsigned int period);

#endif /* __TICKRUN_H__ */
