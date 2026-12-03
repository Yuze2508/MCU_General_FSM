/**
 * @file    fsm_app.h
 * @brief   状态/事件编号与初始化入口 / State and event IDs, init entry
 *
 * 本文件只放「编号」和初始化入口的声明，表与表项本身都写在 fsm_app.c。
 * This file holds IDs and the init declaration; the tables live in fsm_app.c.
 *
 * @note 这是一份**模板**，不是项目里唯一的表文件。一个项目通常有多个外设、
 *       多个互不相干的状态机，按同样的结构复制成多份即可，例如
 *       fsm_led.h/.c、fsm_key.h/.c、fsm_uart.h/.c，每个文件只管自己那组
 *       状态、事件和表，不去引用别人的编号。
 *       这样解耦的好处：加一个外设只动它自己那两个文件，不碰别人的表；
 *       表长和编号各自独立，一个外设的表改大改小不影响其他外设；编译单元
 *       分开，改 A 的表不会连累 B 重新编译。
 *       复制时注意三点：
 *       1) 包含保护宏必须改名（FSM_APP_H → FSM_LED_H）。两份头文件都叫
 *          FSM_APP_H 时，第二份会被预处理器整份跳过，里面的编号凭空消失。
 *       2) 枚举名、宏名在同一编译单元里不能重名。main.c 若同时包含两份
 *          头文件，两边的 EV_KEY 会冲突，请按前缀命名（LED_EV_KEY、
 *          KEY_EV_KEY）。状态编号各自从 0 开始没关系，因为每个实例的
 *          current_state 是独立的。
 *       3) 表与初始化函数都是外部链接的，名字必须全局唯一（
 *          led_trans_table、led_fsm_init），否则链接期报重复定义。
 *       This is a template, not the only table file in a project. A project
 *       usually has several peripherals and several unrelated machines; copy
 *       this structure into fsm_led.h/.c, fsm_key.h/.c, fsm_uart.h/.c and let
 *       each file own its own states, events and tables. Benefits: adding a
 *       peripheral touches only its own two files; table sizes and IDs are
 *       independent; separate translation units keep edits local. Three
 *       caveats: the include guard must be renamed (FSM_APP_H -> FSM_LED_H),
 *       otherwise the second header is skipped wholesale and its IDs vanish;
 *       enumerator and macro names must not collide inside one translation
 *       unit (prefix them as LED_EV_KEY / KEY_EV_KEY), though state IDs may
 *       restart at 0 since current_state is per instance; and table and init
 *       names have external linkage, so they must be globally unique
 *       (led_trans_table, led_fsm_init).
 */

#ifndef FSM_APP_H
#define FSM_APP_H

#include "fsm.h"

/* ===== 状态编号 / State IDs =====
 * 从 0 开始连续编号；初始状态由下面的 app_fsm_init 指定，写这里的枚举值即可。
 * 按自己的业务增删，示例只留一个初始状态。
 * Number states from 0; app_fsm_init below picks the initial one from these
 * values. Add or remove as needed; only one initial state is kept here.
 */
enum {
    ST_INIT = 0     /* 初始状态 / initial state */
    /* , ST_XXX      */
};

/* ===== 事件编号 / Event IDs =====
 * 0x01~0xFB 可用；0x00 与 0xFC~0xFF 被框架占用：0x00 是 FSM_EV_NONE，
 * 0xFC~0xFF 是 TIMEOUT / ENTRY / EXIT。
 * 0x01..0xFB are free; 0x00 and 0xFC..0xFF are reserved by the framework.
 */
enum {
    EV_KEY = 0x01   /* 示例事件，可改名或增删 / example event */
    /* , EV_XXX     */
};

/* ===== 动作函数原型 / Action prototypes =====
 * 统一签名 FSM_ret_t 函数名(void *arg)，定义放在任意 .c 文件里。
 * 建议把动作和表分放在两个编译单元，避免链接器把二者看成相互调用的环。
 * All actions share the signature FSM_ret_t name(void *arg). Keeping the
 * actions and the table in separate translation units avoids the call cycle
 * the linker would otherwise see through the table's function pointers.
 */
FSM_ACT_PROTO(act_example);

/* ===== 初始化入口 / Init entry =====
 * 表长、初始状态、超时表与时间源都在 fsm_app.c 里由它一并绑好，使用者只传
 * 实例和上下文指针，不必再记「attach 必须在 init 之后」这条顺序。
 * 复制出多份表文件时，每个文件各写一个初始化函数（led_fsm_init、
 * key_fsm_init），名字要全局唯一。
 * It binds the table, the initial state, the timeout table and the time source
 * in one call, so the caller passes only the instance and the context pointer
 * and never has to remember the init-then-attach ordering. When copying this
 * pair, give each file its own uniquely named init function.
 */
void app_fsm_init(FSM_machine_t *sm, void *ctx);

#endif /* FSM_APP_H */
