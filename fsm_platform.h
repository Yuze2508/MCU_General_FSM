/**
 * @file    fsm_platform.h
 * @brief   平台内存模型与功能开关配置 / Platform memory model and feature switches
 *
 * @note 所有存储区限定词集中于此，可在包含本文件之前预先定义以覆盖默认值；
 *       FSM_CODE 默认按 Keil C51 的 code 关键字写死，换平台时覆盖该宏即可。
 *       All storage qualifiers live here and may be predefined to override the
 *       defaults. FSM_CODE defaults to the Keil C51 code keyword; override it
 *       when porting.
 */

#ifndef FSM_PLATFORM_H
#define FSM_PLATFORM_H

/**
 * @brief 常量表存放区 / Storage for constant tables
 *
 * 与 FSM_ROM_PTR 一样按平台自动展开：C51 为 code，SDCC 为 __code，其他平台
 * 为空——ARM/GCC 上 const 数组本身就会落进只读段，不需要额外关键字。
 * 仍可用 -DFSM_CODE=... 覆盖。
 * Expands per platform like FSM_ROM_PTR: code on C51, __code on SDCC and empty
 * elsewhere, since on ARM/GCC a const array already lands in the read-only
 * section and needs no extra keyword. Still overridable with -DFSM_CODE=...
 */
#ifndef FSM_CODE
  #if defined(__C51__)
    #define FSM_CODE   code
  #elif defined(SDCC)
    #define FSM_CODE   __code
  #else
    #define FSM_CODE
  #endif
#endif

/**
 * @brief 指向常量区的指针限定词 / Pointer qualifier for ROM data
 *
 * const 不放在本宏内，统一由声明处提供，以保证各平台类型一致：
 *     const FSM_trans_t FSM_ROM_PTR *p;
 *     C51  -> const FSM_trans_t code *
 *     SDCC -> const FSM_trans_t __code *
 *     其他 -> const FSM_trans_t *
 * const is not part of this macro so that all targets keep the same type.
 */
#ifndef FSM_ROM_PTR
  #if defined(__C51__)
    #define FSM_ROM_PTR   code
  #elif defined(SDCC)
    #define FSM_ROM_PTR   __code
  #else
    #define FSM_ROM_PTR
  #endif
#endif

/**
 * @brief 用户私有数据指针限定词 / Qualifier for the user data pointer
 * @note 固定为通用指针，默认展开为空，保留以备定制。
 *       Kept as a generic pointer and expands to nothing by default.
 */
#ifndef FSM_DATA_PTR
  #define FSM_DATA_PTR
#endif

/**
 * @brief 状态机实例的存放区 / Storage area of a machine instance
 *
 * 与 FSM_CODE / FSM_ROM_PTR 同一套机制。C51 的默认编译模式把普通变量放进
 * data 区（仅 128 字节，最紧张的资源），而实例本身有十几个字节且含多个指针
 * 成员，通常应放 xdata；SDCC 对应 __xdata；ARM/GCC 不做这种区分，展开为空。
 * 仍可用 -DFSM_RAM=... 覆盖。
 * Same mechanism as FSM_CODE / FSM_ROM_PTR. Under C51's default memory model
 * plain variables land in the 128-byte data area, the scarcest resource, while
 * an instance is a dozen-plus bytes with several pointer members and usually
 * belongs in xdata; SDCC uses __xdata; ARM/GCC make no such distinction and
 * expand it to nothing. Overridable with -DFSM_RAM=...
 *
 * @note 只在定义实例时使用，配合 FSM_MACHINE_DEF 即可，见 fsm.h。
 *       Used only when defining an instance, together with FSM_MACHINE_DEF.
 */
#ifndef FSM_RAM
  #if defined(__C51__)
    #define FSM_RAM   xdata
  #elif defined(SDCC)
    #define FSM_RAM   __xdata
  #else
    #define FSM_RAM
  #endif
#endif

/**
 * @brief 功能启停值 / Feature switch values
 */
#ifndef DIS
  #define DIS   0
#endif
#ifndef ENA
  #define ENA   1
#endif

/* ============================================================
 * 功能开关 / Feature switches
 *
 * 约定 / Rules:
 *   1. 三个宏始终有定义，因此不要用 #ifdef 判断，一律写 #if (FSM_XXX == ENA)。
 *      The macros are always defined; test with #if (FSM_XXX == ENA), not #ifdef.
 *   2. 宏在本头文件中定义，所有编译单元必然看到同一个值。
 *      Defined here, so every translation unit sees the same value.
 *   3. 不要用编译选项或代码里的 #define 重复定义，尤其不要写成空定义。
 *      Do not redefine them elsewhere, especially not as empty macros.
 *   4. 要关闭某功能，把对应的 ENA 改成 DIS。
 *      To disable a feature, change ENA to DIS.
 * ============================================================ */

/**
 * @brief 进入/退出动作 / Entry and exit actions
 * @note 用合成事件 FSM_EV_ENTRY / FSM_EV_EXIT 实现，每次转移多 2 次查表，
 *       不额外占用 RAM。/ Implemented via synthetic events; costs 2 extra
 *       lookups per transition and no extra RAM.
 * @note 进入/退出动作收到的 arg 恒为 sm->user_data（上下文指针），**不是**
 *       触发本次转移的事件参数。事件参数只传给转移动作本身，因此进入/退出
 *       动作里可以无条件把 arg 当上下文结构体指针用。
 *       Entry/exit actions always receive sm->user_data (the context pointer),
 *       **never** the argument of the event that caused the transition. That
 *       argument goes to the transition action only, so entry/exit actions may
 *       always treat arg as the context struct pointer.
 */
#define FSM_USE_ENTRY_EXIT   ENA

/**
 * @brief 状态超时 / State timeout
 *
 * 由 FSM_run 每轮推进计时，框架通过已注册的时间源自行求差，到期以合成事件
 * FSM_EV_TIMEOUT 走一次普通 dispatch。框架不占用定时器、不依赖中断。
 * Timing advances only when FSM_run is called; the framework derives elapsed
 * ticks from the registered time source and dispatches FSM_EV_TIMEOUT on expiry.
 * No timer or interrupt is owned by the framework.
 */
#define FSM_USE_TIMEOUT      DIS

/**
 * @brief 状态迁移追踪 / Transition tracing
 *
 * 注册与注销统一走 FSM_TRACE_SET，不调试时保持 NULL。改为 DIS 后框架侧不再
 * 定义该变量，注册处与回调函数都不必用 #if 包裹。
 * Register and clear the callback through FSM_TRACE_SET; keep it NULL when not
 * tracing. With DIS the variable no longer exists, and neither the registration
 * nor the callback needs an #if.
 */
#define FSM_DEBUG            DIS

#endif /* FSM_PLATFORM_H */
