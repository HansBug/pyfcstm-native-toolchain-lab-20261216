/* Private Linux benchmark interface. This does not expose the machine layout. */
#ifndef SIM_BENCH_BRIDGE_H
#define SIM_BENCH_BRIDGE_H
#include <stddef.h>

typedef union {
    long long i;
    double d;
} Cell;

typedef struct {
    size_t bytes;
    size_t columns;
    const char *kinds;
    int is_float;
    int (*reset)(void *);
    int (*step)(void *, const Cell *, Cell *);
    const char *(*error)(void *);
} Program;

#if defined(_WIN32)
#define EXPORTED __declspec(dllexport)
#elif defined(__TINYC__)
#define EXPORTED
#else
#define EXPORTED __attribute__((visibility("default")))
#endif
#endif
