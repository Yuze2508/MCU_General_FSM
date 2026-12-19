# FSM Manual

**Language:** [Chinese](FSM手册.md) | [English](FSM_Manual.md)

> In one sentence: **you write the "table" and the "action functions"; the framework does the lookup, calls the functions, and decides whether to change state.**
>
> Framework core: `fsm.h` / `fsm.c` / `fsm_platform.h` - not a single line changes when you move to a new project
> Your three files: `fsm_app.h` / `fsm_app.c` / `main.c` - blank templates are already in the project, and every placeholder has a comment telling you what to put there
>
> The manual has two parts: **Part I, the user guide** (chapters 1-4) covers how to use it and why it is built that way; **Part II, the API reference** (chapters 5-12) covers only signatures, parameters, return values and side effects. Chapter 2 is a **complete example you can compile and run as-is**; Chapter 3 takes that example apart piece by piece. Copy it first, understand it second.

---

## Contents

**Part I User Guide**

- Chapter 1 [Quick start](#chapter-1-quick-start)
  - 1.1 [From an if to a table](#11-from-an-if-to-a-table)
  - 1.2 [The main loop is two statements](#12-the-main-loop-is-two-statements)
- Chapter 2 [Complete example: one key, three LED modes](#chapter-2-complete-example-one-key-three-led-modes)
  - 2.1 [What the example does](#21-what-the-example-does)
  - 2.2 [What goes in each file](#22-what-goes-in-each-file)
  - 2.3 [Step 1: the header fsm_app.h](#23-step-1-the-header-fsm_apph)
  - 2.4 [Step 2: the table file fsm_app.c](#24-step-2-the-table-file-fsm_appc)
  - 2.5 [Step 3: main.c](#25-step-3-mainc)
- Chapter 3 [Core concepts: taking the example apart](#chapter-3-core-concepts-taking-the-example-apart)
  - 3.1 [State and event IDs](#31-state-and-event-ids)
  - 3.2 [Three kinds of table row: told apart by the event column](#32-three-kinds-of-table-row-told-apart-by-the-event-column)
  - 3.3 [Action return values](#33-action-return-values)
  - 3.4 [The host function FSM_run](#34-the-host-function-fsm_run)
  - 3.5 [Transition table: one row per rule](#35-transition-table-one-row-per-rule)
  - 3.6 [Timeout: two tables working together](#36-timeout-two-tables-working-together)
  - 3.7 [Entry and exit actions, and when they are worth it](#37-entry-and-exit-actions-and-when-they-are-worth-it)
- Chapter 4 [Engineering practice](#chapter-4-engineering-practice)
  - 4.1 [Multiple state machines and copying the template](#41-multiple-state-machines-and-copying-the-template)
  - 4.2 [Switches](#42-switches)
  - 4.3 [Porting to other platforms](#43-porting-to-other-platforms)
  - 4.4 [Troubleshooting checklist](#44-troubleshooting-checklist)
  - 4.5 [File responsibilities](#45-file-responsibilities)

**Part II API Reference**

- Chapter 5 [Initialization](#chapter-5-initialization)
  - 5.1 [app_fsm_init](#51-app_fsm_init)
  - 5.2 [FSM_init](#52-fsm_init)
- Chapter 6 [Event posting](#chapter-6-event-posting)
  - 6.1 [FSM_send_event](#61-fsm_send_event)
  - 6.2 [FSM_post](#62-fsm_post)
- Chapter 7 [The host function](#chapter-7-the-host-function)
  - 7.1 [Signature and parameters](#71-signature-and-parameters)
  - 7.2 [Internal order and return value](#72-internal-order-and-return-value)
- Chapter 8 [Querying state](#chapter-8-querying-state)
  - 8.1 [FSM_current_state](#81-fsm_current_state)
- Chapter 9 [Timeout API](#chapter-9-timeout-api)
  - 9.1 [Binding the timeout table and tick source](#91-binding-the-timeout-table-and-tick-source)
  - 9.2 [Restart and recompute](#92-restart-and-recompute)
  - 9.3 [Table length and call order](#93-table-length-and-call-order)
- Chapter 10 [Macro reference](#chapter-10-macro-reference)
  - 10.1 [Transition table macros](#101-transition-table-macros)
  - 10.2 [Timeout table macro](#102-timeout-table-macro)
  - 10.3 [Action declaration and definition macros](#103-action-declaration-and-definition-macros)
  - 10.4 [Statement macros](#104-statement-macros)
  - 10.5 [Utility macro](#105-utility-macro)
  - 10.6 [Event column to row type](#106-event-column-to-row-type)
- Chapter 11 [Types](#chapter-11-types)
  - 11.1 [Integer types](#111-integer-types)
  - 11.2 [Framework types](#112-framework-types)
- Chapter 12 [Debug tracing](#chapter-12-debug-tracing)
  - 12.1 [Registering the trace callback](#121-registering-the-trace-callback)
  - 12.2 [Callback fields](#122-callback-fields)
  - 12.3 [Three constraints](#123-three-constraints)
- Chapter 13 [Table validation](#chapter-13-table-validation)
  - 13.1 [What is checked](#131-what-is-checked)
  - 13.2 [Reading the result](#132-reading-the-result)
  - 13.3 [When it runs and what it costs](#133-when-it-runs-and-what-it-costs)

**Appendix**

- [Appendix A Authoring conventions](#appendix-a-authoring-conventions)

---

# Part I User Guide

## Chapter 1 Quick start

### 1.1 From an if to a table

One requirement: **press a key, the LED goes from off to on.**

Without the framework you would write this:

```c
u8 state = 0;                    /* 0 = off, 1 = on */

void on_key(void)
{
    if (state == 0)
    {
        state = 1;
        LED = 1;
    }
}
```

Two states and one key: this is perfectly fine. But with three states and five events, the `if`s nest into a wall, and every new state forces you to go back and touch several places.

With the framework you pull the **rules** out of the code and write them as a table:

```c
FSM_TRANS_NULL(ST_OFF, EV_KEY, ST_ON)   /* off + key -> on, no action */
```

That one line replaces the `if` above. Adding states or events later just adds another table row; the `if`s never multiply.

`FSM_TRANS_NULL` is one of the transition-table shorthands (a transition without an action); expanded, it is still a four-column entry. The examples in this manual prefer the shorthands, and the full form `FSM_TRANS` is kept for "transition + action" and for explaining the mechanics.

**The framework itself contains no business logic.** All business logic lives in your action functions.

### 1.2 The main loop is two statements

**The main loop calls one function; events are posted with another.** Once the table is filled and the actions are written, the main loop is just two statements:

```c
while (1)
{
    if (an event is pending) { FSM_post(&sm, event_id); }   /* post the event */
    FSM_run(&sm);                                           /* the state machine itself */
}
```

`FSM_post` is shorthand for `FSM_send_event`. It only registers the event in the instance's pending slot - **no table lookup, no action, no state change**. The real dispatch happens in the next `FSM_run`. `FSM_run` is the state machine proper; internally it always does three things in a fixed order:

1. If an event is pending, dispatch it - at most one event per round;
2. Advance the timeout counter and auto-dispatch `FSM_EV_TIMEOUT` when it expires;
3. Run the current state's **level action** - whatever must be done every round while the machine stays in that state.

Because events and actions are separated, an action function can safely change state or post follow-up events: they take effect in the **next** `FSM_run` round, with no recursive dispatch and no disturbance to this round's ordering. That is exactly the "update state inside an action, enter the new state on the next scan" pattern.

---

## Chapter 2 Complete example: one key, three LED modes

Three states, one key, with timeout auto-reset. Copy it once and it runs; once it runs you have seen every usage.

### 2.1 What the example does

Hardware: an 8051 as an example, LED on `P1.0`, key on `P3.2` (active low).

Rules:

- Each key press cycles: **off -> steady on -> slow blink -> off**
- In steady on and slow blink, **10 s without a key press returns to off automatically** (that is the "timeout")
- The off state has no time limit

State diagram:

```
              key                key                 key
  ST_OFF -----------> ST_ON -----------> ST_BLINK -----------> ST_OFF
  (off)             (steady on)          (slow blink)

  ST_ON    --(timeout 10 s)--> ST_OFF
  ST_BLINK --(timeout 10 s)--> ST_OFF
```

### 2.2 What goes in each file

| File | What you write | Amount in this example |
|---|---|---|
| `fsm_app.h` | State IDs, event IDs, action prototypes, init function declaration | 3 states, 1 event, 4 actions |
| `fsm_app.c` | Transition table, timeout table, init function `app_fsm_init` | 9 transition rows, 2 timeout rows |
| `main.c` | Hardware drivers, action functions, init, main loop | - |

`fsm.h` / `fsm.c` / `fsm_platform.h` **need no changes at all**.

`fsm_app.h` and `fsm_app.c` are **a template pair**, and a project usually has more than one pair: one for the LED, one for the key, one for the UART, none of them referencing another pair's IDs. The copying procedure and the names you must change are in [4.1](#41-multiple-state-machines-and-copying-the-template) - **read that section before copying**: a missed rename usually produces no error at all, it just silently binds the wrong table.

### 2.3 Step 1: the header fsm_app.h

```c
#ifndef FSM_APP_H
#define FSM_APP_H

#include "fsm.h"

/* State IDs: 0~254 are usable; 0xFF is taken by FSM_SAME_STATE, do not use it */
enum { ST_OFF = 0, ST_ON = 1, ST_BLINK = 2 };

/* Event IDs: 0x01~0xFB are usable; 0x00 and 0xFC~0xFF are reserved by the framework */
enum { EV_KEY = 0x01 };

/* Action prototypes: the signature is fixed; declare with FSM_ACT_PROTO, never add static */
FSM_ACT_PROTO(act_enter_off);
FSM_ACT_PROTO(act_enter_on);
FSM_ACT_PROTO(act_enter_blink);
FSM_ACT_PROTO(act_level_blink);

/* Tick source: defined in main.c, needed by the timeout feature */
FSM_tick_t app_tick_source(void);

/* Tables are declared as incomplete types: the length is decided by the definition
 * in fsm_app.c, so there is no count macro to maintain */
extern const FSM_trans_t   FSM_CODE trans_table[];
extern const FSM_timeout_t FSM_CODE timeout_table[];

/* Init entry: table length, initial state, timeout table and tick source are all
 * bound together inside fsm_app.c */
void app_fsm_init(FSM_machine_t *sm, void *ctx);

#endif
```

This file does exactly three things: **name the states and events**, **declare the action functions**, and **declare the two tables plus the init function**. No logic at all.

### 2.4 Step 2: the table file fsm_app.c

```c
#include "fsm_app.h"

/* Transition table: one row per rule. The event column decides the row type:
 *   business event / FSM_EV_TIMEOUT  -> transition row
 *   FSM_EV_ENTRY / FSM_EV_EXIT       -> edge action row (runs once at that moment)
 *   FSM_EV_NONE                      -> level action row (runs every round while in the state) */
const FSM_trans_t FSM_CODE trans_table[] =
{
    /* (1) Transition rows: key cycles through the modes. FSM_TRANS_NULL means
     *     "no action, just move to the target state" */
    FSM_TRANS_NULL(ST_OFF,   EV_KEY,         ST_ON),
    FSM_TRANS_NULL(ST_ON,    EV_KEY,         ST_BLINK),
    FSM_TRANS_NULL(ST_BLINK, EV_KEY,         ST_OFF),

    /* (2) Transition rows: timeout. The timeout table only says "how long to wait";
     *     when it expires the framework emits an FSM_EV_TIMEOUT event, and
     *     "where to go / what to do" is written here */
    FSM_TRANS_NULL(ST_ON,    FSM_EV_TIMEOUT, ST_OFF),
    FSM_TRANS_NULL(ST_BLINK, FSM_EV_TIMEOUT, ST_OFF),

    /* (3) Edge action rows: entry actions. FSM_TRANS_ENTRY already fills the event
     *     column with FSM_EV_ENTRY and the next column with FSM_SAME_STATE,
     *     meaning "do not change state, just run the action once on entry" */
    FSM_TRANS_ENTRY(ST_OFF,   act_enter_off),
    FSM_TRANS_ENTRY(ST_ON,    act_enter_on),
    FSM_TRANS_ENTRY(ST_BLINK, act_enter_blink),

    /* (4) Level action row: the slow-blink toggle. FSM_TRANS_LEVEL already fills the
     *     event column with FSM_EV_NONE and next with FSM_SAME_STATE; as long as
     *     the machine stays in ST_BLINK, FSM_run calls it once per round */
    FSM_TRANS_LEVEL(ST_BLINK, act_level_blink)
};

/* Timeout table: only "how long each state may stay", never "where to go" */
const FSM_timeout_t FSM_CODE timeout_table[] =
{
    FSM_TIMEOUT(ST_ON,    10000),   /* no key within 10000 ticks in steady on -> timeout */
    FSM_TIMEOUT(ST_BLINK, 10000)    /* same for slow blink; 1 tick = 1 ms, set by the tick source */
};

/* Init: the table length comes from sizeof, and the timeout table plus tick source
 * are bound here, so the caller only passes the instance and the context pointer
 * and never has to remember the attach / FSM_init ordering */
void app_fsm_init(FSM_machine_t *sm, void *ctx)
{
    FSM_init(sm, ST_OFF, trans_table, FSM_TABLE_SIZE(trans_table), ctx);

#if (FSM_USE_TIMEOUT == ENA)
    FSM_timeout_attach(sm, timeout_table, FSM_TABLE_SIZE(timeout_table));
    FSM_tick_source_attach(sm, app_tick_source);
#endif
}
```

Six points:

1. **Tables must be declared `FSM_CODE`.** On 8051 it expands to `code` and places the table in ROM; without it the table lands in internal RAM and 8051's tiny RAM is exhausted quickly.
2. **`(state, event)` pairs must not repeat.** Lookup is a linear scan that returns the first match, so a duplicated row is unreachable forever - and neither the compiler nor the linker says a word.
3. **At most one level action row per state.** `FSM_run` scans the whole table every round, so more level rows mean a longer scan; merge everything a state must do per round into one function.
4. **Initialization goes into `app_fsm_init`.** The table length comes from `sizeof`, `attach` follows `FSM_init` immediately, and the caller passes only the instance and the context pointer. **When copying a table file, this function must be renamed** (`app_fsm_init` -> `led_fsm_init`); two same-named functions collide at link time. The full rename list is in [4.1](#41-multiple-state-machines-and-copying-the-template).
5. **This chapter's example uses timeouts**, so set `FSM_USE_TIMEOUT` to `ENA` in `fsm_platform.h` before compiling (the default is `DIS`); otherwise the timeout table and the `attach` calls are removed by conditional compilation.
6. **Never leave the timeout table empty.** C89 does not allow an empty initializer list such as `{}`; if no state needs a limit for now, comment out the whole table together with the surrounding `#if` instead of deleting every row and leaving empty braces.

### 2.5 Step 3: main.c

```c
#include <REGX52.H>
#include "fsm.h"
#include "fsm_app.h"

sbit LED = P1^0;        /* this example is wired active low */
sbit KEY = P3^2;        /* pressed = low */

/* Application context: data shared between action functions. Passed in through
 * arg, so no globals are needed */
typedef struct {
    FSM_tick_t blink_mark;   /* last time the LED was toggled */
} app_ctx_t;

FSM_MACHINE_DEF(sm);        /* expands to static FSM_machine_t xdata sm; see 4.3 */
static app_ctx_t     app;

/* ---------- Tick source: accumulated in the 1 ms ISR, the framework only reads it ---------- */
static volatile u16 tick_ms;
static u8 flag_10ms;
static u8 key_last = 1;      /* last sampled key level, starts at "released" */

/* Defined in main.c, declared in fsm_app.h, because app_fsm_init needs it */
FSM_tick_t app_tick_source(void)
{
    FSM_tick_t v;
    u8 et = ET0;        /* remember whether interrupts were enabled on entry */
    ET0 = 0;            /* disable it so the 16-bit read cannot be interrupted
                         * (8051 reads a u16 in two accesses) */
    v = tick_ms;
    ET0 = et;           /* restore exactly; never hard-code ET0 = 1 */
    return v;
}

void timer0_isr(void) interrupt 1
{
    static u8 div10;

    TH0 = 0xFC;         /* 1 ms reload value for the clock in use */
    TL0 = 0x18;
    tick_ms++;
    if (++div10 >= 10) { div10 = 0; flag_10ms = 1; }
}

/* ---------- Key scan: sampled every 10 ms, returns 1 only at the instant of the press ---------- */
static u8 key_pressed(void)
{
    u8 now = KEY;
    u8 hit = 0;

    if (key_last && (now == 0))
    {
        hit = 1;        /* a 1 -> 0 falling edge, i.e. just pressed */
    }
    key_last = now;
    return hit;
}

/* ---------- Action functions: the only place real business logic lives ---------- */

/* Entry action (edge type): runs once, only at the moment ST_OFF is entered */
FSM_ACT_DEF(act_enter_off)
{
    (void)arg;                     /* arg unused; the cast only silences the unused-parameter warning */
    LED = 1;                       /* off */
    return FSM_RET_STAY;        /* action only, no state change */
}

/* Entry action (edge type): runs once, only at the moment ST_ON is entered */
FSM_ACT_DEF(act_enter_on)
{
    (void)arg;                     /* arg unused; the cast only silences the unused-parameter warning */
    LED = 0;                       /* on */
    return FSM_RET_STAY;
}

/* Entry action (edge type): runs once at the moment ST_BLINK is entered; records the blink origin */
FSM_ACT_DEF(act_enter_blink)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;

    ctx->blink_mark = app_tick_source();
    LED = 0;
    return FSM_RET_STAY;
}

/* Level action: as long as the machine stays in ST_BLINK, FSM_run calls it once
 * per round - toggling the LED every 500 ms */
FSM_ACT_DEF(act_level_blink)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;
    FSM_tick_t now = app_tick_source();

    if ((FSM_tick_t)(now - ctx->blink_mark) >= 500)
    {
        ctx->blink_mark = now;
        LED = !LED;
    }
    return FSM_RET_STAY;        /* the return value is ignored, anything will do */
}

/* ---------- main ---------- */
void main(void)
{
    TMOD = 0x01;        /* timer 0, 16-bit mode */
    TH0  = 0xFC;        /* 1 ms reload value for the clock in use */
    TL0  = 0x18;
    ET0  = 1;
    EA   = 1;
    TR0  = 1;

    /* Table, initial state, timeout table and tick source bound in one call. attach
     * must come after FSM_init or it is wiped; app_fsm_init fixes that order
     * internally, so the caller does not have to care */
    app_fsm_init(&sm, (void *)&app);

    while (1)
    {
        if (flag_10ms)                     /* 10 ms tick: scan the key */
        {
            flag_10ms = 0;
            if (key_pressed())
            {
                /* post only, do not handle here: dispatch happens in FSM_run below */
                FSM_post(&sm, EV_KEY);
            }
        }

        FSM_run(&sm);        /* the state machine: dispatch + timeout + level action */
    }
}
```

A few details here are easy to overlook but must be copied verbatim:

| Detail | Why |
|---|---|
| Use `app_fsm_init` instead of hand-writing `FSM_init` + `attach` | `FSM_init` clears the timeout fields, so `attach` must follow it; the wrapper fixes the order |
| Disable interrupts before reading `tick_ms`, restore afterwards | A `u16` takes two reads on 8051; an interrupt in between splices together a wrong value |
| Post the key only at the instant of the press | An event is an **edge**, not a **level**; otherwise holding the key jumps through several states |
| Keep posting and running separate | `FSM_post` only registers, `FSM_run` executes; call each once, never substitute one for the other |
| Put the blink toggle in an action, not in the main loop | A state's behaviour belongs to the state; with it in the table the main loop knows nothing about any state |

---
## Chapter 3 Core concepts: taking the example apart

### 3.1 State and event IDs

```c
enum { ST_OFF = 0, ST_ON = 1, ST_BLINK = 2 };
enum { EV_KEY = 0x01 };
```

- States take `0~254`; `255` (`0xFF`) is the dedicated value of `FSM_SAME_STATE`, meaning "do not change state".
- Events take `0x01~0xFB`. `0x00` and `0xFC~0xFF` are used by the framework and are not yours to use:

| Reserved event | Value | Who emits it / what it is for |
|---|---|---|
| `FSM_EV_NONE` | `0x00` | Means "no event"; also the event marker of a **level action row** |
| `FSM_EV_TIMEOUT` | `0xFC` | The timeout expired; emitted inside `FSM_run` |
| `FSM_EV_ENTRY` | `0xFD` | On entering a state; emitted inside the framework |
| `FSM_EV_EXIT` | `0xFE` | On leaving a state; emitted inside the framework |

- IDs **need not be consecutive**, and need not map one-to-one to anything. `EV_KEY = 0x01` is just a name.

### 3.2 Three kinds of table row: told apart by the event column

All four shorthand macros expand to the same four-column entry `FSM_TRANS(state, event, next, action)`: it always takes four arguments and there is **no fifth "action type" argument**. Whether an action is edge-triggered or level-triggered is stated by the event column itself:

| Row type | Macro to use | What the macro fills in | When the action runs |
|---|---|---|---|
| Transition row, with an action | `FSM_TRANS` (full form) | nothing; you write all four columns | once when the event arrives, then the return value decides whether to move |
| Transition row, no action | `FSM_TRANS_NULL` | the action, with `0` | same as above |
| Edge action row | `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` | the `event` and `next` columns | **once**, at the moment of entering / leaving the state |
| Level action row | `FSM_TRANS_LEVEL` | the `event` and `next` columns | **every round** of `FSM_run` while the machine stays in the state |

**Take each parameter apart.** Every macro is just a four-column entry with two columns pre-filled; writing the expansion out shows exactly where each argument lands and what it means:

| What you write | What actually goes into the table | How to read it |
|---|---|---|
| `FSM_TRANS(state, event, next, action)` | `{ state, event, next, action }` | in `state`, on `event`, run `action`; move to `next` only if it returns `MOVE` |
| `FSM_TRANS_NULL(state, event, next)` | `{ state, event, next, 0 }` | in `state`, on `event`, run nothing and move straight to `next` |
| `FSM_TRANS_ENTRY(state, action)` | `{ state, FSM_EV_ENTRY, FSM_SAME_STATE, action }` | run `action` once, the moment the machine enters `state` |
| `FSM_TRANS_EXIT(state, action)` | `{ state, FSM_EV_EXIT, FSM_SAME_STATE, action }` | run `action` once, the moment the machine leaves `state` |
| `FSM_TRANS_LEVEL(state, action)` | `{ state, FSM_EV_NONE, FSM_SAME_STATE, action }` | run `action` once per `FSM_run` round, as long as the machine stays in `state` |

The three action-row macros take only two arguments. `action` is the action function itself - write the bare name of the one defined with `FSM_ACT_DEF`, not a variable. `state` says both "which row this is" and "when `action` is called": `FSM_TRANS_ENTRY(ST_ON, act_enter_on)` reads "call `act_enter_on` **when entering** `ST_ON`", not "call it while in `ST_ON`" - it runs at that instant and never again; keeping the state's behaviour going round after round is the level row's job. That is also why the macro pins `next` to `FSM_SAME_STATE`: this row only runs an action, it never moves the machine.

From the example, one row of each kind:

```c
FSM_TRANS_NULL(ST_ON, EV_KEY, ST_BLINK);     /* transition row, no action */
FSM_TRANS_ENTRY(ST_ON, act_enter_on);        /* edge action row */
FSM_TRANS_LEVEL(ST_BLINK, act_level_blink);  /* level action row */
```

The three action row kinds need not spell out the last two columns; use the shorthand macros - `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` / `FSM_TRANS_LEVEL` fill `event` and `next` with fixed values, which removes the two easiest mistakes: forgetting `FSM_SAME_STATE` in `next` jumps to state 0xFF, and writing a business event number in `event` turns the level row into a one-shot transition row. A transition row has no rename-only shorthand: write `FSM_TRANS(state, event, next, action)` with an action, or `FSM_TRANS_NULL(state, event, next)` without one.

**How the shorthands relate to the full form.** Only `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` / `FSM_TRANS_LEVEL` pin down both `event` and `next`; `FSM_TRANS_NULL` merely fills the action with `0`, so you still have to get the other columns right. A transition with an action has no shorthand - write `FSM_TRANS`: it shows you the four-column structure the shorthands expand to, and it is the only spelling for "transition + action".

**How to choose:**

- Something done once "the moment a threshold is crossed" (light an LED, set a flag, clear a counter, print a line) -> edge (`FSM_EV_ENTRY`).
- Something that must be maintained for as long as the machine stays in the state (refresh outputs every round, toggle by time, poll inputs) -> level (`FSM_EV_NONE`).
- When unsure, ask: **"What happens if this is not done?"** If skipping it is wrong, make it level; if it is only "a record", make it edge.

The 500 ms toggle of `ST_BLINK` in the example is a level action: the toggling logic lives in `act_level_blink`, and the main loop knows nothing about "slow blink" at all. **A state's behaviour is collected into the table - that is the whole point of the framework.**

Three constraints on level actions:

| Constraint | Reason |
|---|---|
| The return value is ignored, and it does not reset the timeout | Returning `STAY` every round would make the timeout never expire |
| Changing state is allowed, but know the consequences | `FSM_goto` changes it immediately and runs no entry/exit actions; `FSM_send_event` posts an event, which goes through the full transition next round |
| At most one per state | `FSM_run` scans the whole table every round; fewer rows means less overhead |

### 3.3 Action return values

The action signature is fixed at `FSM_ret_t name(void *arg)` - declare with `FSM_ACT_PROTO(name)` and define with `FSM_ACT_DEF(name)`, so the signature is written in one place only and the two sides cannot disagree. Return one of three values:

| Return value | What the framework does next |
|---|---|
| `FSM_RET_MOVE` | **Transfer allowed**. If the row's `next_state` is not `FSM_SAME_STATE`, the state really changes |
| `FSM_RET_STAY` | Handled, **vetoes the row's `next_state`**, stays in the current state, but the timeout counter **restarts** |
| `FSM_RET_UNHANDLED` | Treat as not having received the event; no state change, the timeout counter **keeps running** |

These rules **only mean anything for the action of a transition row**:

- **Edge action rows** (`FSM_EV_ENTRY` / `FSM_EV_EXIT`): the return value is ignored, and `next_state` must be `FSM_SAME_STATE`, so no second transition can happen. Write `STAY` by convention.
- **Level action rows** (`FSM_EV_NONE`): the return value is discarded outright and does not affect the timeout.

The most common mistake: **the row says `next_state = ST_ON` but the action returns `STAY`** -> the state will not change. The target state in the row only says "where it is allowed to go"; the return value decides whether it actually goes.

The two names are deliberately chosen to look unlike: `MOVE` (go) and `STAY` (stay). Earlier versions used `TRANSIT` / `HANDLED`, which differ from `STAY` by only a few letters, so a quick scan could read "stay put" as "transfer allowed"; the symptom is a state that never leaves and re-posts the same event forever.

From the example:

```c
/* Entry action: next_state is FSM_SAME_STATE, so no state change is intended;
 * STAY is therefore the only correct choice */
FSM_ACT_DEF(act_enter_on)
{
    (void)arg;                     /* arg unused; the cast only silences the unused-parameter warning */
    LED = 0;
    return FSM_RET_STAY;
}
```

If a business event should only transfer when a condition holds, write it like this:

```c
FSM_ACT_DEF(act_key_check)
{
    if (/* condition not met, do not transfer this time */)
    {
        return FSM_RET_UNHANDLED;   /* as if the key was not pressed; timeout keeps counting */
    }
    return FSM_RET_MOVE;         /* condition met, move to the row's next_state */
}
```

Summary of the three cases:

| Row `action` | Action return value | Result |
|---|---|---|
| `0` (no action) | - | transfers when `next_state != SAME`, swallows the event when `== SAME` |
| a function | `MOVE` | transfers to `next_state` |
| a function | `STAY` / `UNHANDLED` | no transfer |

The return value can only decide "may this row transfer"; the target state is always the one hard-coded in the table. To pick a different rule at run time, or to notify another instance, you need `FSM_send_event` or `FSM_goto` - see [3.7 "What happens after an action"](#what-happens-after-an-action-three-paths-to-choose).

### 3.4 The host function FSM_run

```c
FSM_ret_t FSM_run(FSM_machine_t *sm);
```

Each round it does three things in a fixed order:

```
(1) pending event -> lookup and dispatch (may transfer, and runs EXIT / ENTRY actions), at most one per round
(2) advance the timeout -> on expiry dispatch FSM_EV_TIMEOUT, which goes through the (1) flow once more
(3) run the current state's level action
```

The order is deliberate:

- **(1) first**: events such as keys and timeouts are handled first, so this round's transitions happen first.
- **(2) after (1)**: a state just transitioned into has a freshly reset counter, so it cannot time out in the same round.
- **(3) last**: a state entered this round can refresh its outputs this round, without waiting for the next one.

Events are posted with `FSM_send_event` (or the shorthand `FSM_post` when there is no argument); `FSM_run` merely consumes them. At most one event per round: an event posted inside an action is left for the next round. That rule is what makes "change state inside an action, run the new state's actions next round" hold, and it removes any possibility of recursive dispatch.

Return value: the dispatch result of this round's event (or timeout event); when neither happened it returns `FSM_RET_UNHANDLED`. In most cases you simply ignore it; you only need it for "do something else when a timeout fires":

```c
if (FSM_run(&sm) != FSM_RET_UNHANDLED)
{
    /* an event was handled this round, or a timeout just fired */
}
```

With `FSM_USE_TIMEOUT == DIS` step (2) is skipped automatically; `FSM_run` works as usual and the main loop needs no change at all.

### 3.5 Transition table: one row per rule

Always write the table with this set of macros:

```c
FSM_TRANS(current_state, event, target_state, action)   /* transition row, with an action */
FSM_TRANS_NULL(current_state, event, target_state)      /* transition row, no action */
FSM_TRANS_ENTRY(current_state, action)                  /* entry action row */
FSM_TRANS_EXIT(current_state, action)                   /* exit action row */
FSM_TRANS_LEVEL(current_state, action)                  /* level action row */
```

All four `FSM_TRANS_*` macros specialise `FSM_TRANS`: `FSM_TRANS_NULL` fills the action with `0`, and the last three pin down both the `event` and `next` columns. A transition with an action has no shorthand - its arguments are identical to `FSM_TRANS`, so an extra name would only add a meaningless choice; write `FSM_TRANS` directly.

Lookup rules:

- **Linear scan from the first row, returning the first row whose `(state, event)` matches.** So if the same combination is written twice, the second one can never be reached.
- The table length limit is 255 (`table_size` is a `u8`).
- When no row matches, `FSM_RET_UNHANDLED` is returned and nothing happens.
- **Level rows never take part in event dispatch**: only an exact event number match counts, and a business event can never hit `FSM_EV_NONE` (`0x00`), so a level row is executed only by step (3) of `FSM_run`.

Habits for writing tables:

1. **Business transitions first, edge and level actions after** (purely for readability; the search order does not change the result).
2. For an unconditional transition, write the action as `0` and save a function.
3. `next_state` has only two forms: `FSM_SAME_STATE` (no state change) or a real state ID. **Edge / level rows must use `FSM_SAME_STATE`**; `FSM_TRANS_ENTRY` / `FSM_TRANS_EXIT` / `FSM_TRANS_LEVEL` already fill it in, so you never write it yourself.

### 3.6 Timeout: two tables working together

Timeouts are implemented by **two tables** cooperating, which is the easiest place to get confused, so keep them apart:

| Table | The question it answers | Contents in the example |
|---|---|---|
| Timeout table `timeout_table` | "how long may this state stay" | `ST_ON` 10000 ticks, `ST_BLINK` 10000 ticks |
| Transition table `trans_table` | "where to go and what to do when it expires" | `FSM_TRANS_NULL(ST_ON, FSM_EV_TIMEOUT, ST_OFF)` |

**The timeout table only holds durations, never destinations.** When the time is up, the framework synthesizes an `FSM_EV_TIMEOUT` event and runs a normal dispatch, so the destination is written in the transition table as usual.

Writing `ticks` as `0` in the timeout table, or leaving a state out of it entirely, both mean **that state has no time limit** (`ST_OFF` in the example is not in the table).

#### Who advances the counter

**`FSM_run` advances it automatically every round** (step 2); you never do it yourself. The advancing logic is an internal function of `FSM_run`, not exposed, so there is no chance of "advancing it twice" - the main loop has no second entry point at all.

#### Tick source

The framework never produces time itself; it only calls the function you registered to read a "free-running counter":

```c
static FSM_tick_t app_tick_source(void)   /* in the example, reads tick_ms accumulated by the 1 ms ISR */
```

**How long one tick lasts is entirely up to your tick source**: 1 ms in the example, so 10000 means 10 s. To save Flash, make it 10 ms per tick and then 1000 means 10 s.

Requirements for the tick source:

- Free-running, arbitrary origin, **wraparound allowed** (the framework computes differences with unsigned arithmetic, so wraparound is safe);
- Short and non-blocking; usually just reading one variable;
- A read that cannot complete in a single access (a `u16` read takes two on 8051) must be atomic - see the interrupt-disabling snippet in the example.

#### When the counter restarts

| Moment | Effect |
|---|---|
| After both `attach` calls | Starts immediately from the current instant |
| A successful transition (including `MOVE` + `FSM_SAME_STATE`) | Enters the new state, **recomputes the limit for the new state** and restarts |
| An event handled without a state change (`STAY`) | Counts as "activity": **only the cursor is reset**, the limit does not need to change |
| `FSM_goto` | Recomputes the limit for the new state and restarts |
| A manual `FSM_timeout_restart` | Only resets the cursor, **the limit keeps its old value**; to recompute it for the current state use `FSM_timeout_on_state_change` |
| **A level action** | **Never resets**; the return value is ignored |

Only events returning `UNHANDLED` leave the counter untouched. So operations like "a key pressed in steady-on that causes no state change" naturally push the timeout back, and no explicit reset is needed in the action.

#### Two numeric bounds

- The more often `FSM_run` is called, the more punctual the timeout, but **calling it slowly does not affect correctness**, only accuracy: called every 100 ms, a 10 s timeout is at worst 100 ms late.
- The difference window is bounded by the width of `FSM_tick_t`: `ticks` plus "the largest gap between two `FSM_run` calls" must stay inside the range that type can represent, otherwise the difference wraps and the timeout is postponed by a full wrap period. For longer waits either widen `FSM_TICK_TYPE` (32-bit already by default off 8051) or use a coarser tick (e.g. 1 tick = 10 ms).

### 3.7 Entry and exit actions, and when they are worth it

An entry action (edge type) runs once at the moment the state is entered; in the example it initializes the output to that state's starting value:

```c
FSM_ACT_DEF(act_enter_blink)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;

    ctx->blink_mark = app_tick_source();   /* record the origin; slow blink counts from here */
    LED = 0;
    return FSM_RET_STAY;
}
```

After entry, the level action `act_level_blink` maintains it every round. **"Set the initial value on entry + maintain it with a level action while staying" is the most common pairing.**

An exit action (`FSM_EV_EXIT`) is edge type as well and runs once at the moment the state is left. The example does not use one, because the entry actions of all three states already set the outputs completely and no cleanup is needed.

#### Is an exit action worth keeping

Yes, but only two scenarios are genuinely irreplaceable:

| Scenario | Why a level action cannot replace it |
|---|---|
| Statistics / logging at the departure moment | "Leaving" is an instant, while a level action can only express "still here". E.g. measuring how long a state was occupied, or printing "leaving RUN" over the UART |
| Safety interlock / reverse cleanup | Some outputs must be withdrawn the instant the state is left, and cannot wait for the next state's action. E.g. a relay must open the instant `ST_HEAT` is left |

Everything else is covered by level actions. So the division of labour is:

- Entry action -> set initial values (common)
- Level action -> maintain while staying (common)
- Exit action -> only when "something must happen at the instant of leaving" (rare)

Writing them:

```c
FSM_TRANS_EXIT(ST_RUN,  act_exit_run),    /* the next column is filled with FSM_SAME_STATE by the macro */
FSM_TRANS_ENTRY(ST_RUN, act_enter_run),
```

The full execution order of one successful transition:

```
business action -> EXIT(old state) -> update current_state -> recompute limit + restart timeout -> ENTRY(new state) -> trace callback
```

| Rule | Explanation |
|---|---|
| `next_state` of edge / level rows must be `FSM_SAME_STATE` | They are dispatched internally, their return value is ignored and no second transition happens |
| ENTRY of the initial state | Triggered by `FSM_init` (or `app_fsm_init`), with `arg` = `user_data`; ENTRY / EXIT during a transition receive `user_data` as well, regardless of which event caused it |
| `FSM_goto` | Forces a state change, **triggering no EXIT / ENTRY**; suited to "quietly change state" |

#### What happens after an action: three paths to choose

There are three ways for an action to "want to change state"; they actually serve different purposes, so do not mix them:

| Means | The question it answers | Cost |
|---|---|---|
| `return FSM_RET_MOVE` | This row **allows** the transition, to the `next_state` written in the table | No extra cost, **the default choice** |
| `FSM_send_event(sm, event, arg)` / `FSM_post(sm, event)` | Posts a new event that hits **another** row next round | One more table row and one more scan round |
| `FSM_goto(sm, new_state)` | Rewrites `current_state` directly and recomputes the timeout limit for the new state | **No lookup, no EXIT / ENTRY, no trace** |

**Rule of thumb**: ask "is the rule I want to take next already written in the current row?"

- **Yes** -> `return FSM_RET_MOVE`. That is the default answer and covers the vast majority of cases.
- **No** -> post an event. Typical situations: another rule must be hit, a different `arg` must be carried, the move must be deferred one round, or **another instance** must be notified.
- **Bypass EXIT / ENTRY and change silently** -> `FSM_goto`. Only when entry/exit actions genuinely should not run.

Why `MOVE` is sometimes not enough - two hard limits:

1. **The target state is a compile-time constant.** The framework takes the target as `new_state = t->next_state` inside `FSM_dispatch`; the action's return value can only express "allowed / not allowed" and **can never select a dynamic target**. To branch to different states at run time based on data, you must post events that hit different rows, or use `FSM_goto`.
2. **The return value only affects your own instance.** When several machines cooperate, "machine A notifies machine B from its action": whatever A returns takes effect on A's own `current_state`; notifying B requires `FSM_send_event(&sm_b, ...)`.

Conversely, the value of `FSM_send_event` is **not** in making transfer decisions; it is the **single entry point** for events. Key scans, UART interrupts, timer expiry, other modules, other instances - none of these are action functions, none can supply a return value, and all must push events in by posting. So it and the return value are the two ends of one pipeline: posting is the gate at the entrance, the return value is the valve at the exit.

**When not to use `FSM_send_event`**: when the rule you want to take from inside an action is already written in the current row. Posting then is a pure detour - one more table row, one more scan round, one more event number, and nothing gained:

```c
/* Right: return value, 1 table row, done this round */
FSM_TRANS(ST_MEASURE, EV_DONE, ST_REPORT, act_measure)

FSM_ACT_DEF(act_measure)
{
    /* ... measure, produce the result ... */
    return FSM_RET_MOVE;        /* follow ST_REPORT from the table */
}

/* Wrong: the same requirement, self-posted, 2 table rows, one extra round */
FSM_TRANS(ST_MEASURE, EV_DONE,     FSM_SAME_STATE, act_measure)   /* this row never transfers; malformed on purpose */
FSM_TRANS_NULL(ST_MEASURE, EV_INTERNAL, ST_REPORT)              /* purely for the detour */

FSM_ACT_DEF(act_measure)
{
    app_ctx_t *ctx = (app_ctx_t *)arg;   /* the instance address lives in the context */
    /* ... measure, produce the result ... */
    FSM_send_event(ctx->sm, EV_INTERNAL, arg);
    return FSM_RET_STAY;              /* no transfer this round; it happens next round */
}
```

The malformed row above has no alternative: a transition with an action can only be written as `FSM_TRANS`, since no shorthand can fill `next` with the target state for you, so `FSM_SAME_STATE` has to be spelled out and the row is obviously "broken on purpose". That is exactly the benefit of dropping the rename-only shorthand - the name no longer promises what it cannot deliver.

None of the three **ever** runs the new state's actions in the same round: `FSM_run` handles at most one event per round, so an event posted inside an action necessarily waits for the next round. That is precisely the "update state inside an action, enter the new state on the next scan" pattern.

> The action signature is `FSM_ret_t f(void *arg)`, so it cannot reach `sm`. To use `FSM_send_event` or `FSM_goto`, put the instance address into the application context that `arg` points to.

---

## Chapter 4 Engineering practice

### 4.1 Multiple state machines and copying the template

`fsm_app.h` and `fsm_app.c` are **a template pair**, not the only table file in a project. When a project has several peripherals or several unrelated state machines, copy the same structure into several pairs: `fsm_led.h/.c`, `fsm_key.h/.c`, `fsm_uart.h/.c`. Each pair is its own compilation unit, defines its own states, events and tables, and never references the other pair's IDs.

The point of this is structural decoupling:

- Adding a peripheral touches only its own pair of files, never another pair's tables;
- IDs are independent, so growing or shrinking one peripheral's table cannot affect another;
- Separate compilation units mean editing A's table does not force B to recompile.

**Read before copying the template: what must be renamed.** Copying `fsm_app.h/.c` without renaming is the most common - and hardest to diagnose - mistake with this framework: its symptom is usually not an error message but **silently using the other table**. When producing a second pair of files, work through this table before compiling:

| Item | Must rename? | Consequence if you do not | Example |
|---|---|---|---|
| **The header's include guard** | **Yes** | Both headers are called `FSM_APP_H`, so the preprocessor **skips the second file entirely**; your states and events vanish and you get a wall of "undeclared identifier" errors | `FSM_APP_H` -> `FSM_LED_H`, `FSM_KEY_H` |
| **Enum and macro names** | **Yes** | Names must be unique within a compilation unit. If `main.c` includes both headers, the two `EV_KEY`s collide and compilation fails outright | Prefix them: `LED_EV_KEY`, `KEY_EV_KEY`, `LED_ST_IDLE` |
| **Table and init function names** | **Yes** | Both have external linkage; duplicates become a "redefinition" error at link time, and if it somehow links, two instances bind to the same table | `trans_table` -> `led_trans_table`, `timeout_table` -> `led_timeout_table`, `app_fsm_init` -> `led_fsm_init` |
| **The numeric state IDs** | No | Every instance has its own `current_state`, so duplicated IDs cannot cross-talk | each may start at 0 |

A complete rename list (for the LED pair):

| In the template | Rename to | Where it appears |
|---|---|---|
| `#ifndef FSM_APP_H` / `#define FSM_APP_H` | `#ifndef FSM_LED_H` / `#define FSM_LED_H` | first and last line of `fsm_led.h` |
| `EV_KEY`, `ST_INIT`, ... | `LED_EV_KEY`, `LED_ST_INIT`, ... | header enums + tables + actions |
| `act_example` etc. | `led_act_example` etc. | header prototypes + `.c` definitions + table rows |
| `trans_table` / `timeout_table` | `led_trans_table` / `led_timeout_table` | `.c` definitions + `.h` declarations + the `init` body |
| `app_fsm_init` | `led_fsm_init` | `.c` definition + `.h` declaration + the call in `main.c` |

`#include "fsm_app.h"` must become `#include "fsm_led.h"` too - this line is the easiest to forget, and forgetting it produces "implicit declaration" warnings in `main.c` with undefined run-time behaviour.

Every instance is declared with `FSM_MACHINE_DEF(name)`, which expands to `static FSM_machine_t FSM_RAM name`. The storage class comes from the platform (`xdata` on 8051, empty on ARM), so one `main.c` ports between cores without a single edit.

### 4.2 Switches

All three switches are always defined in `fsm_platform.h`, with values `ENA` / `DIS` only:

```c
#define FSM_USE_ENTRY_EXIT   ENA    /* entry/exit actions, current default */
#define FSM_USE_TIMEOUT      DIS    /* state timeout, current default; chapter 2's example needs ENA */
#define FSM_DEBUG            DIS    /* transition tracing; set ENA when needed */
```

Always test with `#if (FSM_XXX == ENA)`, **never `#ifdef`**: the macro is always defined, so `#ifdef` is always true.

Before flipping a switch, separate two cases: **things the template already wraps in `#if`** disappear on their own; **things you wrote outside `#if`** must be removed together with their companions, or you leave uncalled code behind and get link warnings.

| To turn off | Just flip the switch | What you still have to remove |
|---|---|---|
| Entry / exit actions | `FSM_USE_ENTRY_EXIT = DIS`: `FSM_fire` is compiled out and the `FSM_EV_ENTRY` / `FSM_EV_EXIT` rows are no longer dispatched | The ENTRY / EXIT rows in your table - harmless if kept, removed only to save ROM |
| State timeout | `FSM_USE_TIMEOUT = DIS`: the timeout table, both `attach` calls and step (2) of `FSM_run` are compiled out; the main loop needs no change | Your own tick source function (e.g. `app_tick_source`) and its declaration in `fsm_app.h` |
| Transition tracing + table validation | `FSM_DEBUG = DIS` (the current default): `FSM_trace`, `FSM_validate`, `FSM_valid_err` / `FSM_valid_row` are all compiled out | Nothing; `FSM_TRACE_SET(...)` expands to an empty statement and the callback may stay without affecting linking - wrapping it in `#if` only saves ROM |

All three switches are zero-cost conditional compilation: a disabled feature generates no code and occupies no instance RAM. With timeouts off, step (2) of `FSM_run` together with the counter-advancing function is compiled out, and the main loop does not change by a single character.

`FSM_DEBUG` also owns table validation: with `ENA`, `FSM_init` and `FSM_timeout_attach` each validate the tables once at the end and store the result in `FSM_valid_err` / `FSM_valid_row` (see [Chapter 13](#chapter-13-table-validation)). Turn it on while debugging and "the table is wrong" turns from "weird behaviour" into "an error code sitting in a variable".

### 4.3 Porting to other platforms

All storage-area qualifiers live in `fsm_platform.h`:

| Macro | C51 | SDCC | Other platforms |
|---|---|---|---|
| `FSM_CODE` | `code` | `__code` | empty |
| `FSM_ROM_PTR` | `code` | `__code` | empty |
| `FSM_DATA_PTR` | empty | empty | empty |
| `FSM_RAM` | `xdata` | `__xdata` | empty |

`FSM_CODE`, `FSM_ROM_PTR`, `FSM_DATA_PTR` and `FSM_RAM` all expand per platform automatically, and all of them can be overridden with a compiler option before including `fsm_platform.h` (each is guarded by `#ifndef`), e.g. `-DFSM_CODE=`, `-DFSM_RAM=`. The width of the timeout tick type is set by `FSM_TICK_TYPE` (defined in `fsm.h`): `u16` by default on 8051 and `unsigned long` elsewhere, about 49.7 days at 1 ms resolution.

**No line of any `.c` / `.h` needs changing** - only the values of those macros. On a 32-bit platform `FSM_CODE` and `FSM_ROM_PTR` expand to nothing, `const` is supplied at the declaration, the type automatically becomes an ordinary pointer, and the const array naturally lands in the read-only section.

Two practical suggestions for 8051:

- The template's `main.c` declares the instance with `FSM_MACHINE_DEF(sm)`, which expands to `static FSM_machine_t xdata sm;` - on 8051 the instance lands in external data memory, leaving internal RAM to the stack and temporaries. Modern 8051 cores generally have on-chip XRAM; if the part in use really has no usable XRAM, define `FSM_RAM` as empty in `fsm_platform.h` (or pass `-DFSM_RAM=`) and the instance falls back to internal RAM at the cost of tighter space.
- The instance's storage area is defined in exactly one place: `FSM_RAM` in `fsm_platform.h`. To change it (`data`, `xdata`, or nothing), change that one line; `main.c` and every instance declaration stay untouched.

### 4.4 Troubleshooting checklist

| Symptom | Most likely cause |
|---|---|
| An event is posted but nothing happens | No `(current state, that event)` row in the table; or a wrong state / event ID; or `FSM_send_event` was called but `FSM_run` was never called afterwards |
| `FSM_send_event` returns 0 | The event posted last round has not been consumed by `FSM_run`; the slot holds one event, so call `FSM_run` first, then post |
| An event only takes effect one round late | Normal: `FSM_send_event` only registers; dispatch happens in the next `FSM_run` |
| Something happens but the state does not change | The action returned `STAY`, or returned `MOVE` while the row says `FSM_SAME_STATE` |
| An event posted inside an action costs an extra round | When the rule is already written in the current row, do not post; just `return FSM_RET_MOVE` |
| Wrong state entered | The same `(state, event)` is written in two rows; the first one is the one that matches. With `FSM_DEBUG = ENA`, `FSM_valid_err` reports `FSM_VAL_DUP_RULE` |
| Behaviour is wrong after power-up and you suspect the table itself | With `FSM_DEBUG = ENA`, check `FSM_valid_err` / `FSM_valid_row`; anything non-zero means the table is broken (see [Chapter 13](#chapter-13-table-validation)) |
| The timeout never fires | 1) the two `attach` calls inside `app_fsm_init` are still commented out; 2) that state's `ticks` is 0 or the state is not in the timeout table; 3) the main loop does not call `FSM_run`; 4) the transition table has no `FSM_EV_TIMEOUT` row |
| The level action runs every round but outputs do not refresh | The level row's `next_state` is not `FSM_SAME_STATE`; or the event column was mistakenly written as a business event number, turning it into a transition row |
| The level action changed state but entry/exit actions did not run | The level action used `FSM_goto`, which deliberately triggers no ENTRY / EXIT |
| `FSM_run` is called but timeouts are inaccurate | The tick source is not running (timer never started), or the `ticks` unit does not match the tick source unit |
| A state times out immediately on entry | Hand-writing `FSM_init` + `attach` and putting `attach` first; using `app_fsm_init` avoids this |
| A timeout is occasionally hundreds of ms early | A tick-source read that cannot complete in a single access (e.g. a `u16` read on 8051) is not protected by a critical section, causing a torn read |
| A timeout should fire but does not | `FSM_run` was not called for a long time, so the difference went outside the range `FSM_tick_t` can represent |
| A timeout is postponed for no obvious reason | Some event was `STAY` in the meantime, which by design resets the counter |
| After calling `FSM_timeout_restart` manually, the new state's timeout value is not in effect | It only resets the cursor and does not recompute the limit; after changing `current_state` use `FSM_timeout_on_state_change` |
| Holding the key jumps through several states | Events are edge-triggered, not level; the sampling must detect "just pressed" |
| The entry action does not run | `FSM_goto` was used (it deliberately triggers no ENTRY / EXIT); or the table is missing the `FSM_EV_ENTRY` row |
| The entry action does not run after power-up | `app_fsm_init` (or `FSM_init`) was not called, so the instance was never initialized |
| The table eats a lot of RAM | The table definition is missing `FSM_CODE`, so it landed in internal RAM |
| After copying a second table pair, the link reports "redefinition" | `trans_table` / `timeout_table` / `app_fsm_init` were not renamed, so two external symbols collide |
| States and events in the second header are "undeclared" | The include guard is still `FSM_APP_H`, so the second header is skipped entirely |
| Two machines behave as if cross-wired | Both instances bound to the same table: `app_fsm_init` still hard-codes the same table names |

### 4.5 File responsibilities

| File | Responsibility | On a new project |
|---|---|---|
| `fsm.h` | Public interface: types, structs, API declarations, macros | unchanged |
| `fsm.c` | Implementation: lookup, event posting, the host function `FSM_run`, timeout, tracing, table validation | unchanged |
| `fsm_platform.h` | Storage-area macros + the three feature switches | change switches as needed |
| `fsm_app.h` | State / event IDs, action prototypes, table declarations, init function declaration | must change |
| `fsm_app.c` | Transition table (including edge / level action rows), timeout table, init function `app_fsm_init` | must change |
| `main.c` | Hardware, action functions, init, main loop (post events + call `FSM_run`) | must change |

Every placeholder in the three "must change" files carries a comment saying what to fill in. Chapter 2's example can be copied wholesale and then adapted to your own hardware.

---
# Part II API Reference

## Chapter 5 Initialization

### 5.1 app_fsm_init

**In normal use you only call this** (`app_fsm_init` in the template, one per table file):

```c
void app_fsm_init(FSM_machine_t *sm, void *ctx);
```

| Parameter | Meaning |
|---|---|
| `sm` | the state machine instance |
| `ctx` | context pointer, received as `arg` inside action functions |

Returns: nothing.

Internally it does three things in order: `FSM_init` binds the table and initial state, `FSM_timeout_attach` binds the timeout table, `FSM_tick_source_attach` binds the tick source. The table lengths are computed at compile time with `sizeof`, and the ordering of `attach` relative to `FSM_init` is fixed inside it, so the caller neither writes `FSM_TABLE_SIZE` nor risks putting `attach` before `FSM_init`.

This function comes from the template and is renamed by you; it is not part of the framework core. **Why it exists**: the table length can only be computed by the file that defines the table (that is the only place the array definition is visible), and `attach` must follow `FSM_init` - so both naturally belong to one wrapper. The caller therefore ever sees a single entry point.

### 5.2 FSM_init

The lower-level API, called directly only when you must control the init order yourself:

```c
void FSM_init(FSM_machine_t *sm,
              FSM_state_t initial_state,
              const FSM_trans_t FSM_ROM_PTR *table,
              u8 table_size,
              void FSM_DATA_PTR *user_data);
```

| Parameter | Meaning |
|---|---|
| `sm` | the instance, an ordinary struct variable |
| `initial_state` | the state the machine starts in after power-up |
| `table` | the transition table; must be the name of an array in the constant area |
| `table_size` | number of rows; always write `FSM_TABLE_SIZE(table)` |
| `user_data` | user data pointer; the initial ENTRY and every timeout / level / entry / exit action receive it as `arg` |

Returns: nothing.

With `FSM_USE_ENTRY_EXIT` enabled, this dispatches one `FSM_EV_ENTRY` to the initial state.
With `FSM_USE_TIMEOUT` enabled, this **clears the timeout fields and detaches**, so both `attach` calls must come after it.

**There is only one initialization path**: `FSM_init` (normally through `app_fsm_init`).

---

## Chapter 6 Event posting

### 6.1 FSM_send_event

```c
u8 FSM_send_event(FSM_machine_t *sm, FSM_event_t event, void *arg);
```

| Parameter | Meaning |
|---|---|
| `sm` | the instance |
| `event` | event ID, `0x01~0xFB`; passing `FSM_EV_NONE` has no effect |
| `arg` | pointer passed to the action function; when `NULL`, `user_data` is used instead |

It only registers the event: no lookup, no action, no state change. Returns `1` when registered, `0` when the previous event has not yet been consumed by `FSM_run` (the slot holds a single event).

**Posting from an interrupt and posting from an action are both safe**; the event is only consumed by the next `FSM_run`.

### 6.2 FSM_post

Shorthand for `FSM_send_event` that saves the trailing `NULL`:

```c
FSM_post(&sm, EV_KEY);      /* equivalent to FSM_send_event(&sm, EV_KEY, (void *)0) */
```

When `arg` is `NULL` the action receives `user_data`, so the vast majority of posts can simply use `FSM_post`; only "this event must carry data different from the context" needs the full `FSM_send_event`.

---

## Chapter 7 The host function

### 7.1 Signature and parameters

```c
FSM_ret_t FSM_run(FSM_machine_t *sm);
```

| Parameter | Meaning |
|---|---|
| `sm` | the instance |

Returns: the dispatch result of this round's event or timeout event; `FSM_RET_UNHANDLED` when neither fired.

The `arg` received by timeout, level and entry/exit actions is always `user_data`, i.e. the context pointer passed to `FSM_init` / `app_fsm_init`; no second argument can override it. Only the transition action receives the event argument carried by `FSM_send_event`.

### 7.2 Internal order and return value

Internal order: **dispatch a pending event -> advance the timeout -> run the current state's level action**. At most one event per round.

With `FSM_USE_TIMEOUT == DIS`, the "advance the timeout" step is skipped automatically.

**Calling it once per round in the main loop is enough; it is the only mandatory call.** Post events with `FSM_send_event` from 6.1.

---

## Chapter 8 Querying state

### 8.1 FSM_current_state

```c
FSM_state_t FSM_current_state(const FSM_machine_t *sm);
```

| Parameter | Meaning |
|---|---|
| `sm` | the instance |

Returns the current state ID, read-only. **With level actions in place, most "refresh outputs per state" scenarios no longer need it**; use it only for debugging or statistics.

---

## Chapter 9 Timeout API

All of these require `FSM_USE_TIMEOUT == ENA`.

### 9.1 Binding the timeout table and tick source

```c
void FSM_timeout_attach(FSM_machine_t *sm,
                        const FSM_timeout_t FSM_ROM_PTR *table,
                        u8 table_size);
void FSM_tick_source_attach(FSM_machine_t *sm, FSM_tick_src_t src);
```

| Function | Parameters | Effect |
|---|---|---|
| `FSM_timeout_attach` | `table` timeout table, `table_size` row count | Binds the timeout table and starts counting immediately for the current state. `NULL` or 0 disables timeouts |
| `FSM_tick_source_attach` | `src` tick source function | Registers the tick source and uses its current reading as the baseline. `NULL` unregisters |

Returns: nothing.

### 9.2 Restart and recompute

```c
void FSM_timeout_restart(FSM_machine_t *sm);
void FSM_timeout_on_state_change(FSM_machine_t *sm);
```

| Function | Effect |
|---|---|
| `FSM_timeout_on_state_change` | **Recomputes the timeout limit for the current state, then restarts**. Called internally by transitions, `FSM_goto` and both `attach` calls |
| `FSM_timeout_restart` | **Only resets the cursor, does not recompute the limit**. The framework calls it automatically when "an event was handled but the state did not change"; after changing `current_state` yourself, use the one above |

Returns: nothing.

### 9.3 Table length and call order

`table_size` is "how many rows this table has"; never write a literal, write `FSM_TABLE_SIZE(timeout_table)`. The macro expands to `sizeof(array)/sizeof(element)`, computed at compile time, costing no run time. The consequence of a hand-written number: a row is added but the number is not updated, and that extra row can never be reached - with no error reported.

Both `attach` calls must come after `FSM_init` - with `app_fsm_init` the wrapper already guarantees that, so you do not have to think about it.

---

## Chapter 10 Macro reference

How to use the macros and when to pick which is covered in Part I ([3.2](#32-three-kinds-of-table-row-told-apart-by-the-event-column), [3.5](#35-transition-table-one-row-per-rule)); this chapter only lists signatures and where they go, as a reference while writing tables.

### 10.1 Transition table macros

| Macro | Description |
|---|---|
| `FSM_TRANS(state, event, next, action)` | in `state`, on `event`, run `action`; move to `next` only if it returns `MOVE` |
| `FSM_TRANS_NULL(state, event, next)` | in `state`, on `event`, run nothing (`action` = `0`), move straight to `next` |
| `FSM_TRANS_ENTRY(state, action)` | run `action` once when entering `state`; `event` and `next` are filled by the macro |
| `FSM_TRANS_EXIT(state, action)` | run `action` once when leaving `state`; `event` and `next` are filled by the macro |
| `FSM_TRANS_LEVEL(state, action)` | run `action` every round while in `state`; `event` and `next` are filled by the macro |

### 10.2 Timeout table macro

| Macro | Description |
|---|---|
| `FSM_TIMEOUT(state, ticks)` | `ticks` = 0 means the state has no time limit; not part of the `FSM_TRANS_` family |

### 10.3 Action declaration and definition macros

| Macro | Where | Description |
|---|---|---|
| `FSM_ACT_PROTO(name)` | header file | declares an action function |
| `FSM_ACT_DEF(name)` | `.c` file | defines an action function; the body follows directly |

### 10.4 Statement macros

| Macro | Where | Description |
|---|---|---|
| `FSM_post(sm, evt)` | statement | shorthand for `FSM_send_event(sm, evt, NULL)` |
| `FSM_goto(sm, new_state)` | statement | forces a state change without ENTRY / EXIT, and recomputes the timeout limit for the new state and restarts |
| `FSM_TRACE_SET(fn)` | statement | registers / unregisters the trace callback; expands to an empty statement when `FSM_DEBUG == DIS` |

### 10.5 Utility macro

| Macro | Where | Description |
|---|---|---|
| `FSM_TABLE_SIZE(tbl)` | `u8` parameter position | row count; `tbl` must be an array name, not a pointer |

### 10.6 Event column to row type

After expansion, what you write in the `event` column decides the row type:

| `event` | Row type | `next` |
|---|---|---|
| business event (`0x01~0xFB`) | transition row | target state |
| `FSM_EV_TIMEOUT` | transition row (timeout-triggered) | target state |
| `FSM_EV_ENTRY` / `FSM_EV_EXIT` | edge action row | `FSM_SAME_STATE` |
| `FSM_EV_NONE` | level action row | `FSM_SAME_STATE` |

---

## Chapter 11 Types

### 11.1 Integer types

| Type | Actual type | Purpose |
|---|---|---|
| `u8` / `s8` / `u16` / `s16` | 8 / 16-bit integers | these are the only basic types the framework provides, no 32-bit; the timeout tick type is set by `FSM_TICK_TYPE` |

### 11.2 Framework types

| Type | Actual type | Purpose |
|---|---|---|
| `FSM_state_t` | `u8` | state ID |
| `FSM_event_t` | `u8` | event ID |
| `FSM_ret_t` | `u8` | action return value |
| `FSM_action_t` | `FSM_ret_t (*)(void *arg)` | action function pointer |
| `FSM_tick_t` | `FSM_TICK_TYPE` (`u16` by default on 8051, `unsigned long` elsewhere) | tick counter |
| `FSM_tick_src_t` | `FSM_tick_t (*)(void)` | tick source function |
| `FSM_trace_t` | `void (*)(const FSM_trace_info_t *)` | trace callback |

---

## Chapter 12 Debug tracing

Off by default. To watch "how the states jump", set `FSM_DEBUG` to `ENA` in `fsm_platform.h` and register a callback.

### 12.1 Registering the trace callback

```c
static void my_trace(const FSM_trace_info_t *info)
{
    uart_puts("[");    uart_put_dec(info->from);
    uart_puts(" --");  uart_put_hex(info->evt);
    uart_puts("--> "); uart_put_dec(info->to);
    uart_puts("]\r\n");
}

FSM_TRACE_SET(my_trace);    /* register; FSM_TRACE_SET(0) removes tracing */
```

`FSM_TRACE_SET` expands to an empty statement when `FSM_DEBUG == DIS`, so this line needs no `#if`; the switch is changed in exactly one place, `fsm_platform.h`. The callback itself can also skip the `#if`: with tracing off nothing references it, and wrapping it only saves ROM.

### 12.2 Callback fields

| Field | Type | Meaning |
|---|---|---|
| `sm` | `FSM_machine_t *` | which instance (used to tell instances apart) |
| `from` | `FSM_state_t` | state before the transition |
| `to` | `FSM_state_t` | state after the transition |
| `evt` | `FSM_event_t` | event number that caused the transition |

### 12.3 Three constraints

- **It fires once, only after a real state change.** An unhandled event, an action returning `STAY`, and `MOVE` with a `FSM_SAME_STATE` target all produce no trace.
- `evt` is the only way to tell "timeout jump" from "key jump":

```
[TRACE] 1 --0xFC--> 0      <- 0xFC is FSM_EV_TIMEOUT, jumped due to timeout
[TRACE] 1 --0x01--> 2      <- 0x01 is EV_KEY, jumped due to the key
```

- `info` lives on the stack of the dispatch and becomes invalid as soon as the callback returns, so **never keep the pointer for later use**; and do not call `FSM_run` inside the callback (it would re-enter dispatch). Posting events (`FSM_send_event`) inside the callback is safe - they are only consumed in the next round.

---

## Chapter 13 Table validation

Off by default, controlled by the same `FSM_DEBUG` switch as tracing. It targets the deepest weakness of the framework: **a wrong table never warns, it just misbehaves**. Once enabled, `FSM_init` and `FSM_timeout_attach` each validate once at the end and turn the invisible mistake into an error code.

### 13.1 What is checked

`FSM_validate(sm, &row)` scans both tables read-only: it runs no action and leaves the instance untouched.

| Code | Meaning | Typical cause |
|---|---|---|
| `FSM_VAL_OK` | passed | - |
| `FSM_VAL_EMPTY_TABLE` | transition table NULL or size 0 | `FSM_init` was given NULL or 0 |
| `FSM_VAL_BAD_STATE` | state column or initial state is `FSM_SAME_STATE` | a row's state left blank; a wrong initial state passed to `FSM_init` |
| `FSM_VAL_DUP_RULE` | the same `(state, event)` appears twice | a copied row kept the old event number. `FSM_find` returns the first match, so the later row never runs |
| `FSM_VAL_DEAD_RULE` | transition row with `FSM_SAME_STATE` and no action | `FSM_TRANS_NULL` with a `FSM_SAME_STATE` target |
| `FSM_VAL_EDGE_NEXT` | ENTRY / EXIT row whose `next_state` is not `FSM_SAME_STATE` | a hand-written row without `FSM_SAME_STATE` |
| `FSM_VAL_EDGE_NO_ACTION` | ENTRY / EXIT row without an action | written as `FSM_TRANS_ENTRY(st, 0)` |
| `FSM_VAL_LEVEL_NEXT` | level row whose `next_state` is not `FSM_SAME_STATE` | the level row was turned into a transition row |
| `FSM_VAL_LEVEL_NO_ACTION` | level row without an action | written as `FSM_TRANS_LEVEL(st, 0)` |
| `FSM_VAL_TIMEOUT_DUP` | the same state registered twice in the timeout table | a copied timeout row kept the old state |
| `FSM_VAL_TIMEOUT_NO_ROW` | timeout registered but no matching `FSM_EV_TIMEOUT` row | only `FSM_TIMEOUT(st, n)` was added, with nowhere to go on expiry |

These are **not** errors - do not "fix" the table because of them:

- a level row may appear several times for one state, since every level row runs each cycle, so level rows are exempt from the duplicate check;
- `FSM_TIMEOUT(st, 0)` means "no limit for this state" and is legal;
- a state absent from the timeout table is not an error; it simply takes no part in timeouts.

### 13.2 Reading the result

No manual call to `FSM_validate` is needed - read the two globals after initialization:

```c
if (FSM_valid_err != FSM_VAL_OK)
{
    /* FSM_valid_row is the offending index: a transition-table index for
     * row errors, a timeout-table index for FSM_VAL_TIMEOUT_*, and
     * FSM_VAL_NO_ROW when there is no specific row */
    uart_printf("FSM table error %d at row %d\r\n",
                FSM_valid_err, FSM_valid_row);
}
```

The cheapest use is a breakpoint right after `app_fsm_init`, or dumping the code over UART or an LED. **The two globals are shared by all instances and hold the result of the instance initialized last** - with several instances, inspect each one right after its own init instead of waiting until all of them are done.

### 13.3 When it runs and what it costs

- **Called automatically**: once at the end of `FSM_init`, once more at the end of `FSM_timeout_attach` (the two timeout checks only become possible once the timeout table is bound).
- **Exists only when `FSM_DEBUG == ENA`**: with `DIS`, the function body, both result variables and both calls are compiled out, so a normal build pays zero ROM and zero RAM.
- Complexity is O(n^2), but it runs once at start-up and never in the main loop; even a table of a hundred rows only costs a little extra boot time.

---

# Appendix A Authoring conventions

The rules this manual is organised by; follow them when editing it:

| Convention | Content |
|---|---|
| Two parts, one job each | Part I covers **principles, usage and trade-offs**; Part II covers **signatures, parameters, return values and side effects**. A fact appears only in the section that owns it; everywhere else carries a cross-reference |
| One fact, one home | Test: a reader asking "why is it designed this way" goes to Part I; a reader asking "what is this parameter" goes to Part II. Writing both means two places that will drift apart |
| Numbering | Three levels - part / chapter / section - **numbered continuously across parts** (Part II continues from chapter 5) so chapters can reference each other |
| Section shape | State the conclusion first (one sentence), then expand, then close with a table or code; headings are noun phrases, not slogans |
| Fixed terminology | table row, transition row, edge action row, level action row, instance, context - one name per concept throughout |
| Bilingual symmetry | The Chinese and English manuals have matching chapters and sections, with the same count and the same meaning; never add or drop content on one side only |
| The example appears once | The complete example lives in chapter 2; later chapters quote fragments only, saying that they come from chapter 2 |
