/* The checked experiment also reads the opt-in event log. */
#include "bridge.h"
#include "machine.c"




typedef ControllerMachine Runtime;
typedef ControllerMachineConfiguration Position;

typedef struct {
    Runtime machine;
    unsigned long long cycles;
    int delta, ended;
} RunState;

/* Only the benchmark reads these private observations. */
EXPORTED unsigned long long status(void *memory, int *flags, Cell *last, int *events) {
    RunState *run = (RunState *)memory;
    const ControllerMachineInputs *values = ControllerMachine_last_inputs(&run->machine);
    flags[0] = run->delta;
    flags[1] = run->ended;
    flags[2] = read_committed_events(&run->machine, events);
    if (values) {

        last[0].i = values->fault;

        last[1].i = values->requested;

    }
    return run->cycles;
}


static int reset(void *memory) {
    Runtime *m = (Runtime *)memory;
    if (!ControllerMachine_init(m))
        return 0;

    ControllerMachineInputs initial = {0};
    int start = CONTROLLER_MACHINE_EVENT_p10_Controller_p5_Start;
    if (!ControllerMachine_cycle_with_inputs(m, NULL, 0, &initial) ||
        !ControllerMachine_cycle_with_inputs(m, &start, 1, &initial))
        return 0;


    RunState *run = (RunState *)memory;
    run->cycles = 2;
    run->delta = run->ended = 0;

    return 1;
}

static const char *error_text(void *memory) {
    return ControllerMachine_last_error((Runtime *)memory);
}

static int step_impl(void *memory, const Cell *row, Cell *out) {
    Runtime *m = (Runtime *)memory;

    /* Restrict the benchmark's known numeric domains before any state change. */
    RunState *run = (RunState *)memory;
    if (run->ended || run->cycles == 0xffffffffffffffffULL)
        return -2;

    if ((unsigned long long)row[0].i > 1u || (unsigned long long)row[1].i > 1u)
        return -2;


    ControllerMachineInputs inputs;

    inputs.fault = row[0].i;

    inputs.requested = row[1].i;


    long long event = row[2].i;
    if (event < -1 || event >= CONTROLLER_MACHINE_EVENT_COUNT)
        return -1;
    int id = (int)event;
    int ok = ControllerMachine_cycle_with_inputs(m, id < 0 ? NULL : &id, id < 0 ? 0 : 1, &inputs);

    if (!ok)
        return 0;

    ++run->cycles;
    run->delta = ControllerMachine_last_cycle_was_delta(m);
    run->ended = ControllerMachine_is_ended(m);

    out->i = ControllerMachine_vars(m)->motor;
    return 1;
}

static const Program program = {
    sizeof(RunState), 3, "iii", 0,
    reset, step_impl, error_text
};

EXPORTED const Program *program_info(void) { return &program; }

/* Same input selection as the Python loop. Each row depends on the last output. */
EXPORTED int native_loop(void *memory, const Cell *rows, size_t count, Cell *out) {
    Cell last = {0};
    size_t i;
    for (i = 0; i < count; ++i) {
        size_t bit = ((size_t)last.i & 1u);
        size_t index = (i ^ bit) & 255u;
        if (step_impl(memory, rows + index * 3, &last) != 1)
            return 0;
    }
    *out = last;
    return 1;
}

/* Read back every persistent field and the public configuration for verification. */
EXPORTED size_t inspect_state(void *memory, Cell *data, char *text, size_t capacity) {
    Runtime *m = (Runtime *)memory;
    Position p;
    const ControllerMachineVars *values = ControllerMachine_vars(m);

    data[0].i = values->permit;

    data[1].i = values->motor;

    data[2].i = values->_forced_0;

    if (!ControllerMachine_get_configuration(m, &p))
        return 0;
    return ControllerMachine_configuration_format(&p, text, capacity);
}