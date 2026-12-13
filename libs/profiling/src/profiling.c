#include "profiling/profiling.h"

#if PROFILING_ENABLED

#include "pico/stdlib.h"

typedef struct
{
    const char *name;
    uint32_t started_us;
    uint32_t count;
    uint32_t total_us;
    uint32_t max_us;
    bool active;
} stopwatch_t;

static stopwatch_t stopwatches[PROFILING_MAX_STOPWATCHES];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id < PROFILING_MAX_STOPWATCHES)
    {
        stopwatches[id] = (stopwatch_t){ .name = name };
    }
}

void profiling_start(uint32_t id)
{
    if (id < PROFILING_MAX_STOPWATCHES && stopwatches[id].name != NULL)
    {
        stopwatches[id].started_us = time_us_32();
        stopwatches[id].active = true;
    }
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_MAX_STOPWATCHES || !stopwatches[id].active)
    {
        return;
    }

    stopwatch_t *stopwatch = &stopwatches[id];
    const uint32_t elapsed_us = time_us_32() - stopwatch->started_us;
    stopwatch->active = false;
    ++stopwatch->count;
    stopwatch->total_us += elapsed_us;
    if (elapsed_us > stopwatch->max_us)
    {
        stopwatch->max_us = elapsed_us;
    }
}

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_MAX_STOPWATCHES || stopwatches[id].name == NULL)
    {
        return false;
    }

    const stopwatch_t *stopwatch = &stopwatches[id];
    result->name = stopwatch->name;
    result->count = stopwatch->count;
    result->mean_us = stopwatch->count ? (double)stopwatch->total_us / stopwatch->count : 0.0;
    result->max_us = stopwatch->max_us;
    return true;
}

void profiling_reset(void)
{
    for (uint32_t id = 0; id < PROFILING_MAX_STOPWATCHES; ++id)
    {
        stopwatches[id] = (stopwatch_t){ .name = stopwatches[id].name };
    }
}

#endif
