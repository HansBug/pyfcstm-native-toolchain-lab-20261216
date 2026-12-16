/*
 * Generated C99 state machine runtime for Controller.
 *
 * This public integration header is emitted by the built-in `c` template and
 * pairs with `machine.c`. Do not edit generated source directly; change the
 * FCSTM DSL/model and regenerate this file instead. The generated runtime is
 * self-contained and does not depend on pyfcstm or third-party runtime
 * packages.
 */

#ifndef PYFCSTM_GENERATED_CONTROLLER_MACHINE_H
#define PYFCSTM_GENERATED_CONTROLLER_MACHINE_H

#include <stddef.h>

#if defined(_WIN32) && defined(CONTROLLER_MACHINE_BUILD_SHARED)
#define CONTROLLER_MACHINE_API __declspec(dllexport)
#elif defined(_WIN32) && defined(CONTROLLER_MACHINE_USE_SHARED)
#define CONTROLLER_MACHINE_API __declspec(dllimport)
#else
#define CONTROLLER_MACHINE_API
#endif


#ifndef PYFCSTM_GENERATED_INT64_DEFINED
#define PYFCSTM_GENERATED_INT64_DEFINED 1
#if defined(_MSC_VER) && !defined(__clang__)
typedef __int64 PYFCSTM_GENERATED_INT64;
#elif defined(__cplusplus) && (__cplusplus < 201103L)
#if defined(__SIZEOF_LONG__) && (__SIZEOF_LONG__ >= 8)
typedef long PYFCSTM_GENERATED_INT64;
#elif defined(__GNUC__)
typedef long long PYFCSTM_GENERATED_INT64;
#else
typedef long PYFCSTM_GENERATED_INT64;
#endif
#elif defined(__GNUC__) || defined(__clang__)
typedef __INT64_TYPE__ PYFCSTM_GENERATED_INT64;
#else
typedef long long PYFCSTM_GENERATED_INT64;
#endif
#endif

/*
 * Unsigned companion of `PYFCSTM_GENERATED_INT64`, mirroring the same branches.
 *
 * Generated integer exponentiation accumulates products in this type so that a
 * wrap is an implementation-defined conversion rather than signed-overflow
 * undefined behaviour. The C++98 branches avoid `long long` because
 * `-std=c++98 -pedantic-errors` rejects it.
 */
#ifndef PYFCSTM_GENERATED_UINT64_DEFINED
#define PYFCSTM_GENERATED_UINT64_DEFINED 1
#if defined(_MSC_VER) && !defined(__clang__)
typedef unsigned __int64 PYFCSTM_GENERATED_UINT64;
#elif defined(__cplusplus) && (__cplusplus < 201103L)
#if defined(__SIZEOF_LONG__) && (__SIZEOF_LONG__ >= 8)
typedef unsigned long PYFCSTM_GENERATED_UINT64;
#elif defined(__GNUC__)
typedef unsigned long long PYFCSTM_GENERATED_UINT64;
#else
typedef unsigned long PYFCSTM_GENERATED_UINT64;
#endif
#elif defined(__GNUC__) || defined(__clang__)
typedef __UINT64_TYPE__ PYFCSTM_GENERATED_UINT64;
#else
typedef unsigned long long PYFCSTM_GENERATED_UINT64;
#endif
#endif

/* Common runtime return codes. */
#define CONTROLLER_MACHINE_SUCCESS 1
#define CONTROLLER_MACHINE_FAILURE 0

/*
 * Bytes a machine reserves for its private state. The structure behind them
 * is not part of this header: read a machine only through the functions below.
 *
 * The size grows with two capacities: how many configurations one decision of
 * a cycle may examine, and how many checks may be nested. The defaults suit the
 * model. A cycle that exceeds one of them fails with a message naming the macro;
 * to raise it, define the macro to the same value in every translation unit that
 * includes this header (for example with a compiler flag), because the size of a
 * machine depends on it.
 */
#ifndef CONTROLLER_MACHINE_ARENA_CAPACITY
#define CONTROLLER_MACHINE_ARENA_CAPACITY 108
#endif
#ifndef CONTROLLER_MACHINE_TRAIL_CAPACITY
#define CONTROLLER_MACHINE_TRAIL_CAPACITY 52
#endif
#define CONTROLLER_MACHINE_STORAGE_BYTES (1232 + (CONTROLLER_MACHINE_ARENA_CAPACITY) * 108 + (CONTROLLER_MACHINE_TRAIL_CAPACITY) * 32)

typedef struct ControllerMachine ControllerMachine;
typedef struct ControllerMachineExecutionContext ControllerMachineExecutionContext;
typedef int ControllerMachineStateId;
typedef int ControllerMachineEventId;
typedef int ControllerMachineActionId;
typedef int ControllerMachineStageId;
typedef PYFCSTM_GENERATED_INT64 ControllerMachineInt;

/*
 * Persistent DSL variables.
 *
 * These fields correspond directly to the top-level `def ...` declarations in
 * the generated model. Generated C users read them through `..._vars(...)`.
 */
typedef struct ControllerMachineVars {

    ControllerMachineInt permit;
    ControllerMachineInt motor;
    ControllerMachineInt _forced_0;
} ControllerMachineVars;



typedef struct ControllerMachineParameters {
    int _unused_placeholder;
} ControllerMachineParameters;

typedef struct ControllerMachineInputs {
    ControllerMachineInt fault;
    ControllerMachineInt requested;
} ControllerMachineInputs;


typedef struct ControllerMachineVarsPresent {
    int permit;
    int motor;
    int _forced_0;
} ControllerMachineVarsPresent;

typedef struct ControllerMachineParametersPresent {
    int _unused_placeholder;
} ControllerMachineParametersPresent;

/* Zero-initialize options; a nonzero presence flag overrides that default. */
typedef struct ControllerMachineInitOptions {
    ControllerMachineVars vars;
    ControllerMachineVarsPresent vars_present;
    ControllerMachineParameters parameters;
    ControllerMachineParametersPresent parameters_present;
} ControllerMachineInitOptions;

/* Return SUCCESS after writing one value, FAILURE when acquisition fails. */
typedef struct ControllerMachineInputProvider {
    int (*read_fault)(void *user_data, ControllerMachineInt *value);
    int (*read_requested)(void *user_data, ControllerMachineInt *value);
} ControllerMachineInputProvider;

/* Public state/event id space used by `..._hot_start(...)` and `..._cycle(...)`. */
#define CONTROLLER_MACHINE_INVALID_STATE_ID ((ControllerMachineStateId) - 1)
#define CONTROLLER_MACHINE_INVALID_EVENT_ID ((ControllerMachineEventId) - 1)
#define CONTROLLER_MACHINE_INVALID_ACTION_ID ((ControllerMachineActionId) - 1)
#define CONTROLLER_MACHINE_INVALID_STAGE_ID ((ControllerMachineStageId) - 1)
#define CONTROLLER_MACHINE_STATE_COUNT 7
/* DSL state path: `Controller` */
#define CONTROLLER_MACHINE_STATE_p10_Controller ((ControllerMachineStateId)0)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER CONTROLLER_MACHINE_STATE_p10_Controller

#define CONTROLLER_MACHINE_STATE_CONTROLLER CONTROLLER_MACHINE_STATE_p10_Controller
/* DSL state path: `Controller.Idle` */
#define CONTROLLER_MACHINE_STATE_p10_Controller_p4_Idle ((ControllerMachineStateId)1)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER_P4_IDLE CONTROLLER_MACHINE_STATE_p10_Controller_p4_Idle

#define CONTROLLER_MACHINE_STATE_CONTROLLER_IDLE CONTROLLER_MACHINE_STATE_p10_Controller_p4_Idle
/* DSL state path: `Controller.Running` */
#define CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running ((ControllerMachineStateId)2)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER_P7_RUNNING CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running

#define CONTROLLER_MACHINE_STATE_CONTROLLER_RUNNING CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running
/* DSL state path: `Controller.Running.Safety.Watching` */
#define CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Safety_p8_Watching ((ControllerMachineStateId)3)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER_P7_RUNNING_P6_SAFETY_P8_WATCHING CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Safety_p8_Watching

#define CONTROLLER_MACHINE_STATE_CONTROLLER_RUNNING_SAFETY_WATCHING CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Safety_p8_Watching
/* DSL state path: `Controller.Running.Motion.Off` */
#define CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p3_Off ((ControllerMachineStateId)4)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER_P7_RUNNING_P6_MOTION_P3_OFF CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p3_Off

#define CONTROLLER_MACHINE_STATE_CONTROLLER_RUNNING_MOTION_OFF CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p3_Off
/* DSL state path: `Controller.Running.Motion.On` */
#define CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p2_On ((ControllerMachineStateId)5)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER_P7_RUNNING_P6_MOTION_P2_ON CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p2_On

#define CONTROLLER_MACHINE_STATE_CONTROLLER_RUNNING_MOTION_ON CONTROLLER_MACHINE_STATE_p10_Controller_p7_Running_p6_Motion_p2_On
/* DSL state path: `Controller.__forced_gate_0` */
#define CONTROLLER_MACHINE_STATE_p10_Controller_p15_z00005Fz00005Fforcedz00005Fgatez00005F0 ((ControllerMachineStateId)6)

#define CONTROLLER_MACHINE_STATE_P10_CONTROLLER_P15_Z00005FZ00005FFORCEDZ00005FGATEZ00005F0 CONTROLLER_MACHINE_STATE_p10_Controller_p15_z00005Fz00005Fforcedz00005Fgatez00005F0

#define CONTROLLER_MACHINE_STATE_CONTROLLER_FORCED_GATE_0 CONTROLLER_MACHINE_STATE_p10_Controller_p15_z00005Fz00005Fforcedz00005Fgatez00005F0
#define CONTROLLER_MACHINE_EVENT_COUNT 2
/* DSL event path: `Controller.Start` */
#define CONTROLLER_MACHINE_EVENT_p10_Controller_p5_Start ((ControllerMachineEventId)0)

#define CONTROLLER_MACHINE_EVENT_P10_CONTROLLER_P5_START CONTROLLER_MACHINE_EVENT_p10_Controller_p5_Start

#define CONTROLLER_MACHINE_EVENT_CONTROLLER_START CONTROLLER_MACHINE_EVENT_p10_Controller_p5_Start
/* DSL event path: `Controller.Stop` */
#define CONTROLLER_MACHINE_EVENT_p10_Controller_p4_Stop ((ControllerMachineEventId)1)

#define CONTROLLER_MACHINE_EVENT_P10_CONTROLLER_P4_STOP CONTROLLER_MACHINE_EVENT_p10_Controller_p4_Stop

#define CONTROLLER_MACHINE_EVENT_CONTROLLER_STOP CONTROLLER_MACHINE_EVENT_p10_Controller_p4_Stop
#define CONTROLLER_MACHINE_ACTION_COUNT 4
/* DSL action path: `Controller.Idle.<unnamed>` */
#define CONTROLLER_MACHINE_ACTION_p10_Controller_p4_Idle_p9_z00003Cunnamedz00003E ((ControllerMachineActionId)0)

#define CONTROLLER_MACHINE_ACTION_P10_CONTROLLER_P4_IDLE_P9_Z00003CUNNAMEDZ00003E CONTROLLER_MACHINE_ACTION_p10_Controller_p4_Idle_p9_z00003Cunnamedz00003E

#define CONTROLLER_MACHINE_ACTION_CONTROLLER_IDLE_UNNAMED CONTROLLER_MACHINE_ACTION_p10_Controller_p4_Idle_p9_z00003Cunnamedz00003E
/* DSL action path: `Controller.Running.Safety.Watching.<unnamed>` */
#define CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Safety_p8_Watching_p9_z00003Cunnamedz00003E ((ControllerMachineActionId)1)

#define CONTROLLER_MACHINE_ACTION_P10_CONTROLLER_P7_RUNNING_P6_SAFETY_P8_WATCHING_P9_Z00003CUNNAMEDZ00003E CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Safety_p8_Watching_p9_z00003Cunnamedz00003E

#define CONTROLLER_MACHINE_ACTION_CONTROLLER_RUNNING_SAFETY_WATCHING_UNNAMED CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Safety_p8_Watching_p9_z00003Cunnamedz00003E
/* DSL action path: `Controller.Running.Motion.Off.<unnamed>` */
#define CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Motion_p3_Off_p9_z00003Cunnamedz00003E ((ControllerMachineActionId)2)

#define CONTROLLER_MACHINE_ACTION_P10_CONTROLLER_P7_RUNNING_P6_MOTION_P3_OFF_P9_Z00003CUNNAMEDZ00003E CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Motion_p3_Off_p9_z00003Cunnamedz00003E

#define CONTROLLER_MACHINE_ACTION_CONTROLLER_RUNNING_MOTION_OFF_UNNAMED CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Motion_p3_Off_p9_z00003Cunnamedz00003E
/* DSL action path: `Controller.Running.Motion.On.<unnamed>` */
#define CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Motion_p2_On_p9_z00003Cunnamedz00003E ((ControllerMachineActionId)3)

#define CONTROLLER_MACHINE_ACTION_P10_CONTROLLER_P7_RUNNING_P6_MOTION_P2_ON_P9_Z00003CUNNAMEDZ00003E CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Motion_p2_On_p9_z00003Cunnamedz00003E

#define CONTROLLER_MACHINE_ACTION_CONTROLLER_RUNNING_MOTION_ON_UNNAMED CONTROLLER_MACHINE_ACTION_p10_Controller_p7_Running_p6_Motion_p2_On_p9_z00003Cunnamedz00003E
#define CONTROLLER_MACHINE_STAGE_COUNT 3
#define CONTROLLER_MACHINE_STAGE_ENTER ((ControllerMachineStageId)0)
#define CONTROLLER_MACHINE_STAGE_DURING ((ControllerMachineStageId)1)
#define CONTROLLER_MACHINE_STAGE_EXIT ((ControllerMachineStageId)2)


/*
 * Callback signature for generated abstract hooks.
 *
 * `ctx` identifies the owning DSL action and exposes a read-only variable
 * snapshot. Per fcstm design, hook implementations should not mutate persistent
 * machine variables.
 */
typedef void (*ControllerMachineHookFn)(
    ControllerMachine *machine,
    const ControllerMachineExecutionContext *ctx,
    void *user_data);

/*
 * Generated abstract hook table.
 *
 * Each field maps to one DSL `abstract` action after resolving any `ref`
 * indirections. Register only the callbacks you need and leave the rest as
 * `NULL`.
 */
typedef struct ControllerMachineHooks {

    int _unused_placeholder;
} ControllerMachineHooks;

#define CONTROLLERMACHINE_HOOKS_INIT { 0 }

/*
 * Read-only execution context passed into registered abstract hooks.
 *
 * Numeric ids identify the public call context state, resolved abstract
 * target, lifecycle callsite stage, active leaf, and optional named `ref`.
 * Compare these fields with generated `..._STATE_*`, `..._ACTION_*`, and
 * `..._STAGE_*` macros instead of string comparisons.
 */
struct ControllerMachineExecutionContext {
    ControllerMachineStateId state_id;
    const ControllerMachineVars *vars;
    ControllerMachineActionId action_id;
    ControllerMachineStageId action_stage_id;
    ControllerMachineStateId active_leaf_state_id;
    ControllerMachineStageId call_stage_id;
    ControllerMachineActionId abstract_target_id;
    ControllerMachineActionId named_ref_id;
};

/*
 * Generated machine instance.
 *
 * The members are deliberately unnamed: a machine is storage for the runtime,
 * not data to read or write. Declare one, pass its address to `..._init(...)`,
 * and use the functions below to read it. The storage is statically sized from
 * the model, so no heap is needed.
 */
struct ControllerMachine {
    union {
        double real;
        PYFCSTM_GENERATED_INT64 integer;
        void *pointer;
    } _align;
    unsigned char _private[CONTROLLER_MACHINE_STORAGE_BYTES];
};

/* The position of the machine, as a value; see the functions at the end of this section. */
/*
 * Configuration: where the machine is, as a value.
 *
 * `at` is the deepest active state outside every region. `regions[r]` belongs
 * to region `r` (see the `CONTROLLER_MACHINE_REGION_*` ids): the deepest active state
 * of that region's branch, `CONTROLLER_MACHINE_REGION_SLOT_DONE` once the region has
 * completed, or `CONTROLLER_MACHINE_REGION_SLOT_PENDING` while it waits for its
 * initial transition. The slot of a region whose owner is not active is always
 * `CONTROLLER_MACHINE_REGION_SLOT_PENDING`, so a valid configuration has exactly one
 * representation and two configurations compare with `memcmp`. A zeroed
 * configuration is the root state before its own initialization.
 *
 * Configurations are plain values: copy them freely. Queries expect a
 * configuration that `ControllerMachine_configuration_validate` accepts; on any other
 * value they return without reading outside the generated tables, but the
 * answer has no meaning.
 *
 * The text form is the pyfcstm simulator's, for example
 * `Root.Run{Motion: Move, Guard: [done]}`. Define
 * `PYFCSTM_GENERATED_NO_CONFIGURATION_TEXT` to leave out `..._format`,
 * `..._parse` and the name tables they need.
 */
typedef int ControllerMachineRegionId;
typedef int ControllerMachineRegionStatus;
#define CONTROLLER_MACHINE_REGION_COUNT 2
/* DSL region path: `Controller.Running.Safety` */
#define CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Safety ((ControllerMachineRegionId)0)
/* DSL region path: `Controller.Running.Motion` */
#define CONTROLLER_MACHINE_REGION_p10_Controller_p7_Running_p6_Motion ((ControllerMachineRegionId)1)
#define CONTROLLER_MACHINE_REGION_SLOT_PENDING ((ControllerMachineStateId)0)
#define CONTROLLER_MACHINE_REGION_SLOT_DONE ((ControllerMachineStateId) - 1)
#define CONTROLLER_MACHINE_REGION_STATUS_INACTIVE ((ControllerMachineRegionStatus)0)
#define CONTROLLER_MACHINE_REGION_STATUS_PENDING ((ControllerMachineRegionStatus)1)
#define CONTROLLER_MACHINE_REGION_STATUS_LIVE ((ControllerMachineRegionStatus)2)
#define CONTROLLER_MACHINE_REGION_STATUS_DONE ((ControllerMachineRegionStatus)3)

typedef struct ControllerMachineConfiguration {
    ControllerMachineStateId at; /* deepest active state outside every region */
    ControllerMachineStateId regions[2]; /* one slot per region */
} ControllerMachineConfiguration;

/* `kind` values of `ControllerMachineConfigurationError`; one cause, one kind. */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_NONE 0
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_ARGUMENT 1 /* a required pointer is NULL */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_SYNTAX 2 /* text is not a well-formed configuration */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_UNKNOWN_PATH 3 /* a path names no state or region */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_REGION_PATH 4 /* a path ends at a region, not a state */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_MISSING_REGION_BLOCK 5 /* a path passes through a region owner */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_UNKNOWN_REGION 6 /* a region block names a region the state lacks */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_DUPLICATE_REGION 7 /* a region block names a region twice */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_TOO_DEEP 8 /* region blocks nest deeper than the model */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_INVALID_STATE 9 /* `at` is not a state outside every region */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_STATE_NOT_IN_REGION 10 /* a slot holds a state of another region */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_INACTIVE_REGION 11 /* a slot no active region uses is not pending */
#define CONTROLLER_MACHINE_CONFIGURATION_ERROR_MESSAGE_SIZE 160

/*
 * Why a configuration or its text was refused. `position` is the byte offset
 * in the text (0 for `ControllerMachine_configuration_validate`). `message` is empty
 * when `PYFCSTM_GENERATED_NO_CONFIGURATION_TEXT` is defined.
 */
typedef struct ControllerMachineConfigurationError {
    size_t position;
    int kind;
    char message[CONTROLLER_MACHINE_CONFIGURATION_ERROR_MESSAGE_SIZE];
} ControllerMachineConfigurationError;

#ifdef __cplusplus
extern "C" {
#endif

/* LIVE, DONE, PENDING (owner active, not initialized) or INACTIVE (owner not active). */
CONTROLLER_MACHINE_API ControllerMachineRegionStatus ControllerMachine_configuration_region_status(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineRegionId region);
/* Non-zero when `state` or one of its descendants is active. */
CONTROLLER_MACHINE_API int ControllerMachine_configuration_is_active(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineStateId state);
/* Write up to `capacity` active leaf ids in region order; return how many there are. */
CONTROLLER_MACHINE_API size_t ControllerMachine_configuration_leaves(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineStateId *leaves,
    size_t capacity);
/* Return SUCCESS for a well-formed configuration, else FAILURE and fill `error` (may be NULL). */
CONTROLLER_MACHINE_API int ControllerMachine_configuration_validate(
    const ControllerMachineConfiguration *configuration,
    ControllerMachineConfigurationError *error);

#ifndef PYFCSTM_GENERATED_NO_CONFIGURATION_TEXT
/*
 * Write the text form and a terminating NUL into `buffer`, truncating to
 * `size`; return the full text length. An invalid configuration writes "" and
 * returns 0. `buffer` may be NULL when `size` is 0.
 */
CONTROLLER_MACHINE_API size_t ControllerMachine_configuration_format(
    const ControllerMachineConfiguration *configuration,
    char *buffer,
    size_t size);
/*
 * Parse text into `configuration` and return SUCCESS, or return FAILURE, fill
 * `error` (may be NULL) and leave `configuration` unchanged. Accepts every
 * snapshot the simulator accepts in transient mode; omitted regions are pending.
 */
CONTROLLER_MACHINE_API int ControllerMachine_configuration_parse(
    const char *text,
    ControllerMachineConfiguration *configuration,
    ControllerMachineConfigurationError *error);
#endif

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if !defined(PYFCSTM_GENERATED_NO_HEAP)
/* Allocate a zeroed machine instance without evaluating DSL defaults. */
CONTROLLER_MACHINE_API ControllerMachine *ControllerMachine_create_uninitialized(void);
/* Allocate a machine instance and initialize it to cold-start state. */
CONTROLLER_MACHINE_API ControllerMachine *ControllerMachine_create(void);
/* Free an instance previously returned by `..._create()`. */
CONTROLLER_MACHINE_API void ControllerMachine_destroy(ControllerMachine *machine);
#endif
/* Reinitialize an existing instance to the generated DSL defaults. */
CONTROLLER_MACHINE_API int ControllerMachine_init(ControllerMachine *machine);
/* Initialize with owned parameter values and optional persistent overrides. */
CONTROLLER_MACHINE_API int ControllerMachine_init_with_options(
    ControllerMachine *machine,
    const ControllerMachineInitOptions *options);
/* Read getters require an initialized instance; input getters require an active cycle. */


CONTROLLER_MACHINE_API ControllerMachineInt ControllerMachine_get_input_fault(const ControllerMachine *machine);
CONTROLLER_MACHINE_API ControllerMachineInt ControllerMachine_get_input_requested(const ControllerMachine *machine);

CONTROLLER_MACHINE_API void ControllerMachine_set_input_provider(
    ControllerMachine *machine,
    const ControllerMachineInputProvider *provider,
    void *user_data);
CONTROLLER_MACHINE_API int ControllerMachine_cycle_with_inputs(
    ControllerMachine *machine,
    const ControllerMachineEventId *event_ids,
    size_t event_count,
    const ControllerMachineInputs *inputs);
/* NULL until the first successful cycle, then the last committed input snapshot. */
CONTROLLER_MACHINE_API const ControllerMachineInputs *ControllerMachine_last_inputs(
    const ControllerMachine *machine);
/* Hot start from a generated state id plus a complete DSL variable snapshot. */
CONTROLLER_MACHINE_API int ControllerMachine_hot_start(
    ControllerMachine *machine,
    ControllerMachineStateId initial_state_id,
    const ControllerMachineVars *initial_vars);
/* Hot start with a complete parameter snapshot, copied into the instance. */
CONTROLLER_MACHINE_API int ControllerMachine_hot_start_with_parameters(
    ControllerMachine *machine,
    ControllerMachineStateId initial_state_id,
    const ControllerMachineVars *initial_vars,
    const ControllerMachineParameters *parameters);
/* Hot start from a configuration value and a complete DSL variable snapshot. */
CONTROLLER_MACHINE_API int ControllerMachine_hot_start_at(
    ControllerMachine *machine,
    const ControllerMachineConfiguration *configuration,
    const ControllerMachineVars *initial_vars);
/* Hot start from a configuration with a complete parameter snapshot, copied into the instance. */
CONTROLLER_MACHINE_API int ControllerMachine_hot_start_at_with_parameters(
    ControllerMachine *machine,
    const ControllerMachineConfiguration *configuration,
    const ControllerMachineVars *initial_vars,
    const ControllerMachineParameters *parameters);
/* Write the current configuration; FAILURE once the machine has ended. */
CONTROLLER_MACHINE_API int ControllerMachine_get_configuration(
    const ControllerMachine *machine,
    ControllerMachineConfiguration *configuration);
/* Install the abstract hook table and an opaque user-data pointer. */
CONTROLLER_MACHINE_API void ControllerMachine_set_hooks(
    ControllerMachine *machine,
    const ControllerMachineHooks *hooks,
    void *user_data);
/* Execute one runtime cycle using generated event ids declared above. */
CONTROLLER_MACHINE_API int ControllerMachine_cycle(
    ControllerMachine *machine,
    const ControllerMachineEventId *event_ids,
    size_t event_count);
/* Read the current persistent DSL variable snapshot. */
CONTROLLER_MACHINE_API const ControllerMachineVars *ControllerMachine_vars(
    const ControllerMachine *machine);
/* Return non-zero after the machine has reached runtime end. */
CONTROLLER_MACHINE_API int ControllerMachine_is_ended(
    const ControllerMachine *machine);
/* Return non-zero when the most recent successful cycle was a Delta step. */
CONTROLLER_MACHINE_API int ControllerMachine_last_cycle_was_delta(
    const ControllerMachine *machine);

/* Return the last runtime error message generated by the C runtime. */
CONTROLLER_MACHINE_API const char *ControllerMachine_last_error(
    const ControllerMachine *machine);
/* Return the canonical model export embedded into the generated runtime. */
CONTROLLER_MACHINE_API const char *ControllerMachine_dsl_source(void);

#ifdef __cplusplus
}
#endif

#endif
