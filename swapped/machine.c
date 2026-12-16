/*
 * Auto-generated C99 state machine implementation for Controller.
 *
 * This file is emitted by the built-in `c` template and pairs with
 * `machine.h`. Do not edit generated source directly; change the FCSTM
 * DSL/model and regenerate this file instead. The generated runtime is
 * self-contained and does not depend on pyfcstm or third-party runtime
 * packages.
 */

#include "machine.h"

#include <math.h>
#include <float.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#if !defined(PYFCSTM_GENERATED_NO_HEAP)
#include <stdlib.h>
#endif
#include <string.h>

#if defined(_MSC_VER) && !defined(__clang__) && (_MSC_VER < 1900)
#define PYFCSTM_GENERATED_VSNPRINTF _vsnprintf
#else
#define PYFCSTM_GENERATED_VSNPRINTF vsnprintf
#endif

#if defined(__GNUC__) || defined(__clang__)
#define PYFCSTM_GENERATED_UNUSED __attribute__((unused))
#else
#define PYFCSTM_GENERATED_UNUSED
#endif

/* Guards and actions of the generated model; they receive the public machine type. */
typedef int (*_ControllerMachineGuardFn)(ControllerMachine *machine, const ControllerMachineVars *scope, int *result);
typedef int (*_ControllerMachineActionFn)(ControllerMachine *machine, ControllerMachineVars *scope);

/* Events of one cycle: a bitset once there are enough of them, else a short list of ids. */
enum {
    CONTROLLER_MACHINE_EVENT_COUNT_INTERNAL = 2,
    CONTROLLER_MACHINE_EVENTSET_SMALL_ARRAY_THRESHOLD_INTERNAL = 8,
    CONTROLLER_MACHINE_EVENTSET_BITSET_LIMIT_INTERNAL = 256,
    CONTROLLER_MACHINE_EVENTSET_WORD_BITS_INTERNAL = (int)(sizeof(unsigned long) * 8u),
    CONTROLLER_MACHINE_EVENTSET_BITSET_WORDS_INTERNAL =
        1
};

typedef struct _ControllerMachineEventSet {
    unsigned long bitset[CONTROLLER_MACHINE_EVENTSET_BITSET_WORDS_INTERNAL];
    int ids[2];
    size_t count;
    int use_bitset;
} _ControllerMachineEventSet;


/* Frame modes. RM_NONE only marks a region branch that holds no frame at all. */
enum {
    CONTROLLER_MACHINE_K_ACTIVE = 0,
    CONTROLLER_MACHINE_K_AFTER_ENTRY = 1,
    CONTROLLER_MACHINE_K_INIT_WAIT = 2,
    CONTROLLER_MACHINE_K_POST_CHILD_EXIT = 3,
    CONTROLLER_MACHINE_K_RM_NONE = 4
};
/* Outcomes of the execution level (the simulator's _STABLE, _ENDED, ...). */
enum {
    CONTROLLER_MACHINE_K_O_STABLE = 0,
    CONTROLLER_MACHINE_K_O_ENDED = 1,
    CONTROLLER_MACHINE_K_O_REGION_DONE = 2,
    CONTROLLER_MACHINE_K_O_FAILED = 3,
    CONTROLLER_MACHINE_K_O_CONTINUE = 4,
    CONTROLLER_MACHINE_K_O_LOOP = 5,
    CONTROLLER_MACHINE_K_O_ERR = -1
};
/* Answers of the judgement level. B_LOOP is the simulator's livelock error. */
enum { CONTROLLER_MACHINE_K_B_FALSE = 0, CONTROLLER_MACHINE_K_B_TRUE = 1, CONTROLLER_MACHINE_K_B_LOOP = 2, CONTROLLER_MACHINE_K_B_ERR = -1 };
/* Results of a candidate selection besides a transition id. */
enum { CONTROLLER_MACHINE_K_SEL_NONE = -1, CONTROLLER_MACHINE_K_SEL_LOOP = -2, CONTROLLER_MACHINE_K_SEL_ERR = -3 };
/* What kind of failure ended a cycle; only informs the message. */
enum {
    CONTROLLER_MACHINE_K_E_NONE = 0,
    CONTROLLER_MACHINE_K_E_LOOP = 1,
    CONTROLLER_MACHINE_K_E_STEP = 2,
    CONTROLLER_MACHINE_K_E_DEPTH = 3,
    CONTROLLER_MACHINE_K_E_CAPACITY = 4,
    CONTROLLER_MACHINE_K_E_OTHER = 5
};
enum { CONTROLLER_MACHINE_K_V_NONE = 0, CONTROLLER_MACHINE_K_V_TRANSITION = 1, CONTROLLER_MACHINE_K_V_INITIAL = 2 };
enum { CONTROLLER_MACHINE_K_ORIGIN = 1, CONTROLLER_MACHINE_K_CONT = 2 };

/* 64-bit FNV constants written without a long long literal, so the file also builds as C++98. */
#define CONTROLLER_MACHINE_K_FNV_PRIME ((((PYFCSTM_GENERATED_UINT64)0x100u) << 32) | (PYFCSTM_GENERATED_UINT64)0x000001B3u)
#define CONTROLLER_MACHINE_K_FNV_BASIS ((((PYFCSTM_GENERATED_UINT64)0xCBF29CE4u) << 32) | (PYFCSTM_GENERATED_UINT64)0x84222325u)

/* Search budgets. A search stops with an error after CONTROLLER_MACHINE_K_STEP_LIMIT steps. The capacities of the
 * arena and of the trail are public macros of machine.h, because the size of a machine depends on them. */
#define CONTROLLER_MACHINE_K_STEP_LIMIT 1000
#define CONTROLLER_MACHINE_K_GROUP_DEPTH_LIMIT 64
#define CONTROLLER_MACHINE_K_DEPTH_LIMIT 64

typedef struct _ControllerMachineFrame {
    short state;
    unsigned char mode;
    unsigned char plain_before_pending;
} _ControllerMachineFrame;

typedef struct _ControllerMachineMainStack {
    _ControllerMachineFrame frames[2];
    int size;
} _ControllerMachineMainStack;

/* The stack of one region branch; the region frame itself is `region_mode`. */
typedef struct _ControllerMachineRegionStack {
    _ControllerMachineFrame frames[1];
    int size;
    unsigned char region_mode;
    unsigned char plain_before_pending;
} _ControllerMachineRegionStack;

/* Everything one execution of a cycle reads and writes: the whole configuration tree. */
typedef struct _ControllerMachineCtx {
    ControllerMachineVars vars;
    _ControllerMachineMainStack main;
    _ControllerMachineRegionStack regions[2];
    unsigned char ended;
    unsigned char before_done[9];
    unsigned char after_pending[9];
} _ControllerMachineCtx;

/* Link from a branch stack to the stack whose top frame owns it. stack -1 is the main stack. */
typedef struct _ControllerMachineOuter {
    int stack;
    int index;
    const struct _ControllerMachineOuter *parent;
} _ControllerMachineOuter;

/* A copy of a context: a search worklist item or an entry of the seen set of a run. */
typedef struct _ControllerMachineNode {
    _ControllerMachineCtx ctx;
    PYFCSTM_GENERATED_UINT64 hash;
    int parent;
    short stack;
    unsigned char visited;
    unsigned char ended;
    unsigned char hashed;
} _ControllerMachineNode;

/* An entry of the continuation trail: a check that is under way. */
typedef struct _ControllerMachineTrailEntry {
    int kind;
    const _ControllerMachineCtx *ctx;
    int stack;
    const _ControllerMachineOuter *chain;
} _ControllerMachineTrailEntry;

typedef struct _ControllerMachineRun {
    int base;
    int steps;
} _ControllerMachineRun;

typedef struct _ControllerMachineStack {
    _ControllerMachineFrame *frames;
    int *size;
    int capacity;
    int stack;
} _ControllerMachineStack;

/* The private state of a machine. Nothing outside this file names these members. */
typedef struct _ControllerMachinePriv {
    _ControllerMachineCtx ctx;                       /* the committed configuration; the executing one during a cycle */
    _ControllerMachineCtx snapshot;                  /* the configuration a cycle started from */
    ControllerMachineParameters parameters;
    ControllerMachineInputs last_inputs;
    const ControllerMachineInputs *active_inputs;
    ControllerMachineInputProvider input_provider;
    void *input_user_data;
    const ControllerMachineHooks *hooks;
    void *hook_user_data;
    ControllerMachineVars *active_vars;
    const _ControllerMachineOuter *outer;
    int has_last_inputs;
    int started;
    int initialized;
    int delta;
    int error_kind;
    int init_depth;
    int speculation;
    int hooks_live;
    int arena_top;
    int work_size;
    int trail_size;
    char last_error[512];
    _ControllerMachineNode arena[CONTROLLER_MACHINE_ARENA_CAPACITY];
    int work[CONTROLLER_MACHINE_ARENA_CAPACITY];
    _ControllerMachineTrailEntry trail[CONTROLLER_MACHINE_TRAIL_CAPACITY];
    int event_count;
    int event_log[64];
    unsigned long long coverage[2];
    _ControllerMachineEventSet events;
} _ControllerMachinePriv;

/* The storage reserved in the public header must hold the private structure. */
typedef char _ControllerMachinePrivFits[(sizeof(_ControllerMachinePriv) <= CONTROLLER_MACHINE_STORAGE_BYTES) ? 1 : -1];

static _ControllerMachinePriv *_ControllerMachine_priv(ControllerMachine *machine)
{
    return (_ControllerMachinePriv *)(void *)machine->_private;
}

static PYFCSTM_GENERATED_UNUSED const _ControllerMachinePriv *_ControllerMachine_priv_const(const ControllerMachine *machine)
{
    return (const _ControllerMachinePriv *)(const void *)machine->_private;
}

static ControllerMachine *_ControllerMachine_pub(_ControllerMachinePriv *p)
{
    return (ControllerMachine *)(void *)((char *)(void *)p - offsetof(ControllerMachine, _private));
}


/* Embedded canonical model export for diagnostics and README cross-reference. */

static const char *_ControllerMachine_dsl_source =
    "input int fault;\n"
    "input int requested;\n"
    "control int permit = 0;\n"
    "output int motor = 0;\n"
    "def int __forced_0 = 0;\n"
    "state Controller {\n"
    "    state Idle {\n"
    "        during {\n"
    "            motor = 0;\n"
    "        }\n"
    "    }\n"
    "    state Running {\n"
    "        region Motion {\n"
    "            state Off {\n"
    "                during {\n"
    "                    motor = 0;\n"
    "                }\n"
    "            }\n"
    "            state On {\n"
    "                during {\n"
    "                    motor = 1;\n"
    "                }\n"
    "            }\n"
    "            Off -> [*] : if [__forced_0 == 1];\n"
    "            Off -> [*] : /Stop effect {\n"
    "                __forced_0 = 1;\n"
    "            }\n"
    "            On -> [*] : if [__forced_0 == 1];\n"
    "            On -> [*] : /Stop effect {\n"
    "                __forced_0 = 1;\n"
    "            }\n"
    "            [*] -> Off;\n"
    "            Off -> On : if [permit != 0 && requested != 0];\n"
    "            On -> Off : if [permit == 0 || requested == 0];\n"
    "        }\n"
    "        region Safety {\n"
    "            state Watching {\n"
    "                during {\n"
    "                    if [fault != 0] {\n"
    "                        permit = 0;\n"
    "                    } else {\n"
    "                        permit = 1;\n"
    "                    }\n"
    "                }\n"
    "            }\n"
    "            Watching -> [*] : if [__forced_0 == 1];\n"
    "            Watching -> [*] : /Stop effect {\n"
    "                __forced_0 = 1;\n"
    "            }\n"
    "            [*] -> Watching;\n"
    "        }\n"
    "    }\n"
    "    pseudo state __forced_gate_0;\n"
    "    event Start;\n"
    "    event Stop;\n"
    "    Running -> Idle : if [__forced_0 == 1] effect {\n"
    "        __forced_0 = 0;\n"
    "    }\n"
    "    Running -> __forced_gate_0 : Stop;\n"
    "    [*] -> Idle;\n"
    "    Idle -> Running : Start;\n"
    "    __forced_gate_0 -> Idle : if [__forced_0 == 0];\n"
    "}";
/* Error helpers used by the public API wrappers. */
static PYFCSTM_GENERATED_UNUSED void _ControllerMachine_format_error_text(char *buffer, size_t buffer_size, const char *fmt, ...)
{
    va_list ap;
    if (buffer == NULL || buffer_size == 0u) {
        return;
    }
    va_start(ap, fmt);
    PYFCSTM_GENERATED_VSNPRINTF(buffer, buffer_size, fmt, ap);
    buffer[buffer_size - 1u] = '\0';
    va_end(ap);
}

static void _ControllerMachine_set_error(ControllerMachine *machine, const char *fmt, ...)
{
    va_list ap;
    _ControllerMachinePriv *p;
    if (machine == NULL) {
        return;
    }
    p = _ControllerMachine_priv(machine);
    va_start(ap, fmt);
    PYFCSTM_GENERATED_VSNPRINTF(p->last_error, sizeof(p->last_error), fmt, ap);
    p->last_error[sizeof(p->last_error) - 1u] = '\0';
    va_end(ap);
}

static void _ControllerMachine_clear_error(ControllerMachine *machine)
{
    if (machine != NULL) {
        _ControllerMachine_priv(machine)->last_error[0] = '\0';
        _ControllerMachine_priv(machine)->error_kind = 0;
    }
}

/* Active-vars selection lets a hook read the variables of the cycle being executed. */
static const ControllerMachineVars *_ControllerMachine_active_vars_const(const ControllerMachine *machine)
{
    const _ControllerMachinePriv *p;
    if (machine == NULL) {
        return NULL;
    }
    p = _ControllerMachine_priv_const(machine);
    return p->active_vars != NULL ? p->active_vars : &p->ctx.vars;
}

/*
 * Arithmetic helpers that keep generated code aligned with the simulator.
 *
 * The DSL follows Python arithmetic. Two operators therefore cannot use the
 * native C spelling:
 *
 * - `%` is floored: the remainder takes the sign of the divisor, while C `%`
 *   and `fmod` truncate and take the sign of the dividend.
 * - integer `**` is exact, while `pow()` routes through `double` and loses the
 *   low bits of any result wider than the 53-bit mantissa.
 *
 * Callers guarantee a non-zero divisor: the emitter writes a zero check ahead
 * of every expression that contains `/` or `%`.
 */
static PYFCSTM_GENERATED_UNUSED PYFCSTM_GENERATED_INT64 _ControllerMachine_floormod_i64(
    PYFCSTM_GENERATED_INT64 dividend,
    PYFCSTM_GENERATED_INT64 divisor)
{
    PYFCSTM_GENERATED_INT64 remainder;
    /* `INT64_MIN % -1` is undefined in C99 6.5.5p6 and traps on x86-64, while
       every `x % -1` is exactly 0. Answering directly keeps the helper total
       over the whole int64 range without a signed-overflow window. */
    if (divisor == -1) {
        return 0;
    }
    remainder = dividend % divisor;
    if (remainder != 0 && ((remainder < 0) != (divisor < 0))) {
        remainder += divisor;
    }
    return remainder;
}

static PYFCSTM_GENERATED_UNUSED double _ControllerMachine_cbrt_f64(
    double value)
{
    double root;
    double nearest;
    /* Zero, NaN and infinities are their own cube roots. */
    if (value == 0.0 || value != value || value - value != 0.0) {
        return value;
    }
    /* The simulator's algorithm, step for step: libm cbrt is not correctly
       rounded everywhere, so refine pow() by one Newton step and return the
       exact root of a perfect cube. */
    root = copysign(pow(fabs(value), 1.0 / 3.0), value);
    root -= (root * root * root - value) / (3.0 * root * root);
    nearest = floor(root + 0.5);
    if (nearest * nearest * nearest == value) {
        return nearest;
    }
    return root;
}

static PYFCSTM_GENERATED_UNUSED double _ControllerMachine_floormod_f64(
    double dividend,
    double divisor)
{
    double remainder = fmod(dividend, divisor);
    if (remainder != 0.0) {
        if ((remainder < 0.0) != (divisor < 0.0)) {
            remainder += divisor;
        }
        return remainder;
    }
    /* CPython's float_rem gives a zero remainder the sign of the divisor, so
       `-4.0 % 2.0` is `0.0` and `4.0 % -2.0` is `-0.0`; plain fmod keeps the
       sign of the dividend. */
    return copysign(0.0, divisor);
}

/*
 * Exact integer power. `exponent` is non-negative by construction: the emitter
 * routes here only when the exponent is a non-negative integer literal, and
 * otherwise renders the float `pow()` form. Products accumulate in unsigned
 * arithmetic so that a wrap is an implementation-defined conversion instead of
 * signed-overflow undefined behaviour.
 */
static PYFCSTM_GENERATED_UNUSED PYFCSTM_GENERATED_INT64 _ControllerMachine_ipow_i64(
    PYFCSTM_GENERATED_INT64 base,
    PYFCSTM_GENERATED_INT64 exponent)
{
    PYFCSTM_GENERATED_UINT64 accumulator = 1u;
    PYFCSTM_GENERATED_UINT64 factor = (PYFCSTM_GENERATED_UINT64) base;
    PYFCSTM_GENERATED_UINT64 remaining = (PYFCSTM_GENERATED_UINT64) exponent;
    while (remaining != 0u) {
        if ((remaining & 1u) != 0u) {
            accumulator *= factor;
        }
        factor *= factor;
        remaining >>= 1;
    }
    return (PYFCSTM_GENERATED_INT64) accumulator;
}

/* Reset persistent variables to the DSL `def ... = ...;` defaults. */
static int _ControllerMachine_reset_vars(
    ControllerMachine *machine,
    ControllerMachineVars *scope,
    const ControllerMachineInitOptions *options)
{
    (void)options;
    (void)machine;
    (void)scope;
    if (options != NULL && options->vars_present.permit) {
        scope->permit = options->vars.permit;
    } else {
        scope->permit = 0;
    }
    if (options != NULL && options->vars_present.motor) {
        scope->motor = options->vars.motor;
    } else {
        scope->motor = 0;
    }
    if (options != NULL && options->vars_present._forced_0) {
        scope->_forced_0 = options->vars._forced_0;
    } else {
        scope->_forced_0 = 0;
    }
    return CONTROLLER_MACHINE_SUCCESS;
}

static int _ControllerMachine_reset_parameters(
    ControllerMachine *machine,
    ControllerMachineParameters *scope,
    const ControllerMachineInitOptions *options)
{
    (void)options;
    (void)machine;
    (void)scope;
    return CONTROLLER_MACHINE_SUCCESS;
}

static int _ControllerMachine_state_id_is_valid(int state_id)
{
    return state_id >= 0 && state_id < CONTROLLER_MACHINE_STATE_COUNT;
}

static int _ControllerMachine_event_id_is_valid(int event_id)
{
    return event_id >= 0 && event_id < CONTROLLER_MACHINE_EVENT_COUNT;
}

static void _ControllerMachine_event_set_reset(
    _ControllerMachineEventSet *event_set,
    size_t input_count)
{
    size_t i;

    event_set->count = 0u;
    event_set->use_bitset =
        CONTROLLER_MACHINE_EVENT_COUNT > 0 &&
        CONTROLLER_MACHINE_EVENT_COUNT <= CONTROLLER_MACHINE_EVENTSET_BITSET_LIMIT_INTERNAL &&
        input_count > CONTROLLER_MACHINE_EVENTSET_SMALL_ARRAY_THRESHOLD_INTERNAL;
    if (event_set->use_bitset) {
        for (i = 0u; i < sizeof(event_set->bitset) / sizeof(event_set->bitset[0]); ++i) {
            event_set->bitset[i] = 0ul;
        }
    }
}

static int _ControllerMachine_event_set_add(
    ControllerMachine *machine,
    _ControllerMachineEventSet *event_set,
    int event_id)
{
    size_t i;

    if (!_ControllerMachine_event_id_is_valid(event_id)) {
        _ControllerMachine_set_error(machine, "Invalid event id: %d", event_id);
        return CONTROLLER_MACHINE_FAILURE;
    }

    if (event_set->use_bitset) {
        size_t word_index = (size_t)event_id / CONTROLLER_MACHINE_EVENTSET_WORD_BITS_INTERNAL;
        unsigned long mask = 1ul << ((size_t)event_id % CONTROLLER_MACHINE_EVENTSET_WORD_BITS_INTERNAL);
        if ((event_set->bitset[word_index] & mask) == 0ul) {
            event_set->bitset[word_index] |= mask;
            ++event_set->count;
        }
        return CONTROLLER_MACHINE_SUCCESS;
    }

    for (i = 0u; i < event_set->count; ++i) {
        if (event_set->ids[i] == event_id) {
            return CONTROLLER_MACHINE_SUCCESS;
        }
    }
    if (event_set->count >= sizeof(event_set->ids) / sizeof(event_set->ids[0])) {
        _ControllerMachine_set_error(machine, "Too many events in one cycle.");
        return CONTROLLER_MACHINE_FAILURE;
    }
    event_set->ids[event_set->count++] = event_id;
    return CONTROLLER_MACHINE_SUCCESS;
}

static PYFCSTM_GENERATED_UNUSED int _ControllerMachine_event_set_has(
    const _ControllerMachineEventSet *event_set,
    int event_id)
{
    size_t i;

    if (event_id < 0) {
        return 1;
    }
    if (event_set->use_bitset) {
        size_t word_index = (size_t)event_id / CONTROLLER_MACHINE_EVENTSET_WORD_BITS_INTERNAL;
        unsigned long mask = 1ul << ((size_t)event_id % CONTROLLER_MACHINE_EVENTSET_WORD_BITS_INTERNAL);
        return (event_set->bitset[word_index] & mask) != 0ul;
    }
    for (i = 0u; i < event_set->count; ++i) {
        if (event_set->ids[i] == event_id) {
            return 1;
        }
    }
    return 0;
}

static int _ControllerMachine_normalize_events(
    ControllerMachine *machine,
    const ControllerMachineEventId *event_ids,
    size_t event_count,
    _ControllerMachineEventSet *out_event_set)
{
    size_t i;

    _ControllerMachine_event_set_reset(out_event_set, event_count);
    if (event_ids == NULL) {
        if (event_count == 0u) {
            return CONTROLLER_MACHINE_SUCCESS;
        }
        _ControllerMachine_set_error(machine, "event_ids must be NULL when event_count is zero only.");
        return CONTROLLER_MACHINE_FAILURE;
    }

    for (i = 0u; i < event_count; ++i) {
        if (_ControllerMachine_event_set_add(machine, out_event_set, event_ids[i]) != CONTROLLER_MACHINE_SUCCESS) {
            return CONTROLLER_MACHINE_FAILURE;
        }
    }
    return CONTROLLER_MACHINE_SUCCESS;
}

/* Whether the transition event `event_id` is among the events of this cycle. */
static int _ControllerMachine_event_active(_ControllerMachinePriv *p, const _ControllerMachineCtx *context, int event_id)
{
    (void)context;
    return _ControllerMachine_event_set_has(&p->events, event_id);
}

#include <string.h>

/* Configuration tables: one row per state id, then one owner per region id. */
typedef struct ControllerMachineConfigurationStateInfo {
    int parent; /* containing state; a state directly in a region is contained by its owner */
    int scope; /* nearest enclosing region, -1 outside every region */
    int first_region; /* first owned region */
    int region_count; /* number of owned regions */
    int is_leaf; /* no child states and no regions */
} ControllerMachineConfigurationStateInfo;

static const ControllerMachineConfigurationStateInfo ControllerMachine_configuration_states[CONTROLLER_MACHINE_STATE_COUNT] = {
    {-1, -1, 0, 0, 0}, /* CONTROLLER_MACHINE_STATE_p10_Controller */
    {CONTROLLER_MACHINE_STATE_p10_Controller, -1, 0, 0, 1}, /* CONTROLLER_MACHINE_STATE_p10_Controller_p4_Idle */
    {CONTROLLER_MACHINE_STATE_p10_Controller, -1, CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Motion, 2, 0}, /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running */
    {CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running, CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Motion, 0, 0, 1}, /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p3_Off */
    {CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running, CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Motion, 0, 0, 1}, /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p2_On */
    {CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running, CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Safety, 0, 0, 1}, /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Safety_p8_Watching */
    {CONTROLLER_MACHINE_STATE_p10_Controller, -1, 0, 0, 1}, /* CONTROLLER_MACHINE_STATE_p10_Controller_p15_z00005Fz00005Fforcedz00005Fgatez00005F0 */
};

static const int ControllerMachine_configuration_region_owners[2] = {
    CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running, /* CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Motion */
    CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running, /* CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Safety */
};

static int ControllerMachine_configuration_slot_holds_state(ControllerMachineStateId value)
{
    return value > 0 && value < CONTROLLER_MACHINE_STATE_COUNT;
}

/* Non-zero when `state` ends a live branch: it is `at`, or the value of a live region. */
static int ControllerMachine_configuration_heads_branch(const ControllerMachineConfiguration *configuration, ControllerMachineStateId state)
{
    int region;
    for (;;) {
        region = ControllerMachine_configuration_states[state].scope;
        if (region < 0) {
            return state == configuration->at;
        }
        if (configuration->regions[region] != state) {
            return 0;
        }
        state = ControllerMachine_configuration_region_owners[region];
    }
}

static int ControllerMachine_configuration_is_within(ControllerMachineStateId state, ControllerMachineStateId ancestor)
{
    while (state >= 0) {
        if (state == ancestor) {
            return 1;
        }
        state = ControllerMachine_configuration_states[state].parent;
    }
    return 0;
}

static void ControllerMachine_configuration_collect_leaves(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineStateId state,
    ControllerMachineStateId *leaves,
    size_t capacity,
    size_t *count)
{
    const ControllerMachineConfigurationStateInfo *info = &ControllerMachine_configuration_states[state];
    int region;
    ControllerMachineStateId value;
    if (info->is_leaf) {
        if (*count < capacity) {
            leaves[*count] = state;
        }
        ++*count;
    }
    for (region = info->first_region; region < info->first_region + info->region_count; ++region) {
        value = configuration->regions[region];
        /* The scope test keeps an invalid value from walking back up the tree. */
        if (ControllerMachine_configuration_slot_holds_state(value) && ControllerMachine_configuration_states[value].scope == region) {
            ControllerMachine_configuration_collect_leaves(configuration, value, leaves, capacity, count);
        }
    }
}

CONTROLLER_MACHINE_API ControllerMachineRegionStatus ControllerMachine_configuration_region_status(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineRegionId region)
{
    ControllerMachineStateId value;
    if (configuration == NULL || region < 0 || region >= CONTROLLER_MACHINE_REGION_COUNT
        || configuration->at < 0 || configuration->at >= CONTROLLER_MACHINE_STATE_COUNT) {
        return CONTROLLER_MACHINE_REGION_STATUS_INACTIVE;
    }
    value = configuration->regions[region];
    if (value == CONTROLLER_MACHINE_REGION_SLOT_DONE) {
        return CONTROLLER_MACHINE_REGION_STATUS_DONE;
    }
    if (value != CONTROLLER_MACHINE_REGION_SLOT_PENDING) {
        return CONTROLLER_MACHINE_REGION_STATUS_LIVE;
    }
    if (ControllerMachine_configuration_heads_branch(configuration, ControllerMachine_configuration_region_owners[region])) {
        return CONTROLLER_MACHINE_REGION_STATUS_PENDING;
    }
    return CONTROLLER_MACHINE_REGION_STATUS_INACTIVE;
}

CONTROLLER_MACHINE_API int ControllerMachine_configuration_is_active(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineStateId state)
{
    int region;
    if (configuration == NULL || state < 0 || state >= CONTROLLER_MACHINE_STATE_COUNT
        || configuration->at < 0 || configuration->at >= CONTROLLER_MACHINE_STATE_COUNT) {
        return 0;
    }
    if (ControllerMachine_configuration_is_within(configuration->at, state)) {
        return 1;
    }
    for (region = 0; region < CONTROLLER_MACHINE_REGION_COUNT; ++region) {
        if (ControllerMachine_configuration_slot_holds_state(configuration->regions[region])
            && ControllerMachine_configuration_is_within(configuration->regions[region], state)) {
            return 1;
        }
    }
    return 0;
}

CONTROLLER_MACHINE_API size_t ControllerMachine_configuration_leaves(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineStateId *leaves,
    size_t capacity)
{
    size_t count = 0;
    if (configuration == NULL || configuration->at < 0 || configuration->at >= CONTROLLER_MACHINE_STATE_COUNT) {
        return 0;
    }
    if (leaves == NULL) {
        capacity = 0;
    }
    ControllerMachine_configuration_collect_leaves(configuration, configuration->at, leaves, capacity, &count);
    return count;
}

#ifndef PYFCSTM_GENERATED_NO_CONFIGURATION_TEXT
static const char *const ControllerMachine_configuration_state_names[CONTROLLER_MACHINE_STATE_COUNT] = {
    "Controller", /* CONTROLLER_MACHINE_STATE_p10_Controller */
    "Idle", /* CONTROLLER_MACHINE_STATE_p10_Controller_p4_Idle */
    "Running", /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running */
    "Off", /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p3_Off */
    "On", /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p2_On */
    "Watching", /* CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Safety_p8_Watching */
    "__forced_gate_0", /* CONTROLLER_MACHINE_STATE_p10_Controller_p15_z00005Fz00005Fforcedz00005Fgatez00005F0 */
};

static const char *const ControllerMachine_configuration_region_names[2] = {
    "Motion", /* CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Motion */
    "Safety", /* CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Safety */
};

/* Bounded text sink: counts every byte, stores what fits before the NUL. */
typedef struct ControllerMachineConfigurationWriter {
    char *buffer;
    size_t size;
    size_t length;
} ControllerMachineConfigurationWriter;

static void ControllerMachine_configuration_put(ControllerMachineConfigurationWriter *writer, const char *text, size_t length)
{
    size_t index;
    for (index = 0; index < length; ++index) {
        if (writer->length + 1 < writer->size) {
            writer->buffer[writer->length] = text[index];
        }
        ++writer->length;
    }
}

static void ControllerMachine_configuration_put_text(ControllerMachineConfigurationWriter *writer, const char *text)
{
    ControllerMachine_configuration_put(writer, text, strlen(text));
}

static void ControllerMachine_configuration_finish(ControllerMachineConfigurationWriter *writer)
{
    if (writer->size > 0) {
        writer->buffer[writer->length < writer->size ? writer->length : writer->size - 1] = '\0';
    }
}

static void ControllerMachine_configuration_put_number(ControllerMachineConfigurationWriter *writer, size_t value, int negative)
{
    char digits[24];
    size_t used = 0;
    if (negative) {
        ControllerMachine_configuration_put(writer, "-", 1);
    }
    do {
        digits[sizeof(digits) - 1 - used] = (char)('0' + (int)(value % 10));
        ++used;
        value /= 10;
    } while (value > 0);
    ControllerMachine_configuration_put(writer, digits + sizeof(digits) - used, used);
}

/* Dotted path of `state`, relative to `region`, or from the root when `region` is -1. */
static void ControllerMachine_configuration_put_path(ControllerMachineConfigurationWriter *writer, ControllerMachineStateId state, int region)
{
    const ControllerMachineConfigurationStateInfo *info = &ControllerMachine_configuration_states[state];
    int container = info->scope >= 0 && info->parent == ControllerMachine_configuration_region_owners[info->scope]
        ? info->scope
        : -1;
    if (container < 0 ? info->parent >= 0 : container != region) {
        ControllerMachine_configuration_put_path(writer, info->parent, region);
        ControllerMachine_configuration_put(writer, ".", 1);
        if (container >= 0) {
            ControllerMachine_configuration_put_text(writer, ControllerMachine_configuration_region_names[container]);
            ControllerMachine_configuration_put(writer, ".", 1);
        }
    }
    ControllerMachine_configuration_put_text(writer, ControllerMachine_configuration_state_names[state]);
}

static void ControllerMachine_configuration_put_region_path(ControllerMachineConfigurationWriter *writer, int region)
{
    ControllerMachine_configuration_put_path(writer, ControllerMachine_configuration_region_owners[region], -1);
    ControllerMachine_configuration_put(writer, ".", 1);
    ControllerMachine_configuration_put_text(writer, ControllerMachine_configuration_region_names[region]);
}

static void ControllerMachine_configuration_put_block(
    ControllerMachineConfigurationWriter *writer,
    const ControllerMachineConfiguration *configuration,
    ControllerMachineStateId state)
{
    const ControllerMachineConfigurationStateInfo *info = &ControllerMachine_configuration_states[state];
    int region;
    ControllerMachineStateId value;
    if (info->region_count == 0) {
        return;
    }
    ControllerMachine_configuration_put(writer, "{", 1);
    for (region = info->first_region; region < info->first_region + info->region_count; ++region) {
        if (region > info->first_region) {
            ControllerMachine_configuration_put(writer, ", ", 2);
        }
        ControllerMachine_configuration_put_text(writer, ControllerMachine_configuration_region_names[region]);
        ControllerMachine_configuration_put(writer, ": ", 2);
        value = configuration->regions[region];
        if (value == CONTROLLER_MACHINE_REGION_SLOT_DONE) {
            ControllerMachine_configuration_put(writer, "[done]", 6);
        } else if (value == CONTROLLER_MACHINE_REGION_SLOT_PENDING) {
            ControllerMachine_configuration_put(writer, "[init]", 6);
        } else {
            ControllerMachine_configuration_put_path(writer, value, region);
            ControllerMachine_configuration_put_block(writer, configuration, value);
        }
    }
    ControllerMachine_configuration_put(writer, "}", 1);
}

/* Start an error report; the returned writer appends to `error->message`. */
static ControllerMachineConfigurationWriter ControllerMachine_configuration_report(
    ControllerMachineConfigurationError *error,
    int kind,
    size_t position)
{
    ControllerMachineConfigurationWriter writer;
    writer.buffer = NULL;
    writer.size = 0;
    writer.length = 0;
    if (error != NULL) {
        memset(error, 0, sizeof(*error));
        error->kind = kind;
        error->position = position;
        writer.buffer = error->message;
        writer.size = sizeof(error->message);
    }
    return writer;
}
#endif

static int ControllerMachine_configuration_structure_error(
    ControllerMachineConfigurationError *error,
    int kind,
    int region,
    ControllerMachineStateId value)
{
#ifndef PYFCSTM_GENERATED_NO_CONFIGURATION_TEXT
    ControllerMachineConfigurationWriter writer = ControllerMachine_configuration_report(error, kind, 0);
    if (kind == CONTROLLER_MACHINE_CONFIGURATION_ERROR_ARGUMENT) {
        ControllerMachine_configuration_put_text(&writer, "Configuration pointer is NULL.");
    } else if (kind == CONTROLLER_MACHINE_CONFIGURATION_ERROR_INVALID_STATE) {
        ControllerMachine_configuration_put_text(&writer, "Configuration at = ");
        ControllerMachine_configuration_put_number(&writer, value < 0 ? (size_t)(-(value + 1)) + 1 : (size_t)value, value < 0);
        ControllerMachine_configuration_put_text(&writer, " is not a state outside every region.");
    } else if (region < 0) {
        ControllerMachine_configuration_put_text(&writer, "Unused region slot must be pending.");
    } else {
        ControllerMachine_configuration_put_text(&writer, "Region ");
        ControllerMachine_configuration_put_region_path(&writer, region);
        if (kind == CONTROLLER_MACHINE_CONFIGURATION_ERROR_STATE_NOT_IN_REGION) {
            ControllerMachine_configuration_put_text(&writer, " holds ");
            ControllerMachine_configuration_put_number(&writer, value < 0 ? (size_t)(-(value + 1)) + 1 : (size_t)value, value < 0);
            ControllerMachine_configuration_put_text(&writer, ", which is not a state of that region.");
        } else {
            ControllerMachine_configuration_put_text(&writer, " is not active, so its slot must be pending.");
        }
    }
    ControllerMachine_configuration_finish(&writer);
#else
    (void)region;
    (void)value;
    if (error != NULL) {
        memset(error, 0, sizeof(*error));
        error->kind = kind;
    }
#endif
    return CONTROLLER_MACHINE_FAILURE;
}

CONTROLLER_MACHINE_API int ControllerMachine_configuration_validate(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineConfigurationError *error)
{
    int region;
    ControllerMachineStateId value;
    if (configuration == NULL) {
        return ControllerMachine_configuration_structure_error(error, CONTROLLER_MACHINE_CONFIGURATION_ERROR_ARGUMENT, -1, 0);
    }
    if (configuration->at < 0 || configuration->at >= CONTROLLER_MACHINE_STATE_COUNT
        || ControllerMachine_configuration_states[configuration->at].scope >= 0) {
        return ControllerMachine_configuration_structure_error(
            error, CONTROLLER_MACHINE_CONFIGURATION_ERROR_INVALID_STATE, -1, configuration->at);
    }
    /* Outer regions have smaller ids, so every slot an owner test reads is already checked. */
    for (region = 0; region < CONTROLLER_MACHINE_REGION_COUNT; ++region) {
        value = configuration->regions[region];
        if (value == CONTROLLER_MACHINE_REGION_SLOT_PENDING) {
            continue;
        }
        if (value != CONTROLLER_MACHINE_REGION_SLOT_DONE
            && !(ControllerMachine_configuration_slot_holds_state(value) && ControllerMachine_configuration_states[value].scope == region)) {
            return ControllerMachine_configuration_structure_error(
                error, CONTROLLER_MACHINE_CONFIGURATION_ERROR_STATE_NOT_IN_REGION, region, value);
        }
        if (!ControllerMachine_configuration_heads_branch(configuration, ControllerMachine_configuration_region_owners[region])) {
            return ControllerMachine_configuration_structure_error(
                error, CONTROLLER_MACHINE_CONFIGURATION_ERROR_INACTIVE_REGION, region, value);
        }
    }
    return CONTROLLER_MACHINE_SUCCESS;
}

#ifndef PYFCSTM_GENERATED_NO_CONFIGURATION_TEXT
CONTROLLER_MACHINE_API size_t ControllerMachine_configuration_format(
    const ControllerMachineConfiguration *configuration,
    char *buffer,
    size_t size)
{
    ControllerMachineConfigurationWriter writer;
    writer.buffer = buffer;
    writer.size = buffer == NULL ? 0 : size;
    writer.length = 0;
    if (ControllerMachine_configuration_validate(configuration, NULL) != CONTROLLER_MACHINE_SUCCESS) {
        ControllerMachine_configuration_finish(&writer);
        return 0;
    }
    ControllerMachine_configuration_put_path(&writer, configuration->at, -1);
    ControllerMachine_configuration_put_block(&writer, configuration, configuration->at);
    ControllerMachine_configuration_finish(&writer);
    return writer.length;
}

#define CONTROLLER_MACHINE_CONFIGURATION_TOKEN_END 0
#define CONTROLLER_MACHINE_CONFIGURATION_TOKEN_NAME 1
#define CONTROLLER_MACHINE_CONFIGURATION_TOKEN_INIT 2
#define CONTROLLER_MACHINE_CONFIGURATION_TOKEN_DONE 3
#define CONTROLLER_MACHINE_CONFIGURATION_TOKEN_MARK 4

/*
 * Two passes over the text, as the simulator does: the first checks only the
 * syntax, the second resolves names against the model and fills `work`.
 */
typedef struct ControllerMachineConfigurationParser {
    const char *text;
    size_t position; /* byte offset of the current token */
    size_t length; /* byte length of the current token */
    int token;
    int resolve; /* 0: syntax pass, 1: model pass */
    ControllerMachineConfiguration *work;
    unsigned char *seen;
    ControllerMachineConfigurationError *error;
} ControllerMachineConfigurationParser;

/* Byte length of the whitespace character at `text`, 0 if there is none (Python str.isspace). */
static size_t ControllerMachine_configuration_space(const unsigned char *text)
{
    if (text[0] == ' ' || (text[0] >= 0x09 && text[0] <= 0x0D) || (text[0] >= 0x1C && text[0] <= 0x1F)) {
        return 1;
    }
    if (text[0] == 0xC2 && (text[1] == 0x85 || text[1] == 0xA0)) {
        return 2;
    }
    if ((text[0] == 0xE1 && text[1] == 0x9A && text[2] == 0x80)
        || (text[0] == 0xE2 && text[1] == 0x80
            && ((text[2] >= 0x80 && text[2] <= 0x8A) || text[2] == 0xA8 || text[2] == 0xA9 || text[2] == 0xAF))
        || (text[0] == 0xE2 && text[1] == 0x81 && text[2] == 0x9F)
        || (text[0] == 0xE3 && text[1] == 0x80 && text[2] == 0x80)) {
        return 3;
    }
    return 0;
}

static int ControllerMachine_configuration_name_start(char character)
{
    return (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') || character == '_';
}

static void ControllerMachine_configuration_scan(ControllerMachineConfigurationParser *parser, size_t offset)
{
    const char *text = parser->text;
    size_t skip;
    while ((skip = ControllerMachine_configuration_space((const unsigned char *)text + offset)) > 0) {
        offset += skip;
    }
    parser->position = offset;
    parser->length = 1;
    if (text[offset] == '\0') {
        parser->token = CONTROLLER_MACHINE_CONFIGURATION_TOKEN_END;
        parser->length = 0;
    } else if (strncmp(text + offset, "[init]", 6) == 0) {
        parser->token = CONTROLLER_MACHINE_CONFIGURATION_TOKEN_INIT;
        parser->length = 6;
    } else if (strncmp(text + offset, "[done]", 6) == 0) {
        parser->token = CONTROLLER_MACHINE_CONFIGURATION_TOKEN_DONE;
        parser->length = 6;
    } else if (ControllerMachine_configuration_name_start(text[offset])) {
        parser->token = CONTROLLER_MACHINE_CONFIGURATION_TOKEN_NAME;
        while (ControllerMachine_configuration_name_start(text[offset + parser->length])
               || (text[offset + parser->length] >= '0' && text[offset + parser->length] <= '9')) {
            ++parser->length;
        }
    } else {
        /* One character; a UTF-8 sequence counts as one, as the simulator reads code points. */
        parser->token = CONTROLLER_MACHINE_CONFIGURATION_TOKEN_MARK;
        if ((unsigned char)text[offset] >= 0xC0) {
            while (((unsigned char)text[offset + parser->length] & 0xC0) == 0x80) {
                ++parser->length;
            }
        }
    }
}

static void ControllerMachine_configuration_next(ControllerMachineConfigurationParser *parser)
{
    ControllerMachine_configuration_scan(parser, parser->position + parser->length);
}

static int ControllerMachine_configuration_at_mark(const ControllerMachineConfigurationParser *parser, char mark)
{
    return parser->token == CONTROLLER_MACHINE_CONFIGURATION_TOKEN_MARK && parser->text[parser->position] == mark;
}

static int ControllerMachine_configuration_token_is(const ControllerMachineConfigurationParser *parser, const char *name)
{
    return strlen(name) == parser->length && strncmp(parser->text + parser->position, name, parser->length) == 0;
}

static void ControllerMachine_configuration_put_token(ControllerMachineConfigurationWriter *writer, const ControllerMachineConfigurationParser *parser)
{
    ControllerMachine_configuration_put(writer, "'", 1);
    if (parser->length > 40) {
        ControllerMachine_configuration_put(writer, parser->text + parser->position, 37);
        ControllerMachine_configuration_put(writer, "...", 3);
    } else {
        ControllerMachine_configuration_put(writer, parser->text + parser->position, parser->length);
    }
    ControllerMachine_configuration_put(writer, "'", 1);
}

static void ControllerMachine_configuration_put_position(ControllerMachineConfigurationWriter *writer, size_t position)
{
    ControllerMachine_configuration_put_text(writer, " at byte ");
    ControllerMachine_configuration_put_number(writer, position, 0);
}

static int ControllerMachine_configuration_expected(ControllerMachineConfigurationParser *parser, const char *expected)
{
    ControllerMachineConfigurationWriter writer = ControllerMachine_configuration_report(
        parser->error, CONTROLLER_MACHINE_CONFIGURATION_ERROR_SYNTAX, parser->position);
    ControllerMachine_configuration_put_text(&writer, "Expected ");
    ControllerMachine_configuration_put_text(&writer, expected);
    ControllerMachine_configuration_put_position(&writer, parser->position);
    ControllerMachine_configuration_put_text(&writer, ", got ");
    if (parser->token == CONTROLLER_MACHINE_CONFIGURATION_TOKEN_END) {
        ControllerMachine_configuration_put_text(&writer, "end of input");
    } else {
        ControllerMachine_configuration_put_token(&writer, parser);
    }
    ControllerMachine_configuration_put(&writer, ".", 1);
    ControllerMachine_configuration_finish(&writer);
    return CONTROLLER_MACHINE_FAILURE;
}

/* A model error about the token at `parser`, or about the state `state` when it is not -1. */
static int ControllerMachine_configuration_refuse(
    ControllerMachineConfigurationParser *parser,
    int kind,
    size_t position,
    const char *what,
    ControllerMachineStateId state)
{
    ControllerMachineConfigurationWriter writer = ControllerMachine_configuration_report(parser->error, kind, position);
    ControllerMachine_configuration_put_text(&writer, what);
    ControllerMachine_configuration_put(&writer, " ", 1);
    if (state >= 0) {
        ControllerMachine_configuration_put(&writer, "'", 1);
        ControllerMachine_configuration_put_path(&writer, state, -1);
        ControllerMachine_configuration_put(&writer, "'", 1);
    } else {
        ControllerMachine_configuration_put_token(&writer, parser);
    }
    ControllerMachine_configuration_put_position(&writer, position);
    ControllerMachine_configuration_put(&writer, ".", 1);
    ControllerMachine_configuration_finish(&writer);
    return CONTROLLER_MACHINE_FAILURE;
}

/* Child state named by the current token, inside `region` when it is not -1, else inside `state`. */
static ControllerMachineStateId ControllerMachine_configuration_find_state(
    const ControllerMachineConfigurationParser *parser,
    ControllerMachineStateId state,
    int region)
{
    ControllerMachineStateId candidate;
    if (region >= 0) {
        state = ControllerMachine_configuration_region_owners[region];
    }
    for (candidate = 0; candidate < CONTROLLER_MACHINE_STATE_COUNT; ++candidate) {
        if (ControllerMachine_configuration_states[candidate].parent == state
            && (region < 0 || ControllerMachine_configuration_states[candidate].scope == region)
            && ControllerMachine_configuration_token_is(parser, ControllerMachine_configuration_state_names[candidate])) {
            return candidate;
        }
    }
    return -1;
}

/* Region of `state` named by the current token, or -1. */
static int ControllerMachine_configuration_find_region(const ControllerMachineConfigurationParser *parser, ControllerMachineStateId state)
{
    const ControllerMachineConfigurationStateInfo *info = &ControllerMachine_configuration_states[state];
    int region;
    for (region = info->first_region; region < info->first_region + info->region_count; ++region) {
        if (ControllerMachine_configuration_token_is(parser, ControllerMachine_configuration_region_names[region])) {
            return region;
        }
    }
    return -1;
}

/*
 * One dotted path and its optional region block. `region` is the region the
 * path is relative to (-1 for the outermost path); `end` receives the state
 * the path names. Lookups run only in the model pass.
 */
static int ControllerMachine_configuration_position(
    ControllerMachineConfigurationParser *parser,
    int region,
    int depth,
    ControllerMachineStateId *end)
{
    size_t start = parser->position;
    ControllerMachineStateId state = 0;
    ControllerMachineStateId skipped_owner = -1;
    int in_region = region;
    int entry = -1;
    ControllerMachineStateId child = 0;
    for (;;) {
        if (parser->token != CONTROLLER_MACHINE_CONFIGURATION_TOKEN_NAME) {
            return ControllerMachine_configuration_expected(parser, "a configuration identifier");
        }
        if (parser->resolve) {
            if (parser->position == start && region < 0) {
                state = ControllerMachine_configuration_token_is(parser, ControllerMachine_configuration_state_names[0]) ? 0 : -1;
            } else if (in_region >= 0) {
                state = ControllerMachine_configuration_find_state(parser, state, in_region);
                in_region = -1;
            } else if (ControllerMachine_configuration_states[state].region_count > 0) {
                in_region = ControllerMachine_configuration_find_region(parser, state);
                if (skipped_owner < 0) {
                    skipped_owner = state;
                }
                if (in_region < 0) {
                    state = -1;
                }
            } else {
                state = ControllerMachine_configuration_find_state(parser, state, -1);
            }
            if (state < 0) {
                return ControllerMachine_configuration_refuse(
                    parser, CONTROLLER_MACHINE_CONFIGURATION_ERROR_UNKNOWN_PATH, parser->position, "Unknown name", -1);
            }
        }
        ControllerMachine_configuration_next(parser);
        if (!ControllerMachine_configuration_at_mark(parser, '.')) {
            break;
        }
        ControllerMachine_configuration_next(parser);
    }
    if (parser->resolve && in_region >= 0) {
        return ControllerMachine_configuration_refuse(
            parser, CONTROLLER_MACHINE_CONFIGURATION_ERROR_REGION_PATH, start, "Path ends at a region of", state);
    }
    if (parser->resolve && skipped_owner >= 0) {
        return ControllerMachine_configuration_refuse(
            parser, CONTROLLER_MACHINE_CONFIGURATION_ERROR_MISSING_REGION_BLOCK, start,
            "Path passes through the regions of", skipped_owner);
    }
    if (ControllerMachine_configuration_at_mark(parser, '{')) {
        ControllerMachine_configuration_next(parser);
        for (;;) {
            if (parser->token != CONTROLLER_MACHINE_CONFIGURATION_TOKEN_NAME) {
                return ControllerMachine_configuration_expected(parser, "a configuration identifier");
            }
            if (parser->resolve) {
                entry = ControllerMachine_configuration_find_region(parser, state);
                if (entry < 0) {
                    return ControllerMachine_configuration_refuse(
                        parser, CONTROLLER_MACHINE_CONFIGURATION_ERROR_UNKNOWN_REGION, parser->position, "Unknown region", -1);
                }
                if (parser->seen[entry]) {
                    return ControllerMachine_configuration_refuse(
                        parser, CONTROLLER_MACHINE_CONFIGURATION_ERROR_DUPLICATE_REGION, parser->position,
                        "Duplicate region", -1);
                }
                parser->seen[entry] = 1;
            }
            ControllerMachine_configuration_next(parser);
            if (!ControllerMachine_configuration_at_mark(parser, ':')) {
                return ControllerMachine_configuration_expected(parser, "':'");
            }
            ControllerMachine_configuration_next(parser);
            if (parser->token == CONTROLLER_MACHINE_CONFIGURATION_TOKEN_DONE || parser->token == CONTROLLER_MACHINE_CONFIGURATION_TOKEN_INIT) {
                child = parser->token == CONTROLLER_MACHINE_CONFIGURATION_TOKEN_DONE
                    ? CONTROLLER_MACHINE_REGION_SLOT_DONE
                    : CONTROLLER_MACHINE_REGION_SLOT_PENDING;
                ControllerMachine_configuration_next(parser);
            } else if (parser->token == CONTROLLER_MACHINE_CONFIGURATION_TOKEN_NAME && depth >= 2) {
                return ControllerMachine_configuration_refuse(
                    parser, CONTROLLER_MACHINE_CONFIGURATION_ERROR_TOO_DEEP, parser->position,
                    "Region blocks nest deeper than the model allows near", -1);
            } else if (!ControllerMachine_configuration_position(parser, entry, depth + 1, &child)) {
                return CONTROLLER_MACHINE_FAILURE;
            }
            if (parser->resolve) {
                parser->work->regions[entry] = child;
            }
            if (!ControllerMachine_configuration_at_mark(parser, ',')) {
                break;
            }
            ControllerMachine_configuration_next(parser);
        }
        if (!ControllerMachine_configuration_at_mark(parser, '}')) {
            return ControllerMachine_configuration_expected(parser, "'}'");
        }
        ControllerMachine_configuration_next(parser);
    }
    *end = state;
    return CONTROLLER_MACHINE_SUCCESS;
}

CONTROLLER_MACHINE_API int ControllerMachine_configuration_parse(
    const char *text,
    ControllerMachineConfiguration *configuration,
    ControllerMachineConfigurationError *error)
{
    ControllerMachineConfiguration work;
    unsigned char seen[2];
    ControllerMachineConfigurationParser parser;
    ControllerMachineStateId at = 0;
    if (text == NULL || configuration == NULL) {
        ControllerMachineConfigurationWriter writer = ControllerMachine_configuration_report(error, CONTROLLER_MACHINE_CONFIGURATION_ERROR_ARGUMENT, 0);
        ControllerMachine_configuration_put_text(&writer, text == NULL ? "Text pointer is NULL." : "Configuration pointer is NULL.");
        ControllerMachine_configuration_finish(&writer);
        return CONTROLLER_MACHINE_FAILURE;
    }
    memset(&work, 0, sizeof(work));
    memset(seen, 0, sizeof(seen));
    parser.text = text;
    parser.work = &work;
    parser.seen = seen;
    parser.error = error;
    for (parser.resolve = 0; parser.resolve < 2; ++parser.resolve) {
        ControllerMachine_configuration_scan(&parser, 0);
        if (!ControllerMachine_configuration_position(&parser, -1, 0, &at)) {
            return CONTROLLER_MACHINE_FAILURE;
        }
        if (parser.token != CONTROLLER_MACHINE_CONFIGURATION_TOKEN_END) {
            return ControllerMachine_configuration_expected(&parser, "end of input");
        }
    }
    work.at = at;
    *configuration = work;
    return CONTROLLER_MACHINE_SUCCESS;
}

#undef CONTROLLER_MACHINE_CONFIGURATION_TOKEN_END
#undef CONTROLLER_MACHINE_CONFIGURATION_TOKEN_NAME
#undef CONTROLLER_MACHINE_CONFIGURATION_TOKEN_INIT
#undef CONTROLLER_MACHINE_CONFIGURATION_TOKEN_DONE
#undef CONTROLLER_MACHINE_CONFIGURATION_TOKEN_MARK
#endif



/* One transition: its target state id (-1 for a state, -2 for the exit of the enclosing scope), the event
 * id it needs (-1 for none), its guard and its effect. */
typedef struct _ControllerMachineTransition {
    int to;
    int event;
    _ControllerMachineGuardFn guard;
    _ControllerMachineActionFn effect;
} _ControllerMachineTransition;

/* What the engine knows about one state. kind: 0 leaf, 1 composite, 2 owner of regions. */
typedef struct _ControllerMachineStateInfo {
    int kind;
    _ControllerMachineActionFn enter;
    _ControllerMachineActionFn during;
    _ControllerMachineActionFn exit;
    const int *initial;
    int initial_count;
    const int *outgoing;
    int outgoing_count;
    const int *regions;
    int region_count;
} _ControllerMachineStateInfo;

typedef struct _ControllerMachineRegionInfo {
    int owner;
    const int *initial;
    int initial_count;
} _ControllerMachineRegionInfo;

static PYFCSTM_GENERATED_UNUSED int _ControllerMachine_hook(
    _ControllerMachinePriv *m,
    int hook_id,
    int action_id,
    int stage_id,
    int target_id,
    int ref_id,
    int state,
    int aspect_scope);
static int _ControllerMachine_stage_1_during_0(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->motor = 0;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_1_during(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)scope;
    if (_ControllerMachine_stage_1_during_0(machine, scope) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_3_during_0(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->motor = 0;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_3_during(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)scope;
    if (_ControllerMachine_stage_3_during_0(machine, scope) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_4_during_0(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->motor = 1;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_4_during(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)scope;
    if (_ControllerMachine_stage_4_during_0(machine, scope) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_5_during_0(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    if (((ControllerMachine_get_input_fault(machine)) != (0))) {
        scope->permit = 0;
    } else {
        scope->permit = 1;
    }
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_stage_5_during(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)scope;
    if (_ControllerMachine_stage_5_during_0(machine, scope) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_3(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    *result = !!(((scope->_forced_0) == (1)));
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_effect_3(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->_forced_0 = 0;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_5(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    *result = !!(((scope->_forced_0) == (1)));
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_effect_6(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->_forced_0 = 1;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_7(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    if (((scope->permit) != (0))) {
    }
    *result = !!(((((scope->permit) != (0))) && (((ControllerMachine_get_input_requested(machine)) != (0)))));
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_8(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    *result = !!(((scope->_forced_0) == (1)));
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_effect_9(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->_forced_0 = 1;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_10(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    if (!(((scope->permit) == (0)))) {
    }
    *result = !!(((((scope->permit) == (0))) || (((ControllerMachine_get_input_requested(machine)) == (0)))));
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_11(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    *result = !!(((scope->_forced_0) == (1)));
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_effect_12(ControllerMachine *machine, ControllerMachineVars *scope)
{
    (void)machine;
    (void)scope;
    scope->_forced_0 = 1;
    return CONTROLLER_MACHINE_SUCCESS;
}
static int _ControllerMachine_guard_13(ControllerMachine *machine, const ControllerMachineVars *scope, int *result)
{
    (void)machine;
    (void)scope;
    *result = !!(((scope->_forced_0) == (0)));
    return CONTROLLER_MACHINE_SUCCESS;
}
static const _ControllerMachineTransition _ControllerMachine_transitions[16] = {
    {1, -1, NULL, NULL},
    {-2, -1, NULL, NULL},
    {2, 0, NULL, NULL},
    {1, -1, _ControllerMachine_guard_3, _ControllerMachine_effect_3},
    {6, 1, NULL, NULL},
    {-2, -1, _ControllerMachine_guard_5, NULL},
    {-2, 1, NULL, _ControllerMachine_effect_6},
    {4, -1, _ControllerMachine_guard_7, NULL},
    {-2, -1, _ControllerMachine_guard_8, NULL},
    {-2, 1, NULL, _ControllerMachine_effect_9},
    {3, -1, _ControllerMachine_guard_10, NULL},
    {-2, -1, _ControllerMachine_guard_11, NULL},
    {-2, 1, NULL, _ControllerMachine_effect_12},
    {1, -1, _ControllerMachine_guard_13, NULL},
    {3, -1, NULL, NULL},
    {5, -1, NULL, NULL},
};
static const int _ControllerMachine_initial_0[1] = {0};
static const int _ControllerMachine_outgoing_0[1] = {1};
static const int _ControllerMachine_region_list_0[1] = {0};
static const int _ControllerMachine_initial_1[1] = {0};
static const int _ControllerMachine_outgoing_1[1] = {2};
static const int _ControllerMachine_region_list_1[1] = {0};
static const int _ControllerMachine_initial_2[1] = {0};
static const int _ControllerMachine_outgoing_2[2] = {3, 4};
static const int _ControllerMachine_region_list_2[2] = {0, 1};
static const int _ControllerMachine_initial_3[1] = {0};
static const int _ControllerMachine_outgoing_3[3] = {5, 6, 7};
static const int _ControllerMachine_region_list_3[1] = {0};
static const int _ControllerMachine_initial_4[1] = {0};
static const int _ControllerMachine_outgoing_4[3] = {8, 9, 10};
static const int _ControllerMachine_region_list_4[1] = {0};
static const int _ControllerMachine_initial_5[1] = {0};
static const int _ControllerMachine_outgoing_5[2] = {11, 12};
static const int _ControllerMachine_region_list_5[1] = {0};
static const int _ControllerMachine_initial_6[1] = {0};
static const int _ControllerMachine_outgoing_6[1] = {13};
static const int _ControllerMachine_region_list_6[1] = {0};
static const int _ControllerMachine_region_initial_0[1] = {14};
static const int _ControllerMachine_region_initial_1[1] = {15};
static const _ControllerMachineStateInfo _ControllerMachine_states[7] = {
    {1, NULL, NULL, NULL, _ControllerMachine_initial_0, 1, _ControllerMachine_outgoing_0, 1, _ControllerMachine_region_list_0, 0},
    {0, NULL, _ControllerMachine_stage_1_during, NULL, _ControllerMachine_initial_1, 0, _ControllerMachine_outgoing_1, 1, _ControllerMachine_region_list_1, 0},
    {2, NULL, NULL, NULL, _ControllerMachine_initial_2, 0, _ControllerMachine_outgoing_2, 2, _ControllerMachine_region_list_2, 2},
    {0, NULL, _ControllerMachine_stage_3_during, NULL, _ControllerMachine_initial_3, 0, _ControllerMachine_outgoing_3, 3, _ControllerMachine_region_list_3, 0},
    {0, NULL, _ControllerMachine_stage_4_during, NULL, _ControllerMachine_initial_4, 0, _ControllerMachine_outgoing_4, 3, _ControllerMachine_region_list_4, 0},
    {0, NULL, _ControllerMachine_stage_5_during, NULL, _ControllerMachine_initial_5, 0, _ControllerMachine_outgoing_5, 2, _ControllerMachine_region_list_5, 0},
    {0, NULL, NULL, NULL, _ControllerMachine_initial_6, 0, _ControllerMachine_outgoing_6, 1, _ControllerMachine_region_list_6, 0},
};
static const _ControllerMachineRegionInfo _ControllerMachine_regions_info[2] = {
    {2, _ControllerMachine_region_initial_0, 1},
    {2, _ControllerMachine_region_initial_1, 1},
};
static const int _ControllerMachine_is_pseudo[7] = {0, 0, 0, 0, 0, 0, 1};
static const int _ControllerMachine_scope_parent[9] = {-1, 0, 0, 7, 7, 8, 0, 2, 2};
static const int _ControllerMachine_flush_order[9] = {3, 4, 5, 7, 8, 1, 2, 6, 0};
static const int _ControllerMachine_enclosing_region[7] = {-1, -1, -1, 0, 0, 1, -1};
static const _ControllerMachineActionFn _ControllerMachine_plain_before[7] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL};
static const _ControllerMachineActionFn _ControllerMachine_plain_after[7] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL};
static const _ControllerMachineActionFn _ControllerMachine_aspect_before[9] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
static const _ControllerMachineActionFn _ControllerMachine_aspect_after[9] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
static const char *const _ControllerMachine_state_paths[7] = {"Controller", "Controller.Idle", "Controller.Running", "Controller.Running.Motion.Off", "Controller.Running.Motion.On", "Controller.Running.Safety.Watching", "Controller.__forced_gate_0"};
static PYFCSTM_GENERATED_UNUSED const char *const _ControllerMachine_state_names[7] = {"Controller", "Idle", "Running", "Off", "On", "Watching", "__forced_gate_0"};
static PYFCSTM_GENERATED_UINT64 _ControllerMachine_vars_hash(const ControllerMachineVars *v)
{
    PYFCSTM_GENERATED_UINT64 h = CONTROLLER_MACHINE_K_FNV_BASIS, x;
    double d;
    (void)d;
    (void)x;
    (void)v;
    x = (PYFCSTM_GENERATED_UINT64)v->permit;
    h = (h ^ x) * CONTROLLER_MACHINE_K_FNV_PRIME;
    h ^= h >> 29;
    x = (PYFCSTM_GENERATED_UINT64)v->motor;
    h = (h ^ x) * CONTROLLER_MACHINE_K_FNV_PRIME;
    h ^= h >> 29;
    x = (PYFCSTM_GENERATED_UINT64)v->_forced_0;
    h = (h ^ x) * CONTROLLER_MACHINE_K_FNV_PRIME;
    h ^= h >> 29;
    return h;
}
static int _ControllerMachine_vars_equal(const ControllerMachineVars *a, const ControllerMachineVars *b)
{
    (void)a;
    (void)b;
    if (a->permit != b->permit) {
        return 0;
    }
    if (a->motor != b->motor) {
        return 0;
    }
    if (a->_forced_0 != b->_forced_0) {
        return 0;
    }
    return 1;
}

/* ---------------------------------------------------------------------------
 * Execution engine. Each function names the simulator method it follows.
 * ------------------------------------------------------------------------- */

#define CONTROLLER_MACHINE_K_MIX(h, v) ((h) = (((h) ^ (PYFCSTM_GENERATED_UINT64)(v)) * CONTROLLER_MACHINE_K_FNV_PRIME) ^ ((h) >> 31))

static _ControllerMachineStack _ControllerMachine_stack_of(_ControllerMachineCtx *c, int stack)
{
    _ControllerMachineStack s;
    if (stack < 0) {
        s.frames = c->main.frames;
        s.size = &c->main.size;
        s.capacity = 2;
    } else {
        s.frames = c->regions[stack].frames;
        s.size = &c->regions[stack].size;
        s.capacity = 1;
    }
    s.stack = stack;
    return s;
}

static int _ControllerMachine_is_stoppable(int state)
{
    return _ControllerMachine_states[state].kind == 0 && !_ControllerMachine_is_pseudo[state];
}

static int _ControllerMachine_no_outgoing_pseudo(int state)
{
    return _ControllerMachine_is_pseudo[state] && _ControllerMachine_states[state].outgoing_count == 0;
}

static int _ControllerMachine_region_done(const _ControllerMachineCtx *c, int region)
{
    return c->regions[region].size == 0 && c->regions[region].region_mode == CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
}

static int _ControllerMachine_region_pending(const _ControllerMachineCtx *c, int region)
{
    return c->regions[region].size == 0 && c->regions[region].region_mode != CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
}

/* Run an action of the model: 0 on success or when there is none, -1 when it failed. */
static int _ControllerMachine_run_action(_ControllerMachinePriv *m, _ControllerMachineCtx *c, _ControllerMachineActionFn fn)
{
    return fn == NULL || fn(_ControllerMachine_pub(m), &c->vars) == CONTROLLER_MACHINE_SUCCESS ? 0 : -1;
}

static void _ControllerMachine_fail(_ControllerMachinePriv *m, int kind, const char *text)
{
    m->error_kind = kind;
    _ControllerMachine_set_error(_ControllerMachine_pub(m), "%s", text);
}

/* _check_structural_limit: a stack that nests deeper than the safety limit is an unbounded chain. */
static int _ControllerMachine_check_depth(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, int stack)
{
    int depth = stack < 0 ? c->main.size : c->regions[stack].size + 1;
    if (depth > CONTROLLER_MACHINE_K_DEPTH_LIMIT) {
        _ControllerMachine_fail(
            m,
            CONTROLLER_MACHINE_K_E_DEPTH,
            "Speculative DFS exceeded the structural stack-depth safety limit (64) without reaching a stoppable state "
            "or pruning; the state machine likely contains an invalid unbounded nesting chain.");
        return -1;
    }
    return 0;
}

/* ---- arena: copies of contexts, used last in first out ---- */

static int _ControllerMachine_arena_alloc(_ControllerMachinePriv *m, const _ControllerMachineCtx *src, int stack)
{
    int k;
    if (m->arena_top >= CONTROLLER_MACHINE_ARENA_CAPACITY) {
        _ControllerMachine_set_error(
            _ControllerMachine_pub(m),
            "Speculative search exceeded the capacity safety limit (%d configurations); "
            "define CONTROLLER_MACHINE_ARENA_CAPACITY to a larger value to allow a longer search.",
            (int)CONTROLLER_MACHINE_ARENA_CAPACITY);
        m->error_kind = CONTROLLER_MACHINE_K_E_CAPACITY;
        return -1;
    }
    k = m->arena_top++;
    m->arena[k].ctx = *src;
    m->arena[k].stack = (short)stack;
    m->arena[k].parent = -1;
    m->arena[k].visited = 0;
    m->arena[k].ended = 0;
    m->arena[k].hash = 0;
    m->arena[k].hashed = 0;
    return k;
}

/* ---- signatures (_stack_shape, _create_execution_signature, _enclosing_shapes) ---- */

static int _ControllerMachine_region_equal(const _ControllerMachineCtx *a, const _ControllerMachineCtx *b, int region);

static int _ControllerMachine_frames_equal(const _ControllerMachineCtx *a, const _ControllerMachineCtx *b, const _ControllerMachineFrame *fa, const _ControllerMachineFrame *fb, int n, int skip)
{
    int i, k;
    for (i = 0; i < n; ++i) {
        if (fa[i].state != fb[i].state || fa[i].mode != fb[i].mode
            || fa[i].plain_before_pending != fb[i].plain_before_pending) {
            return 0;
        }
        if (_ControllerMachine_states[fa[i].state].kind == 2) {
            for (k = 0; k < _ControllerMachine_states[fa[i].state].region_count; ++k) {
                if (i == n - 1 && k == skip) {
                    continue;
                }
                if (!_ControllerMachine_region_equal(a, b, _ControllerMachine_states[fa[i].state].regions[k])) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int _ControllerMachine_region_equal(const _ControllerMachineCtx *a, const _ControllerMachineCtx *b, int region)
{
    const _ControllerMachineRegionStack *x = &a->regions[region];
    const _ControllerMachineRegionStack *y = &b->regions[region];
    if (x->region_mode != y->region_mode) {
        return 0;
    }
    if (x->region_mode == CONTROLLER_MACHINE_K_RM_NONE) {
        return 1;
    }
    if (x->plain_before_pending != y->plain_before_pending || x->size != y->size) {
        return 0;
    }
    return _ControllerMachine_frames_equal(a, b, x->frames, y->frames, x->size, -1);
}

static int _ControllerMachine_stack_equal(const _ControllerMachineCtx *a, const _ControllerMachineCtx *b, int stack, int skip)
{
    if (stack < 0) {
        if (a->main.size != b->main.size) {
            return 0;
        }
        return _ControllerMachine_frames_equal(a, b, a->main.frames, b->main.frames, a->main.size, skip);
    }
    {
        const _ControllerMachineRegionStack *x = &a->regions[stack];
        const _ControllerMachineRegionStack *y = &b->regions[stack];
        if (x->region_mode != y->region_mode) {
            return 0;
        }
        if (x->region_mode == CONTROLLER_MACHINE_K_RM_NONE) {
            return 1;
        }
        if (x->plain_before_pending != y->plain_before_pending || x->size != y->size) {
            return 0;
        }
        return _ControllerMachine_frames_equal(a, b, x->frames, y->frames, x->size, skip);
    }
}

static PYFCSTM_GENERATED_UINT64 _ControllerMachine_frames_hash(const _ControllerMachineCtx *c, const _ControllerMachineFrame *f, int n, PYFCSTM_GENERATED_UINT64 h);

static PYFCSTM_GENERATED_UINT64 _ControllerMachine_region_hash(const _ControllerMachineCtx *c, int region, PYFCSTM_GENERATED_UINT64 h)
{
    const _ControllerMachineRegionStack *x = &c->regions[region];
    CONTROLLER_MACHINE_K_MIX(h, 0x100 + x->region_mode);
    if (x->region_mode == CONTROLLER_MACHINE_K_RM_NONE) {
        return h;
    }
    CONTROLLER_MACHINE_K_MIX(h, x->plain_before_pending);
    CONTROLLER_MACHINE_K_MIX(h, x->size);
    return _ControllerMachine_frames_hash(c, x->frames, x->size, h);
}

static PYFCSTM_GENERATED_UINT64 _ControllerMachine_frames_hash(const _ControllerMachineCtx *c, const _ControllerMachineFrame *f, int n, PYFCSTM_GENERATED_UINT64 h)
{
    int i, k;
    for (i = 0; i < n; ++i) {
        CONTROLLER_MACHINE_K_MIX(h, f[i].state);
        CONTROLLER_MACHINE_K_MIX(h, f[i].mode);
        CONTROLLER_MACHINE_K_MIX(h, f[i].plain_before_pending);
        if (_ControllerMachine_states[f[i].state].kind == 2) {
            for (k = 0; k < _ControllerMachine_states[f[i].state].region_count; ++k) {
                h = _ControllerMachine_region_hash(c, _ControllerMachine_states[f[i].state].regions[k], h);
            }
        }
    }
    return h;
}

static PYFCSTM_GENERATED_UINT64 _ControllerMachine_signature_hash(const _ControllerMachineCtx *c, int stack)
{
    PYFCSTM_GENERATED_UINT64 h = _ControllerMachine_vars_hash(&c->vars);
    CONTROLLER_MACHINE_K_MIX(h, stack + 7);
    if (stack < 0) {
        CONTROLLER_MACHINE_K_MIX(h, c->main.size);
        return _ControllerMachine_frames_hash(c, c->main.frames, c->main.size, h);
    }
    return _ControllerMachine_region_hash(c, stack, h);
}

static int _ControllerMachine_signature_equal(const _ControllerMachineCtx *a, const _ControllerMachineCtx *b, int stack)
{
    return _ControllerMachine_vars_equal(&a->vars, &b->vars) && _ControllerMachine_stack_equal(a, b, stack, -1);
}

/*
 * The hash of a node only filters candidates for the exact comparison above, so it is computed when a
 * search or a run has grown past SMALL_SET nodes and compared directly before that. Either way the
 * answer is decided by signature_equal.
 */
#define CONTROLLER_MACHINE_K_SMALL_SET 8

static PYFCSTM_GENERATED_UINT64 _ControllerMachine_node_hash(_ControllerMachinePriv *m, int k)
{
    if (!m->arena[k].hashed) {
        m->arena[k].hash = _ControllerMachine_signature_hash(&m->arena[k].ctx, m->arena[k].stack);
        m->arena[k].hashed = 1;
    }
    return m->arena[k].hash;
}

static int _ControllerMachine_chain_equal(const _ControllerMachineCtx *a, const _ControllerMachineOuter *oa, const _ControllerMachineCtx *b, const _ControllerMachineOuter *ob)
{
    while (oa != NULL && ob != NULL) {
        if (oa->stack != ob->stack || oa->index != ob->index) {
            return 0;
        }
        if (!_ControllerMachine_stack_equal(a, b, oa->stack, oa->index)) {
            return 0;
        }
        oa = oa->parent;
        ob = ob->parent;
    }
    return oa == NULL && ob == NULL;
}

static int _ControllerMachine_ledger_equal(const _ControllerMachineCtx *a, const _ControllerMachineCtx *b)
{
    return memcmp(a->before_done, b->before_done, sizeof(a->before_done)) == 0
        && memcmp(a->after_pending, b->after_pending, sizeof(a->after_pending)) == 0;
}

static int _ControllerMachine_on_trail(const _ControllerMachinePriv *m, int kind, const _ControllerMachineCtx *c, int stack, const _ControllerMachineOuter *chain)
{
    int i;
    for (i = 0; i < m->trail_size; ++i) {
        const _ControllerMachineTrailEntry *e = &m->trail[i];
        if (e->kind != kind || e->stack != stack) {
            continue;
        }
        if (!_ControllerMachine_signature_equal(e->ctx, c, stack)) {
            continue;
        }
        if (!_ControllerMachine_chain_equal(e->ctx, e->chain, c, chain)) {
            continue;
        }
        if (kind == CONTROLLER_MACHINE_K_ORIGIN && !_ControllerMachine_ledger_equal(e->ctx, c)) {
            continue;
        }
        return 1;
    }
    return 0;
}

static int _ControllerMachine_trail_push(_ControllerMachinePriv *m, int kind, const _ControllerMachineCtx *c, int stack, const _ControllerMachineOuter *chain)
{
    if (m->trail_size >= CONTROLLER_MACHINE_TRAIL_CAPACITY) {
        _ControllerMachine_set_error(
            _ControllerMachine_pub(m),
            "Speculative search exceeded the capacity safety limit (%d nested checks); "
            "define CONTROLLER_MACHINE_TRAIL_CAPACITY to a larger value to allow deeper nesting.",
            (int)CONTROLLER_MACHINE_TRAIL_CAPACITY);
        m->error_kind = CONTROLLER_MACHINE_K_E_CAPACITY;
        return -1;
    }
    m->trail[m->trail_size].kind = kind;
    m->trail[m->trail_size].ctx = c;
    m->trail[m->trail_size].stack = stack;
    m->trail[m->trail_size].chain = chain;
    ++m->trail_size;
    return 0;
}

/* ---- aspects (_run_scoped_during, _flush_after_aspects) ---- */

static int _ControllerMachine_run_leaf_during(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int state)
{
    int chain[9 + 1], n = 0, scope, i;
    for (scope = _ControllerMachine_scope_parent[state]; scope >= 0; scope = _ControllerMachine_scope_parent[scope]) {
        chain[n++] = scope;
    }
    if (!_ControllerMachine_is_pseudo[state]) {
        for (i = n - 1; i >= 0; --i) {
            scope = chain[i];
            if (!c->before_done[scope]) {
                c->before_done[scope] = 1;
                if (_ControllerMachine_run_action(m, c, _ControllerMachine_aspect_before[scope]) != 0) {
                    return -1;
                }
            }
        }
    }
    if (_ControllerMachine_run_action(m, c, _ControllerMachine_states[state].during) != 0) {
        return -1;
    }
    if (!_ControllerMachine_is_pseudo[state]) {
        for (i = 0; i < n; ++i) {
            c->after_pending[chain[i]] = 1;
        }
    }
    return 0;
}

static int _ControllerMachine_under_scope(int scope, int ancestor)
{
    while (scope >= 0) {
        if (scope == ancestor) {
            return 1;
        }
        scope = _ControllerMachine_scope_parent[scope];
    }
    return 0;
}

static int _ControllerMachine_flush_after(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int prefix_scope)
{
    int k;
    for (k = 0; k < 9; ++k) {
        int scope = _ControllerMachine_flush_order[k];
        if (!c->after_pending[scope]) {
            continue;
        }
        if (prefix_scope >= 0 && !_ControllerMachine_under_scope(scope, prefix_scope)) {
            continue;
        }
        c->after_pending[scope] = 0;
        if (_ControllerMachine_run_action(m, c, _ControllerMachine_aspect_after[scope]) != 0) {
            return -1;
        }
    }
    return 0;
}

/* ---- structural steps (_enter_state, _execute_*_on_context) ---- */

static int _ControllerMachine_enter_state(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, int state)
{
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    int index, k;
    if (*st.size >= st.capacity) {
        _ControllerMachine_fail(m, CONTROLLER_MACHINE_K_E_OTHER, "Runtime stack overflow.");
        return -1;
    }
    index = (*st.size)++;
    st.frames[index].state = (short)state;
    st.frames[index].mode = CONTROLLER_MACHINE_K_ACTIVE;
    st.frames[index].plain_before_pending = 0;
    if (_ControllerMachine_no_outgoing_pseudo(state)) {
        return 0;
    }
    if (_ControllerMachine_run_action(m, c, _ControllerMachine_states[state].enter) != 0) {
        return -1;
    }
    if (_ControllerMachine_states[state].kind == 0) {
        if (_ControllerMachine_run_leaf_during(m, c, state) != 0) {
            return -1;
        }
        st.frames[index].mode = CONTROLLER_MACHINE_K_AFTER_ENTRY;
    } else {
        st.frames[index].mode = CONTROLLER_MACHINE_K_INIT_WAIT;
        st.frames[index].plain_before_pending = 1;
        for (k = 0; k < _ControllerMachine_states[state].region_count; ++k) {
            _ControllerMachineRegionStack *rs = &c->regions[_ControllerMachine_states[state].regions[k]];
            rs->size = 0;
            rs->region_mode = CONTROLLER_MACHINE_K_RM_NONE;
            rs->plain_before_pending = 0;
        }
    }
    return 0;
}

/* The top is a waiting composite or a region frame. */
static int _ControllerMachine_execute_initial(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, int tid)
{
    const _ControllerMachineTransition *t = &_ControllerMachine_transitions[tid];
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    int index = *st.size - 1;

    if (c == &m->ctx && m->speculation == 0)
        m->coverage[tid / 64] |= 1ULL << (tid % 64);
    if (c == &m->ctx && m->speculation == 0 && t->event >= 0) {
        if (m->event_count == (int)(sizeof(m->event_log) / sizeof(m->event_log[0]))) {
            _ControllerMachine_fail(m, CONTROLLER_MACHINE_K_E_CAPACITY, "Event log capacity exceeded.");
            return -1;
        }
        m->event_log[m->event_count++] = t->event;
    }
    if (_ControllerMachine_run_action(m, c, t->effect) != 0) {
        return -1;
    }
    if (!_ControllerMachine_is_pseudo[t->to]) {
        if (index >= 0) {
            if (st.frames[index].plain_before_pending) {
                if (_ControllerMachine_run_action(m, c, _ControllerMachine_plain_before[st.frames[index].state]) != 0) {
                    return -1;
                }
                st.frames[index].plain_before_pending = 0;
            }
        } else if (c->regions[stack].plain_before_pending) {
            if (_ControllerMachine_run_action(m, c, _ControllerMachine_plain_before[_ControllerMachine_regions_info[stack].owner]) != 0) {
                return -1;
            }
            c->regions[stack].plain_before_pending = 0;
        }
    }
    if (_ControllerMachine_enter_state(m, c, stack, t->to) != 0) {
        return -1;
    }
    if (index >= 0) {
        st.frames[index].mode = CONTROLLER_MACHINE_K_ACTIVE;
    } else {
        c->regions[stack].region_mode = CONTROLLER_MACHINE_K_ACTIVE;
    }
    return 0;
}

/* 1 when the machine ended, 0 otherwise, -1 on error. */
static int _ControllerMachine_execute_transition(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, int tid)
{
    const _ControllerMachineTransition *t = &_ControllerMachine_transitions[tid];
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    int source = st.frames[*st.size - 1].state;

    if (c == &m->ctx && m->speculation == 0)
        m->coverage[tid / 64] |= 1ULL << (tid % 64);
    if (c == &m->ctx && m->speculation == 0 && t->event >= 0) {
        if (m->event_count == (int)(sizeof(m->event_log) / sizeof(m->event_log[0]))) {
            _ControllerMachine_fail(m, CONTROLLER_MACHINE_K_E_CAPACITY, "Event log capacity exceeded.");
            return -1;
        }
        m->event_log[m->event_count++] = t->event;
    }
    if (_ControllerMachine_run_action(m, c, _ControllerMachine_states[source].exit) != 0) {
        return -1;
    }
    if (_ControllerMachine_run_action(m, c, t->effect) != 0) {
        return -1;
    }
    --*st.size;
    if (t->to == -2) {
        int parent;
        if (_ControllerMachine_is_pseudo[source] && *st.size > 0 && st.frames[*st.size - 1].state == _ControllerMachine_scope_parent[source]
            && st.frames[*st.size - 1].plain_before_pending) {
            st.frames[*st.size - 1].plain_before_pending = 0;
        }
        if (*st.size == 0) {
            if (stack >= 0) {
                c->regions[stack].region_mode = CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
                return 0;
            }
            c->ended = 1;
            return 1;
        }
        parent = st.frames[*st.size - 1].state;
        if (_ControllerMachine_run_action(m, c, _ControllerMachine_plain_after[parent]) != 0) {
            return -1;
        }
        if (stack < 0 && *st.size == 1) {
            if (_ControllerMachine_run_action(m, c, _ControllerMachine_states[parent].exit) != 0) {
                return -1;
            }
            *st.size = 0;
            c->ended = 1;
            return 1;
        }
        st.frames[*st.size - 1].mode = CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
        return 0;
    }
    if (_ControllerMachine_is_pseudo[source] && !_ControllerMachine_is_pseudo[t->to]) {
        if (*st.size > 0) {
            _ControllerMachineFrame *p = &st.frames[*st.size - 1];
            if (p->plain_before_pending) {
                if (_ControllerMachine_run_action(m, c, _ControllerMachine_plain_before[p->state]) != 0) {
                    return -1;
                }
                p->plain_before_pending = 0;
            }
        } else if (c->regions[stack].plain_before_pending) {
            if (_ControllerMachine_run_action(m, c, _ControllerMachine_plain_before[_ControllerMachine_regions_info[stack].owner]) != 0) {
                return -1;
            }
            c->regions[stack].plain_before_pending = 0;
        }
    }
    return _ControllerMachine_enter_state(m, c, stack, t->to) != 0 ? -1 : 0;
}

/* The candidates of the top of a stack: its outgoing transitions or its initial transitions. */
static void _ControllerMachine_candidates(const _ControllerMachineCtx *c, int stack, int initial, const int **ids, int *count)
{
    const _ControllerMachineFrame *f = stack < 0 ? c->main.frames : c->regions[stack].frames;
    int depth = stack < 0 ? c->main.size : c->regions[stack].size;
    if (initial) {
        if (depth > 0) {
            *ids = _ControllerMachine_states[f[depth - 1].state].initial;
            *count = _ControllerMachine_states[f[depth - 1].state].initial_count;
        } else {
            *ids = _ControllerMachine_regions_info[stack].initial;
            *count = _ControllerMachine_regions_info[stack].initial_count;
        }
        return;
    }
    *ids = _ControllerMachine_states[f[depth - 1].state].outgoing;
    *count = _ControllerMachine_states[f[depth - 1].state].outgoing_count;
}

static int _ControllerMachine_search(_ControllerMachinePriv *m, const _ControllerMachineCtx *start, int stack, const _ControllerMachineOuter *outer, const _ControllerMachineCtx *trail0);
static int _ControllerMachine_init_group(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, const _ControllerMachineOuter *outer);
static int _ControllerMachine_advance_stack(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, _ControllerMachineRun *run);

/* _validate_transition */
static int _ControllerMachine_validate_transition(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, int stack, int tid)
{
    int mark = m->arena_top, k, e, r;
    k = _ControllerMachine_arena_alloc(m, c, stack);
    if (k < 0) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    e = _ControllerMachine_execute_transition(m, &m->arena[k].ctx, stack, tid);
    if (e < 0) {
        m->arena_top = mark;
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    if (e == 1) {
        m->arena_top = mark;
        return CONTROLLER_MACHINE_K_B_TRUE;
    }
    r = _ControllerMachine_search(m, &m->arena[k].ctx, stack, m->outer, c);
    m->arena_top = mark;
    return r;
}

/* _validate_initial_transition */
static int _ControllerMachine_validate_initial(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, int stack, int tid)
{
    int mark = m->arena_top, k, r;
    k = _ControllerMachine_arena_alloc(m, c, stack);
    if (k < 0) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    if (_ControllerMachine_execute_initial(m, &m->arena[k].ctx, stack, tid) != 0) {
        m->arena_top = mark;
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    r = _ControllerMachine_search(m, &m->arena[k].ctx, stack, m->outer, c);
    m->arena_top = mark;
    return r;
}

/* _check_candidate */
static int _ControllerMachine_check_candidate(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, int stack, int tid, int validator)
{
    const _ControllerMachineTransition *t = &_ControllerMachine_transitions[tid];
    int ok = 1, r;
    if (t->event >= 0 && !_ControllerMachine_event_active(m, c, t->event)) {
        return CONTROLLER_MACHINE_K_B_FALSE;
    }
    if (t->guard != NULL && t->guard(_ControllerMachine_pub(m), &c->vars, &ok) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    if (!ok) {
        return CONTROLLER_MACHINE_K_B_FALSE;
    }
    if (validator == CONTROLLER_MACHINE_K_V_NONE) {
        return CONTROLLER_MACHINE_K_B_TRUE;
    }
    /* A check under way owns the point it started from; coming back to it further in is a loop. */
    if (_ControllerMachine_on_trail(m, CONTROLLER_MACHINE_K_ORIGIN, c, stack, m->outer)) {
        return CONTROLLER_MACHINE_K_B_LOOP;
    }
    if (_ControllerMachine_trail_push(m, CONTROLLER_MACHINE_K_ORIGIN, c, stack, m->outer) != 0) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    ++m->speculation;
    r = validator == CONTROLLER_MACHINE_K_V_INITIAL ? _ControllerMachine_validate_initial(m, c, stack, tid) : _ControllerMachine_validate_transition(m, c, stack, tid);
    --m->speculation;
    --m->trail_size;
    return r;
}

/* _select_valid_candidate */
static int _ControllerMachine_select_valid(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, int stack, int initial)
{
    const int *ids;
    int count, i, loop = 0;
    _ControllerMachine_candidates(c, stack, initial, &ids, &count);
    for (i = 0; i < count; ++i) {
        int r = _ControllerMachine_check_candidate(m, c, stack, ids[i], initial ? CONTROLLER_MACHINE_K_V_INITIAL : CONTROLLER_MACHINE_K_V_TRANSITION);
        if (r == CONTROLLER_MACHINE_K_B_ERR) {
            return CONTROLLER_MACHINE_K_SEL_ERR;
        }
        if (r == CONTROLLER_MACHINE_K_B_LOOP) {
            loop = 1;
            continue;
        }
        if (r == CONTROLLER_MACHINE_K_B_TRUE) {
            return ids[i];
        }
    }
    return loop ? CONTROLLER_MACHINE_K_SEL_LOOP : CONTROLLER_MACHINE_K_SEL_NONE;
}

/* _owner_can_continue */
static int _ControllerMachine_owner_can_continue(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, int stack, const _ControllerMachineOuter *outer)
{
    int r;
    if (_ControllerMachine_on_trail(m, CONTROLLER_MACHINE_K_CONT, c, stack, outer)) {
        return CONTROLLER_MACHINE_K_B_LOOP;
    }
    if (_ControllerMachine_trail_push(m, CONTROLLER_MACHINE_K_CONT, c, stack, outer) != 0) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    r = _ControllerMachine_search(m, c, stack, outer, NULL);
    --m->trail_size;
    return r;
}

/* _continuation_viable: the region on top of its branch is finished in `c`. */
static int _ControllerMachine_continuation_viable(_ControllerMachinePriv *m, const _ControllerMachineCtx *c, const _ControllerMachineOuter *outer)
{
    int owner, k, mark = m->arena_top, r;
    _ControllerMachineStack os = _ControllerMachine_stack_of((_ControllerMachineCtx *)c, outer->stack);
    owner = os.frames[*os.size - 1].state;
    for (k = 0; k < _ControllerMachine_states[owner].region_count; ++k) {
        if (!_ControllerMachine_region_done(c, _ControllerMachine_states[owner].regions[k])) {
            return CONTROLLER_MACHINE_K_B_TRUE;
        }
    }
    k = _ControllerMachine_arena_alloc(m, c, outer->stack);
    if (k < 0) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    if (_ControllerMachine_run_action(m, &m->arena[k].ctx, _ControllerMachine_plain_after[owner]) != 0) {
        m->arena_top = mark;
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    os = _ControllerMachine_stack_of(&m->arena[k].ctx, outer->stack);
    os.frames[*os.size - 1].mode = CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
    r = _ControllerMachine_owner_can_continue(m, &m->arena[k].ctx, outer->stack, outer->parent);
    m->arena_top = mark;
    return r;
}

static int _ControllerMachine_on_search_path(_ControllerMachinePriv *m, int node, int hashed, int stack, const _ControllerMachineCtx *trail0)
{
    int p;
    PYFCSTM_GENERATED_UINT64 h = hashed ? _ControllerMachine_node_hash(m, node) : 0;
    for (p = m->arena[node].parent; p >= 0; p = m->arena[p].parent) {
        if ((!hashed || _ControllerMachine_node_hash(m, p) == h) && _ControllerMachine_signature_equal(&m->arena[p].ctx, &m->arena[node].ctx, stack)) {
            return 1;
        }
    }
    return trail0 != NULL && _ControllerMachine_signature_equal(trail0, &m->arena[node].ctx, stack);
}

static int _ControllerMachine_push_work(_ControllerMachinePriv *m, int k)
{
    if (m->work_size >= CONTROLLER_MACHINE_ARENA_CAPACITY) {
        _ControllerMachine_set_error(
            _ControllerMachine_pub(m),
            "Speculative search exceeded the capacity safety limit (%d work items); "
            "define CONTROLLER_MACHINE_ARENA_CAPACITY to a larger value to allow a longer search.",
            (int)CONTROLLER_MACHINE_ARENA_CAPACITY);
        m->error_kind = CONTROLLER_MACHINE_K_E_CAPACITY;
        return -1;
    }
    m->work[m->work_size++] = k;
    return 0;
}

/* _search_stable_continuation */
static int _ControllerMachine_search(_ControllerMachinePriv *m, const _ControllerMachineCtx *start, int stack, const _ControllerMachineOuter *outer, const _ControllerMachineCtx *trail0)
{
    int mark = m->arena_top, wmark = m->work_size, root, loop = 0, result = CONTROLLER_MACHINE_K_B_FALSE;
    long steps = 0;
    root = _ControllerMachine_arena_alloc(m, start, stack);
    if (root < 0) {
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    if (_ControllerMachine_push_work(m, root) != 0) {
        result = CONTROLLER_MACHINE_K_B_ERR;
        goto out;
    }
    while (m->work_size > wmark) {
        int k = m->work[--m->work_size], j, i, count, index, s, mode;
        int hashed;
        const int *ids;
        _ControllerMachineCtx *cur;
        _ControllerMachineStack st;
        if (m->arena[k].ended) {
            result = CONTROLLER_MACHINE_K_B_TRUE;
            goto out;
        }
        if (_ControllerMachine_check_depth(m, &m->arena[k].ctx, stack) != 0) {
            result = CONTROLLER_MACHINE_K_B_ERR;
            goto out;
        }
        hashed = m->arena_top - mark > CONTROLLER_MACHINE_K_SMALL_SET;
        if (_ControllerMachine_on_search_path(m, k, hashed, stack, trail0)) {
            loop = 1;
            continue;
        }
        for (j = mark; j < m->arena_top; ++j) {
            if (m->arena[j].visited && (!hashed || _ControllerMachine_node_hash(m, j) == _ControllerMachine_node_hash(m, k))
                && _ControllerMachine_signature_equal(&m->arena[j].ctx, &m->arena[k].ctx, stack)) {
                break;
            }
        }
        if (j < m->arena_top) {
            continue;
        }
        m->arena[k].visited = 1;
        if (steps >= CONTROLLER_MACHINE_K_STEP_LIMIT) {
            _ControllerMachine_fail(
                m,
                CONTROLLER_MACHINE_K_E_STEP,
                "Speculative DFS exceeded the step safety limit (1000) without reaching a stoppable state or pruning; "
                "the state machine likely contains an invalid unbounded pseudo-state or transition chain.");
            result = CONTROLLER_MACHINE_K_B_ERR;
            goto out;
        }
        ++steps;
        cur = &m->arena[k].ctx;
        st = _ControllerMachine_stack_of(cur, stack);
        if (*st.size == 0) {
            int r = _ControllerMachine_continuation_viable(m, cur, outer);
            if (r == CONTROLLER_MACHINE_K_B_ERR) {
                result = CONTROLLER_MACHINE_K_B_ERR;
                goto out;
            }
            if (r == CONTROLLER_MACHINE_K_B_LOOP) {
                loop = 1;
                continue;
            }
            if (r == CONTROLLER_MACHINE_K_B_TRUE) {
                result = CONTROLLER_MACHINE_K_B_TRUE;
                goto out;
            }
            continue;
        }
        index = *st.size - 1;
        s = st.frames[index].state;
        mode = st.frames[index].mode;
        if (_ControllerMachine_states[s].kind == 2 && mode == CONTROLLER_MACHINE_K_INIT_WAIT) {
            int ck = _ControllerMachine_arena_alloc(m, cur, stack), r;
            if (ck < 0) {
                result = CONTROLLER_MACHINE_K_B_ERR;
                goto out;
            }
            m->arena[ck].parent = k;
            r = _ControllerMachine_init_group(m, &m->arena[ck].ctx, stack, outer);
            if (r == CONTROLLER_MACHINE_K_B_ERR) {
                result = CONTROLLER_MACHINE_K_B_ERR;
                goto out;
            }
            if (r == CONTROLLER_MACHINE_K_B_TRUE) {
                if (_ControllerMachine_push_work(m, ck) != 0) {
                    result = CONTROLLER_MACHINE_K_B_ERR;
                    goto out;
                }
            } else {
                m->arena_top = ck;
                if (r == CONTROLLER_MACHINE_K_B_LOOP) {
                    loop = 1;
                }
            }
            continue;
        }
        if (_ControllerMachine_states[s].kind == 2 && (mode == CONTROLLER_MACHINE_K_ACTIVE || mode == CONTROLLER_MACHINE_K_AFTER_ENTRY)) {
            result = CONTROLLER_MACHINE_K_B_TRUE;
            goto out;
        }
        if (_ControllerMachine_states[s].kind == 0 && mode == CONTROLLER_MACHINE_K_AFTER_ENTRY) {
            int ck;
            if (_ControllerMachine_is_stoppable(s)) {
                result = CONTROLLER_MACHINE_K_B_TRUE;
                goto out;
            }
            ck = _ControllerMachine_arena_alloc(m, cur, stack);
            if (ck < 0) {
                result = CONTROLLER_MACHINE_K_B_ERR;
                goto out;
            }
            m->arena[ck].parent = k;
            _ControllerMachine_stack_of(&m->arena[ck].ctx, stack).frames[index].mode = CONTROLLER_MACHINE_K_ACTIVE;
            if (_ControllerMachine_push_work(m, ck) != 0) {
                result = CONTROLLER_MACHINE_K_B_ERR;
                goto out;
            }
            continue;
        }
        {
            int initial = _ControllerMachine_states[s].kind != 0 && mode == CONTROLLER_MACHINE_K_INIT_WAIT;
            _ControllerMachine_candidates(cur, stack, initial, &ids, &count);
            for (i = count - 1; i >= 0; --i) {
                int r, ck, e;
                r = _ControllerMachine_check_candidate(m, cur, stack, ids[i], CONTROLLER_MACHINE_K_V_NONE);
                if (r == CONTROLLER_MACHINE_K_B_ERR) {
                    result = CONTROLLER_MACHINE_K_B_ERR;
                    goto out;
                }
                if (r != CONTROLLER_MACHINE_K_B_TRUE) {
                    continue;
                }
                ck = _ControllerMachine_arena_alloc(m, cur, stack);
                if (ck < 0) {
                    result = CONTROLLER_MACHINE_K_B_ERR;
                    goto out;
                }
                m->arena[ck].parent = k;
                if (initial) {
                    e = _ControllerMachine_execute_initial(m, &m->arena[ck].ctx, stack, ids[i]);
                } else {
                    e = _ControllerMachine_execute_transition(m, &m->arena[ck].ctx, stack, ids[i]);
                }
                if (e < 0) {
                    result = CONTROLLER_MACHINE_K_B_ERR;
                    goto out;
                }
                m->arena[ck].ended = (unsigned char)(e == 1);
                if (_ControllerMachine_push_work(m, ck) != 0) {
                    result = CONTROLLER_MACHINE_K_B_ERR;
                    goto out;
                }
            }
        }
    }
    result = loop ? CONTROLLER_MACHINE_K_B_LOOP : CONTROLLER_MACHINE_K_B_FALSE;
out:
    m->arena_top = mark;
    m->work_size = wmark;
    return result;
}

/* _finish_group_advance */
static int _ControllerMachine_finish_group_advance(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, int entered)
{
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    _ControllerMachineFrame *f = &st.frames[*st.size - 1];
    int k, all = 1;
    for (k = 0; k < _ControllerMachine_states[f->state].region_count; ++k) {
        if (!_ControllerMachine_region_done(c, _ControllerMachine_states[f->state].regions[k])) {
            all = 0;
        }
    }
    if (all) {
        if (_ControllerMachine_run_action(m, c, _ControllerMachine_plain_after[f->state]) != 0) {
            return -1;
        }
        f->mode = CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
    } else {
        f->mode = entered ? CONTROLLER_MACHINE_K_AFTER_ENTRY : CONTROLLER_MACHINE_K_ACTIVE;
    }
    return 0;
}

/* _init_group: B_TRUE initialized, B_FALSE a region could not reach a stable position. */
static int _ControllerMachine_init_group(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, const _ControllerMachineOuter *outer)
{
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    int index = *st.size - 1, owner = st.frames[index].state, pending = st.frames[index].plain_before_pending;
    int i, result = CONTROLLER_MACHINE_K_B_TRUE;
    if (++m->init_depth > CONTROLLER_MACHINE_K_GROUP_DEPTH_LIMIT) {
        _ControllerMachine_fail(
            m,
            CONTROLLER_MACHINE_K_E_DEPTH,
            "Group initialization nested deeper than the structural safety limit (64) within one cycle; "
            "the state machine either enters more than 64 groups inside one another or one after another "
            "in the same cycle, or re-enters a group without bound.");
        --m->init_depth;
        return CONTROLLER_MACHINE_K_B_ERR;
    }
    for (i = 0; i < _ControllerMachine_states[owner].region_count; ++i) {
        int region = _ControllerMachine_states[owner].regions[i], outcome;
        _ControllerMachineRun run;
        _ControllerMachineOuter here;
        const _ControllerMachineOuter *saved = m->outer;
        c->regions[region].size = 0;
        c->regions[region].region_mode = CONTROLLER_MACHINE_K_INIT_WAIT;
        c->regions[region].plain_before_pending = (unsigned char)pending;
        run.base = m->arena_top;
        run.steps = 0;
        here.stack = stack;
        here.index = i;
        here.parent = outer;
        m->outer = &here;
        outcome = _ControllerMachine_advance_stack(m, c, region, &run);
        m->outer = saved;
        m->arena_top = run.base;
        if (outcome == CONTROLLER_MACHINE_K_O_ERR) {
            result = CONTROLLER_MACHINE_K_B_ERR;
            goto out;
        }
        if (outcome == CONTROLLER_MACHINE_K_O_LOOP) {
            result = CONTROLLER_MACHINE_K_B_LOOP;
            goto out;
        }
        if (outcome != CONTROLLER_MACHINE_K_O_STABLE && outcome != CONTROLLER_MACHINE_K_O_REGION_DONE) {
            result = CONTROLLER_MACHINE_K_B_FALSE;
            goto out;
        }
        if (_ControllerMachine_flush_after(m, c, 7 + region) != 0) {
            result = CONTROLLER_MACHINE_K_B_ERR;
            goto out;
        }
        pending = c->regions[region].plain_before_pending;
    }
    st.frames[index].plain_before_pending = 0;
    if (_ControllerMachine_finish_group_advance(m, c, stack, 1) != 0) {
        result = CONTROLLER_MACHINE_K_B_ERR;
    }
out:
    --m->init_depth;
    return result;
}

/* _advance_owner */
static int _ControllerMachine_advance_owner(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, _ControllerMachineRun *run)
{
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    int index = *st.size - 1, owner = st.frames[index].state, i;
    if (st.frames[index].mode == CONTROLLER_MACHINE_K_INIT_WAIT) {
        int r = _ControllerMachine_init_group(m, c, stack, m->outer);
        if (r == CONTROLLER_MACHINE_K_B_ERR) {
            return CONTROLLER_MACHINE_K_O_ERR;
        }
        if (r == CONTROLLER_MACHINE_K_B_LOOP) {
            return CONTROLLER_MACHINE_K_O_LOOP;
        }
        return r == CONTROLLER_MACHINE_K_B_TRUE ? CONTROLLER_MACHINE_K_O_CONTINUE : CONTROLLER_MACHINE_K_O_FAILED;
    }
    for (i = 0; i < _ControllerMachine_states[owner].region_count; ++i) {
        int region = _ControllerMachine_states[owner].regions[i], outcome;
        _ControllerMachineOuter here;
        const _ControllerMachineOuter *saved = m->outer;
        if (_ControllerMachine_region_done(c, region)) {
            continue;
        }
        if (_ControllerMachine_region_pending(c, region)) {
            c->regions[region].size = 0;
            c->regions[region].region_mode = CONTROLLER_MACHINE_K_INIT_WAIT;
            c->regions[region].plain_before_pending = 0;
        }
        here.stack = stack;
        here.index = i;
        here.parent = saved;
        m->outer = &here;
        outcome = _ControllerMachine_advance_stack(m, c, region, run);
        m->outer = saved;
        if (outcome == CONTROLLER_MACHINE_K_O_ERR || outcome == CONTROLLER_MACHINE_K_O_LOOP) {
            return outcome;
        }
        if (outcome != CONTROLLER_MACHINE_K_O_STABLE && outcome != CONTROLLER_MACHINE_K_O_REGION_DONE) {
            return CONTROLLER_MACHINE_K_O_FAILED;
        }
        if (_ControllerMachine_flush_after(m, c, 7 + region) != 0) {
            return CONTROLLER_MACHINE_K_O_ERR;
        }
    }
    if (_ControllerMachine_finish_group_advance(m, c, stack, 0) != 0) {
        return CONTROLLER_MACHINE_K_O_ERR;
    }
    return st.frames[index].mode == CONTROLLER_MACHINE_K_POST_CHILD_EXIT ? CONTROLLER_MACHINE_K_O_CONTINUE : CONTROLLER_MACHINE_K_O_STABLE;
}

/* The seen set of a _Run: 1 when this stack and these values were met before in this run. */
static int _ControllerMachine_run_seen(_ControllerMachinePriv *m, _ControllerMachineRun *run, const _ControllerMachineCtx *c, int stack)
{
    int hashed = m->arena_top - run->base > CONTROLLER_MACHINE_K_SMALL_SET;
    PYFCSTM_GENERATED_UINT64 h = hashed ? _ControllerMachine_signature_hash(c, stack) : 0;
    int j, k;
    for (j = run->base; j < m->arena_top; ++j) {
        if (m->arena[j].stack == stack && (!hashed || _ControllerMachine_node_hash(m, j) == h)
            && _ControllerMachine_signature_equal(&m->arena[j].ctx, c, stack)) {
            return 1;
        }
    }
    k = _ControllerMachine_arena_alloc(m, c, stack);
    if (k < 0) {
        return -1;
    }
    if (hashed) {
        m->arena[k].hash = h;
        m->arena[k].hashed = 1;
    }
    return 0;
}

static int _ControllerMachine_attempt_init(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack)
{
    int t = _ControllerMachine_select_valid(m, c, stack, 1);
    if (t == CONTROLLER_MACHINE_K_SEL_ERR) {
        return CONTROLLER_MACHINE_K_O_ERR;
    }
    if (t == CONTROLLER_MACHINE_K_SEL_LOOP) {
        return CONTROLLER_MACHINE_K_O_LOOP;
    }
    if (t == CONTROLLER_MACHINE_K_SEL_NONE) {
        return CONTROLLER_MACHINE_K_O_FAILED;
    }
    return _ControllerMachine_execute_initial(m, c, stack, t) != 0 ? CONTROLLER_MACHINE_K_O_ERR : CONTROLLER_MACHINE_K_O_CONTINUE;
}

static void _ControllerMachine_note_steps(_ControllerMachineRun *run)
{
    ++run->steps;
}

/* _advance_stack */
static int _ControllerMachine_advance_stack(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack, _ControllerMachineRun *run)
{
    for (;;) {
        _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
        int seen = _ControllerMachine_run_seen(m, run, c, stack), index, s, r, t;
        _ControllerMachineFrame *top;
        if (seen < 0) {
            return CONTROLLER_MACHINE_K_O_ERR;
        }
        if (seen) {
            return CONTROLLER_MACHINE_K_O_FAILED;
        }
        if (_ControllerMachine_check_depth(m, c, stack) != 0) {
            return CONTROLLER_MACHINE_K_O_ERR;
        }
        if (run->steps >= CONTROLLER_MACHINE_K_STEP_LIMIT) {
            _ControllerMachine_fail(
                m,
                CONTROLLER_MACHINE_K_E_STEP,
                "Speculative DFS exceeded the step safety limit (1000) without reaching a stoppable state or pruning; "
                "the state machine likely contains an invalid unbounded pseudo-state or transition chain.");
            return CONTROLLER_MACHINE_K_O_ERR;
        }
        if (*st.size == 0) {
            if (c->regions[stack].region_mode == CONTROLLER_MACHINE_K_POST_CHILD_EXIT) {
                return CONTROLLER_MACHINE_K_O_REGION_DONE;
            }
            r = _ControllerMachine_attempt_init(m, c, stack);
            _ControllerMachine_note_steps(run);
            if (r != CONTROLLER_MACHINE_K_O_CONTINUE) {
                return r;
            }
            continue;
        }
        index = *st.size - 1;
        top = &st.frames[index];
        s = top->state;
        if (_ControllerMachine_no_outgoing_pseudo(s)) {
            return CONTROLLER_MACHINE_K_O_FAILED;
        }
        if (_ControllerMachine_states[s].kind == 2 && top->mode == CONTROLLER_MACHINE_K_AFTER_ENTRY) {
            top->mode = CONTROLLER_MACHINE_K_ACTIVE;
            return CONTROLLER_MACHINE_K_O_STABLE;
        }
        if (_ControllerMachine_states[s].kind == 2 && top->mode != CONTROLLER_MACHINE_K_POST_CHILD_EXIT) {
            r = _ControllerMachine_advance_owner(m, c, stack, run);
            _ControllerMachine_note_steps(run);
            if (r == CONTROLLER_MACHINE_K_O_CONTINUE) {
                continue;
            }
            return r;
        }
        if (_ControllerMachine_states[s].kind == 0) {
            if (top->mode == CONTROLLER_MACHINE_K_AFTER_ENTRY) {
                top->mode = CONTROLLER_MACHINE_K_ACTIVE;
                if (_ControllerMachine_is_stoppable(s)) {
                    return CONTROLLER_MACHINE_K_O_STABLE;
                }
                _ControllerMachine_note_steps(run);
                continue;
            }
            t = _ControllerMachine_select_valid(m, c, stack, 0);
            if (t == CONTROLLER_MACHINE_K_SEL_ERR) {
                return CONTROLLER_MACHINE_K_O_ERR;
            }
            if (t == CONTROLLER_MACHINE_K_SEL_LOOP) {
                return CONTROLLER_MACHINE_K_O_LOOP;
            }
            if (t >= 0) {
                int e = _ControllerMachine_execute_transition(m, c, stack, t);
                if (e < 0) {
                    return CONTROLLER_MACHINE_K_O_ERR;
                }
                _ControllerMachine_note_steps(run);
                if (e == 1) {
                    return CONTROLLER_MACHINE_K_O_ENDED;
                }
                continue;
            }
            if (_ControllerMachine_run_leaf_during(m, c, s) != 0) {
                return CONTROLLER_MACHINE_K_O_ERR;
            }
            st.frames[index].mode = CONTROLLER_MACHINE_K_AFTER_ENTRY;
            _ControllerMachine_note_steps(run);
            continue;
        }
        if (top->mode == CONTROLLER_MACHINE_K_POST_CHILD_EXIT) {
            int e;
            t = _ControllerMachine_select_valid(m, c, stack, 0);
            if (t == CONTROLLER_MACHINE_K_SEL_ERR) {
                return CONTROLLER_MACHINE_K_O_ERR;
            }
            if (t == CONTROLLER_MACHINE_K_SEL_LOOP) {
                return CONTROLLER_MACHINE_K_O_LOOP;
            }
            if (t == CONTROLLER_MACHINE_K_SEL_NONE) {
                _ControllerMachine_fail(m, CONTROLLER_MACHINE_K_E_OTHER, "No continuation exists for a composite state whose child exited.");
                return CONTROLLER_MACHINE_K_O_ERR;
            }
            e = _ControllerMachine_execute_transition(m, c, stack, t);
            if (e < 0) {
                return CONTROLLER_MACHINE_K_O_ERR;
            }
            _ControllerMachine_note_steps(run);
            if (e == 1) {
                return CONTROLLER_MACHINE_K_O_ENDED;
            }
            continue;
        }
        r = _ControllerMachine_attempt_init(m, c, stack);
        _ControllerMachine_note_steps(run);
        if (r != CONTROLLER_MACHINE_K_O_CONTINUE) {
            return r;
        }
    }
}

/* _run_cycle_on_context, with _initialize_context on a cold start. */
static int _ControllerMachine_one_pass(_ControllerMachinePriv *m, int hooks)
{
    _ControllerMachineRun run;
    int r;
    m->arena_top = 0;
    m->work_size = 0;
    m->trail_size = 0;
    m->init_depth = 0;
    m->outer = NULL;
    m->speculation = 0;
    m->event_count = 0;
    m->coverage[0] = m->coverage[1] = 0;
    m->hooks_live = hooks;
    memset(m->ctx.before_done, 0, sizeof(m->ctx.before_done));
    memset(m->ctx.after_pending, 0, sizeof(m->ctx.after_pending));
    if (!m->started) {
        m->ctx.main.size = 0;
        if (_ControllerMachine_enter_state(m, &m->ctx, -1, 0) != 0) {
            return CONTROLLER_MACHINE_K_O_ERR;
        }
    }
    run.base = 0;
    run.steps = 0;
    r = _ControllerMachine_advance_stack(m, &m->ctx, -1, &run);
    m->arena_top = 0;
    if (r == CONTROLLER_MACHINE_K_O_STABLE) {
        if (_ControllerMachine_flush_after(m, &m->ctx, -1) != 0) {
            return CONTROLLER_MACHINE_K_O_ERR;
        }
        return CONTROLLER_MACHINE_K_O_STABLE;
    }
    if (r == CONTROLLER_MACHINE_K_O_ENDED) {
        m->ctx.ended = 1;
        m->ctx.main.size = 0;
        return CONTROLLER_MACHINE_K_O_ENDED;
    }
    return r;
}

/*
 * One cycle: a silent pass decides the whole cycle; if the model has abstract
 * actions and the cycle is accepted, the cycle runs again from the same start
 * with the hooks live. Returns 1 for success (a Delta cycle is a success that
 * keeps the position), 0 for failure with the error recorded.
 */
static int _ControllerMachine_run_cycle(_ControllerMachinePriv *m)
{
    int r;
    m->snapshot = m->ctx;
    m->delta = 0;
    r = _ControllerMachine_one_pass(m, 0);
    if (r == CONTROLLER_MACHINE_K_O_ERR || r == CONTROLLER_MACHINE_K_O_LOOP || r == CONTROLLER_MACHINE_K_O_FAILED) {
        m->ctx = m->snapshot;
        m->event_count = 0;
        if (r == CONTROLLER_MACHINE_K_O_ERR) {
            return 0;
        }
        if (r == CONTROLLER_MACHINE_K_O_LOOP) {
            _ControllerMachine_fail(
                m,
                CONTROLLER_MACHINE_K_E_LOOP,
                "Cannot reach a stoppable state in the same cycle; suspected loop. "
                "Add an exit to a stoppable leaf, a terminating guard, or separate the events driving exit and re-entry.");
            return 0;
        }
        m->delta = 1;
        return 1;
    }
#if 0
    m->ctx = m->snapshot;
    r = _ControllerMachine_one_pass(m, 1);
    m->hooks_live = 0;
    if (r != CONTROLLER_MACHINE_K_O_STABLE && r != CONTROLLER_MACHINE_K_O_ENDED) {
        m->ctx = m->snapshot;
        m->event_count = 0;
        _ControllerMachine_fail(m, CONTROLLER_MACHINE_K_E_OTHER, "The executing pass of a cycle diverged from the deciding pass.");
        return 0;
    }
#endif
    m->started = 1;
    return 1;
}

int read_committed_events(ControllerMachine *machine, int *out) {
    _ControllerMachinePriv *m = _ControllerMachine_priv(machine);
    int i, n = m->event_count;
    for (i = 0; i < n; i++)
        out[i] = m->event_log[i];
    m->event_count = 0;
    return n;
}

static void collect_committed(ControllerMachine *machine, uint64_t *covered) {
    _ControllerMachinePriv *m = _ControllerMachine_priv(machine);
    covered[0] |= m->coverage[0];
    covered[1] |= m->coverage[1];
}

/* Deepest state common to everything an aspect of `scope` wraps (_wrapped_state_path). */
static PYFCSTM_GENERATED_UNUSED int _ControllerMachine_wrapped_scope(_ControllerMachinePriv *m, int scope)
{
    _ControllerMachineStack st;
    int index = -1, i;
    if (scope >= 7) {
        st = _ControllerMachine_stack_of(&m->ctx, scope - 7);
    } else {
        st = _ControllerMachine_stack_of(&m->ctx, _ControllerMachine_enclosing_region[scope]);
        for (i = 0; i < *st.size; ++i) {
            if (st.frames[i].state == scope) {
                index = i;
            }
        }
        if (index < 0) {
            return scope;
        }
    }
    for (;;) {
        if (index >= 0 && _ControllerMachine_states[st.frames[index].state].kind == 2) {
            int owner = st.frames[index].state;
            if (_ControllerMachine_states[owner].region_count != 1) {
                break;
            }
            st = _ControllerMachine_stack_of(&m->ctx, _ControllerMachine_states[owner].regions[0]);
            index = -1;
        }
        if (index + 1 < *st.size) {
            ++index;
        } else {
            break;
        }
    }
    return index >= 0 ? st.frames[index].state : _ControllerMachine_regions_info[st.stack].owner;
}

static PYFCSTM_GENERATED_UNUSED int _ControllerMachine_hook(
    _ControllerMachinePriv *m,
    int hook_id,
    int action_id,
    int stage_id,
    int target_id,
    int ref_id,
    int state,
    int aspect_scope)
{
    ControllerMachineExecutionContext ctx;
    ControllerMachineVars *saved;
    int where;
    if (!m->hooks_live || m->speculation > 0 || m->hooks == NULL) {
        return CONTROLLER_MACHINE_SUCCESS;
    }
    where = aspect_scope >= 0 ? _ControllerMachine_wrapped_scope(m, aspect_scope) : state;
    saved = m->active_vars;
    m->active_vars = &m->ctx.vars;
    ctx.state_id = (ControllerMachineStateId)where;
    ctx.vars = &m->ctx.vars;
    ctx.action_id = (ControllerMachineActionId)action_id;
    ctx.action_stage_id = (ControllerMachineStageId)stage_id;
    ctx.active_leaf_state_id = (ControllerMachineStateId)where;
    ctx.call_stage_id = (ControllerMachineStageId)stage_id;
    ctx.abstract_target_id = (ControllerMachineActionId)target_id;
    ctx.named_ref_id = (ControllerMachineActionId)ref_id;
    (void)ctx;
    switch (hook_id) {

    default:
        break;
    }
    m->active_vars = saved;
    return CONTROLLER_MACHINE_SUCCESS;
}

/* ---- the configuration value of a running machine ---- */

static void _ControllerMachine_collect_branch(const _ControllerMachineCtx *c, int stack, ControllerMachineConfiguration *out)
{
    const _ControllerMachineFrame *frames = stack < 0 ? c->main.frames : c->regions[stack].frames;
    int size = stack < 0 ? c->main.size : c->regions[stack].size;
    int state, k;
    if (size == 0) {
        return;
    }
    state = frames[size - 1].state;
    if (stack < 0) {
        out->at = (ControllerMachineStateId)state;
    } else {
        out->regions[stack] = (ControllerMachineStateId)state;
    }
    if (_ControllerMachine_states[state].kind == 2) {
        for (k = 0; k < _ControllerMachine_states[state].region_count; ++k) {
            int region = _ControllerMachine_states[state].regions[k];
            if (_ControllerMachine_region_done(c, region)) {
                out->regions[region] = CONTROLLER_MACHINE_REGION_SLOT_DONE;
            } else if (!_ControllerMachine_region_pending(c, region)) {
                _ControllerMachine_collect_branch(c, region, out);
            }
        }
    }
}

/* Fill `out` from a context; 0 when the machine has ended and has no position. */
static int _ControllerMachine_ctx_to_configuration(const _ControllerMachineCtx *c, ControllerMachineConfiguration *out)
{
    memset(out, 0, sizeof(*out));
    if (c->main.size == 0) {
        return 0;
    }
    _ControllerMachine_collect_branch(c, -1, out);
    return 1;
}

static void _ControllerMachine_place_chain(_ControllerMachineFrame *frames, int *size, int state)
{
    int chain[7 + 1], n = 0, i;
    while (state >= 0 && state < 7) {
        chain[n++] = state;
        state = _ControllerMachine_scope_parent[state];
    }
    for (i = n - 1; i >= 0; --i) {
        frames[*size].state = (short)chain[i];
        frames[*size].mode = CONTROLLER_MACHINE_K_ACTIVE;
        frames[*size].plain_before_pending = 0;
        ++*size;
    }
}

/* The context of a machine that has not run: the root waits for its entry. */
static void _ControllerMachine_reset_ctx(_ControllerMachineCtx *c)
{
    int r;
    c->main.size = 1;
    c->main.frames[0].state = (short)0;
    c->main.frames[0].mode = CONTROLLER_MACHINE_K_INIT_WAIT;
    c->main.frames[0].plain_before_pending = 0;
    for (r = 0; r < 2; ++r) {
        c->regions[r].size = 0;
        c->regions[r].region_mode = CONTROLLER_MACHINE_K_RM_NONE;
        c->regions[r].plain_before_pending = 0;
    }
    c->ended = 0;
    memset(c->before_done, 0, sizeof(c->before_done));
    memset(c->after_pending, 0, sizeof(c->after_pending));
}

static int _ControllerMachine_set_top_modes(_ControllerMachinePriv *m, _ControllerMachineCtx *c, int stack)
{
    _ControllerMachineStack st = _ControllerMachine_stack_of(c, stack);
    int state, k, done = 0, pending = 0;
    if (*st.size == 0) {
        return 0;
    }
    state = st.frames[*st.size - 1].state;
    if (_ControllerMachine_states[state].kind == 1) {
        st.frames[*st.size - 1].mode = CONTROLLER_MACHINE_K_INIT_WAIT;
    } else if (_ControllerMachine_states[state].kind == 2) {
        for (k = 0; k < _ControllerMachine_states[state].region_count; ++k) {
            int region = _ControllerMachine_states[state].regions[k];
            if (_ControllerMachine_region_done(c, region)) {
                ++done;
            } else if (_ControllerMachine_region_pending(c, region)) {
                ++pending;
            }
        }
        if (done == _ControllerMachine_states[state].region_count) {
            _ControllerMachine_set_error(
                _ControllerMachine_pub(m),
                "All regions are Done at '%s'; a finished owner cannot be hot-started.",
                _ControllerMachine_state_paths[state]);
            return -1;
        }
        st.frames[*st.size - 1].mode =
            pending == _ControllerMachine_states[state].region_count ? CONTROLLER_MACHINE_K_INIT_WAIT : CONTROLLER_MACHINE_K_ACTIVE;
    }
    return 0;
}

/*
 * Put a configuration in place without running any action: the frames of every
 * written branch are active, a plain composite or an owner whose regions all
 * wait is waiting for its initial transition, and a done region stays done.
 */
static int _ControllerMachine_configuration_to_ctx(_ControllerMachinePriv *m, const ControllerMachineConfiguration *configuration, _ControllerMachineCtx *c)
{
    ControllerMachineConfigurationError error;
    int region;
    if (!ControllerMachine_configuration_validate(configuration, &error)) {
        if (error.message[0] != '\0') {
            _ControllerMachine_set_error(_ControllerMachine_pub(m), "Invalid configuration: %s", error.message);
        } else {
            _ControllerMachine_set_error(_ControllerMachine_pub(m), "Invalid configuration (kind %d).", error.kind);
        }
        return -1;
    }
    _ControllerMachine_reset_ctx(c);
    c->main.size = 0;
    _ControllerMachine_place_chain(c->main.frames, &c->main.size, configuration->at);
    if (c->main.size > CONTROLLER_MACHINE_K_DEPTH_LIMIT) {
        _ControllerMachine_set_error(
            _ControllerMachine_pub(m),
            "Hot start target exceeds the structural stack-depth safety limit (64) before execution; "
            "choose a shallower target state or simplify the state hierarchy.");
        return -1;
    }
    for (region = 0; region < 2; ++region) {
        if (configuration->regions[region] == CONTROLLER_MACHINE_REGION_SLOT_DONE) {
            c->regions[region].region_mode = CONTROLLER_MACHINE_K_POST_CHILD_EXIT;
        } else if (configuration->regions[region] != CONTROLLER_MACHINE_REGION_SLOT_PENDING) {
            c->regions[region].region_mode = CONTROLLER_MACHINE_K_ACTIVE;
            _ControllerMachine_place_chain(c->regions[region].frames, &c->regions[region].size, configuration->regions[region]);
        }
    }
    if (_ControllerMachine_set_top_modes(m, c, -1) != 0) {
        return -1;
    }
    for (region = 0; region < 2; ++region) {
        if (_ControllerMachine_set_top_modes(m, c, region) != 0) {
            return -1;
        }
    }
    return 0;
}

/* The configuration that holds one state and lets every other region wait. */
static void _ControllerMachine_configuration_of_state(int state, ControllerMachineConfiguration *out)
{
    memset(out, 0, sizeof(*out));
    for (;;) {
        int region = _ControllerMachine_enclosing_region[state];
        if (region < 0) {
            out->at = (ControllerMachineStateId)state;
            return;
        }
        out->regions[region] = (ControllerMachineStateId)state;
        state = _ControllerMachine_regions_info[region].owner;
    }
}


#if !defined(PYFCSTM_GENERATED_NO_HEAP)
ControllerMachine *ControllerMachine_create_uninitialized(void)
{
    return (ControllerMachine *)calloc(1u, sizeof(ControllerMachine));
}

ControllerMachine *ControllerMachine_create(void)
{
    ControllerMachine *machine = ControllerMachine_create_uninitialized();
    if (machine == NULL) {
        return NULL;
    }
    ControllerMachine_init(machine);
    return machine;
}

void ControllerMachine_destroy(ControllerMachine *machine)
{
    free(machine);
}
#endif

int ControllerMachine_init(ControllerMachine *machine)
{
    return ControllerMachine_init_with_options(machine, NULL);
}

int ControllerMachine_init_with_options(
    ControllerMachine *machine,
    const ControllerMachineInitOptions *options)
{
    _ControllerMachinePriv *p;
    if (machine == NULL) {
        return CONTROLLER_MACHINE_FAILURE;
    }

    memset(machine, 0, sizeof(*machine));
    p = _ControllerMachine_priv(machine);
    if (_ControllerMachine_reset_parameters(machine, &p->parameters, options) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    if (_ControllerMachine_reset_vars(machine, &p->ctx.vars, options) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }


    _ControllerMachine_reset_ctx(&p->ctx);
    p->started = 0;
    p->initialized = 1;
    p->delta = 0;
    p->active_vars = NULL;
    _ControllerMachine_clear_error(machine);
    return CONTROLLER_MACHINE_SUCCESS;
}

int ControllerMachine_hot_start(
    ControllerMachine *machine,
    ControllerMachineStateId initial_state_id,
    const ControllerMachineVars *initial_vars)
{
    return ControllerMachine_hot_start_with_parameters(machine, initial_state_id, initial_vars, NULL);
}

int ControllerMachine_hot_start_with_parameters(
    ControllerMachine *machine,
    ControllerMachineStateId initial_state_id,
    const ControllerMachineVars *initial_vars,
    const ControllerMachineParameters *parameters)
{
    ControllerMachineConfiguration configuration;
    if (machine == NULL || initial_vars == NULL) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    if (!_ControllerMachine_state_id_is_valid((int)initial_state_id)) {
        _ControllerMachine_set_error(machine, "Invalid state id: %d", (int)initial_state_id);
        return CONTROLLER_MACHINE_FAILURE;
    }
    _ControllerMachine_configuration_of_state((int)initial_state_id, &configuration);
    return ControllerMachine_hot_start_at_with_parameters(machine, &configuration, initial_vars, parameters);
}

int ControllerMachine_hot_start_at(
    ControllerMachine *machine,
    const ControllerMachineConfiguration *configuration,
    const ControllerMachineVars *initial_vars)
{
    return ControllerMachine_hot_start_at_with_parameters(machine, configuration, initial_vars, NULL);
}

int ControllerMachine_hot_start_at_with_parameters(
    ControllerMachine *machine,
    const ControllerMachineConfiguration *configuration,
    const ControllerMachineVars *initial_vars,
    const ControllerMachineParameters *parameters)
{
    _ControllerMachinePriv *p;
    _ControllerMachineCtx context;

    if (machine == NULL || configuration == NULL || initial_vars == NULL) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    p = _ControllerMachine_priv(machine);

    (void)parameters;

    memset(&context, 0, sizeof(context));
    context.vars = *initial_vars;
    if (_ControllerMachine_configuration_to_ctx(p, configuration, &context) != 0) {
        return CONTROLLER_MACHINE_FAILURE;
    }

    p->ctx = context;
    memset(&p->last_inputs, 0, sizeof(p->last_inputs));
    p->has_last_inputs = 0;
    p->active_inputs = NULL;
    p->started = 1;
    p->initialized = 1;
    p->delta = 0;
    p->active_vars = NULL;
    _ControllerMachine_clear_error(machine);
    return CONTROLLER_MACHINE_SUCCESS;
}

int ControllerMachine_get_configuration(
    const ControllerMachine *machine,
    ControllerMachineConfiguration *configuration)
{
    if (machine == NULL || configuration == NULL) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    return _ControllerMachine_ctx_to_configuration(&_ControllerMachine_priv_const(machine)->ctx, configuration) ? CONTROLLER_MACHINE_SUCCESS : CONTROLLER_MACHINE_FAILURE;
}

void ControllerMachine_set_hooks(
    ControllerMachine *machine,
    const ControllerMachineHooks *hooks,
    void *user_data)
{
    _ControllerMachinePriv *p;
    if (machine == NULL) {
        return;
    }
    p = _ControllerMachine_priv(machine);
    p->hooks = hooks;
    p->hook_user_data = user_data;
}



ControllerMachineInt ControllerMachine_get_input_fault(const ControllerMachine *machine)
{
    return _ControllerMachine_priv_const(machine)->active_inputs->fault;
}
ControllerMachineInt ControllerMachine_get_input_requested(const ControllerMachine *machine)
{
    return _ControllerMachine_priv_const(machine)->active_inputs->requested;
}

void ControllerMachine_set_input_provider(
    ControllerMachine *machine,
    const ControllerMachineInputProvider *provider,
    void *user_data)
{
    _ControllerMachinePriv *p;
    if (machine == NULL) {
        return;
    }
    p = _ControllerMachine_priv(machine);
    if (provider != NULL) {
        p->input_provider = *provider;
    } else {
        memset(&p->input_provider, 0, sizeof(p->input_provider));
    }
    p->input_user_data = user_data;
}

const ControllerMachineInputs *ControllerMachine_last_inputs(
    const ControllerMachine *machine)
{
    return machine != NULL && _ControllerMachine_priv_const(machine)->has_last_inputs ? &_ControllerMachine_priv_const(machine)->last_inputs : NULL;
}

int ControllerMachine_cycle(
    ControllerMachine *machine,
    const ControllerMachineEventId *event_ids,
    size_t event_count)
{
    return ControllerMachine_cycle_with_inputs(machine, event_ids, event_count, NULL);
}

int ControllerMachine_cycle_with_inputs(
    ControllerMachine *machine,
    const ControllerMachineEventId *event_ids,
    size_t event_count,
    const ControllerMachineInputs *inputs)
{
    _ControllerMachinePriv *p;
    ControllerMachineInputs sampled;
    int success;
    if (machine == NULL) {
        return CONTROLLER_MACHINE_FAILURE;
    }
    p = _ControllerMachine_priv(machine);
    p->delta = 0;
    if (!p->initialized) {
        _ControllerMachine_set_error(machine, "Machine is not initialized; call ControllerMachine_init(...) or ControllerMachine_hot_start(...) before cycle().");
        return CONTROLLER_MACHINE_FAILURE;
    }

    _ControllerMachine_clear_error(machine);
    if (p->ctx.ended) {
        return CONTROLLER_MACHINE_SUCCESS;
    }

    if (_ControllerMachine_normalize_events(machine, event_ids, event_count, &p->events) != CONTROLLER_MACHINE_SUCCESS) {
        return CONTROLLER_MACHINE_FAILURE;
    }

    memset(&sampled, 0, sizeof(sampled));
    if (inputs != NULL) {
        sampled = *inputs;
    } else {
        if (p->input_provider.read_fault == NULL) {
            _ControllerMachine_set_error(machine, "Missing input provider for fault");
            return CONTROLLER_MACHINE_FAILURE;
        }
        if (p->input_provider.read_fault(p->input_user_data, &sampled.fault) != CONTROLLER_MACHINE_SUCCESS) {
            _ControllerMachine_set_error(machine, "Input provider failed for fault");
            return CONTROLLER_MACHINE_FAILURE;
        }
        if (p->input_provider.read_requested == NULL) {
            _ControllerMachine_set_error(machine, "Missing input provider for requested");
            return CONTROLLER_MACHINE_FAILURE;
        }
        if (p->input_provider.read_requested(p->input_user_data, &sampled.requested) != CONTROLLER_MACHINE_SUCCESS) {
            _ControllerMachine_set_error(machine, "Input provider failed for requested");
            return CONTROLLER_MACHINE_FAILURE;
        }
    }
    p->active_inputs = &sampled;
    success = _ControllerMachine_run_cycle(p);
    p->active_inputs = NULL;
    if (success) {
        p->last_inputs = sampled;
        p->has_last_inputs = 1;
        _ControllerMachine_clear_error(machine);
    }
    return success ? CONTROLLER_MACHINE_SUCCESS : CONTROLLER_MACHINE_FAILURE;
}

const ControllerMachineVars *ControllerMachine_vars(
    const ControllerMachine *machine)
{
    return _ControllerMachine_active_vars_const(machine);
}

int ControllerMachine_is_ended(const ControllerMachine *machine)
{
    return machine != NULL ? _ControllerMachine_priv_const(machine)->ctx.ended : 1;
}

int ControllerMachine_last_cycle_was_delta(const ControllerMachine *machine)
{
    return machine != NULL ? _ControllerMachine_priv_const(machine)->delta : 0;
}

const char *ControllerMachine_last_error(const ControllerMachine *machine)
{
    if (machine == NULL) {
        return "machine is NULL";
    }
    return _ControllerMachine_priv_const(machine)->last_error;
}

const char *ControllerMachine_dsl_source(void)
{
    return _ControllerMachine_dsl_source;
}
