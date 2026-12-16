/* The public Controller workload has integral persistent variables and no parameters. */
#include "entry.c"


EXPORTED int begin_instance(RunState *run, const char *text, const Cell *initial) {
    Position pos;
    ControllerMachineVars values;
    run->cycles = 0;
    run->delta = run->ended = 0;
    if (!text)
        return ControllerMachine_init(&run->machine);
    if (!initial || !ControllerMachine_configuration_parse(text, &pos, NULL))
        return 0;

    values.permit = initial[0].i;

    values.motor = initial[1].i;

    values._forced_0 = initial[2].i;

    return ControllerMachine_hot_start_at_with_parameters(&run->machine, &pos, &values, NULL);
}

EXPORTED long long motor_value(const RunState *run) {
    return ControllerMachine_vars(&run->machine)->motor;
}