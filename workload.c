#if (defined(REQUIRE_ARM64) && !(defined(_M_ARM64) || defined(__aarch64__))) || \
    (defined(REQUIRE_AMD64) && !(defined(_M_X64) || defined(__x86_64__))) || \
    (defined(REQUIRE_X86) && !(defined(_M_IX86) || defined(__i386__)))
#error "Target does not match the architecture of the running Python process"
#endif
/* Same closed-loop workload for the stand-alone C template and the checked DLL. */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef BENCH_PLAIN
#include "plain/machine.c"
#else
#include "model/combined.c"
#endif

#define WIDTH 4096u
typedef struct { int fault, requested, event; } Signal;

static void fill_table(Signal *table, uint32_t x) {
    for (size_t i = 0; i < WIDTH; ++i) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        table[i].fault = (int)((x >> 5) & 1u);
        table[i].requested = (int)((x >> 17) & 1u);
        table[i].event = (x & 15u) == 0 ? (int)((x >> 15) & 1u) : -1;
    }
}

#ifdef BENCH_PLAIN
typedef ControllerMachine State;
static int restart(State *s) {
    ControllerMachineInputs zero = {0};
    int start = CONTROLLER_MACHINE_EVENT_CONTROLLER_START;
    return ControllerMachine_init(s) &&
           ControllerMachine_cycle_with_inputs(s, NULL, 0, &zero) &&
           ControllerMachine_cycle_with_inputs(s, &start, 1, &zero);
}
static int one(State *s, Signal r) {
    ControllerMachineInputs in;
    in.fault = r.fault;
    in.requested = r.requested;
    if (!ControllerMachine_cycle_with_inputs(s, r.event < 0 ? NULL : &r.event, r.event < 0 ? 0 : 1, &in))
        return -1;
    return (int)ControllerMachine_vars(s)->motor;
}
#else
typedef RunState State;
static int restart(State *s) { return reset(s); }
static int one(State *s, Signal r) {
    Cell cells[3], out;
    cells[0].i = r.fault;
    cells[1].i = r.requested;
    cells[2].i = r.event;
    return step_impl(s, cells, &out) == 1 ? (int)out.i : -1;
}
EXPORTED
#endif
uint64_t feedback(size_t count, size_t period, uint32_t seed) {
    Signal table[WIDTH];
    fill_table(table, seed);
    State s;
    uint64_t total = 0;
    int last = 0;
    if (!restart(&s))
        return UINT64_MAX;
    for (size_t i = 0; i < count; ++i) {
        if (period && i && i % period == 0) {
            if (!restart(&s))
                return UINT64_MAX;
            last = 0;
        }
        last = one(&s, table[(i ^ (size_t)last) & (WIDTH - 1)]);
        if ((unsigned)last > 1)
            return UINT64_MAX;
        total += (uint64_t)last;
    }
    return total;
}

/* Independent seeds, closed-loop input generation, fixed bounds and a rolling output hash. */
#ifndef BENCH_PLAIN
EXPORTED
#endif
uint64_t random_cases(uint32_t seed, uint32_t cases, uint32_t length) {
    State state;
    uint64_t digest = UINT64_C(14695981039346656037);
    for (uint32_t j = 0; j < cases; ++j) {
        if (!restart(&state))
            return 0;
        uint32_t x = (seed + UINT32_C(0x9e3779b9) * j) | 1u;
        int last = 0;
        for (uint32_t i = 0; i < length; ++i) {
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            Signal row;
            row.fault = (int)((x >> 5) & 1u);
            row.requested = (int)((x >> 17) & 1u) ^ last;
            row.event = (x & 15u) == 0 ? (int)((x >> 15) & 1u) : -1;
            last = one(&state, row);
            if ((unsigned)last > 1)
                return 0;
            digest = (digest ^ (uint64_t)last) * UINT64_C(1099511628211);
        }
    }
    return digest;
}

#ifdef BENCH_PLAIN
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static double monotonic(void) {
    LARGE_INTEGER freq, ticks;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&ticks);
    return (double)ticks.QuadPart / (double)freq.QuadPart;
}
#else
static double monotonic(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1.0e9;
}
#endif
int main(int argc, char **argv) {
    if (argc != 4 && argc != 5)
        return 2;
    size_t count = (size_t)strtoull(argv[1], NULL, 10);
    size_t period = (size_t)strtoull(argv[2], NULL, 10);
    uint32_t seed = (uint32_t)strtoul(argv[3], NULL, 10);
    double start = monotonic();
    uint64_t total = argc == 5 ? random_cases(seed, (uint32_t)count, (uint32_t)period) : feedback(count, period, seed);
    double elapsed = monotonic() - start;
    if (total == UINT64_MAX)
        return 3;
    printf("%.0f %llu\n", elapsed * 1e9, (unsigned long long)total);
    return 0;
}
#endif
