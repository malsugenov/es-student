#include "pi-task/pi-task.h"

#include "systime/systime.h"

// 64 члена по 585 тактов при 125 МГц занимают около 300 мкс.
static const uint32_t PI_TERMS_PER_CALL = 64;
static uint32_t total_terms;
static uint32_t next_term;
static double sum;
static double sign;
static uint64_t start_us;
static pi_result_t result;

bool pi_task_start(uint32_t terms)
{
    if (result.state == PI_RUNNING || terms == 0)
    {
        return false;
    }

    total_terms = terms;
    next_term = 0;
    sum = 0.0;
    sign = 1.0;
    start_us = systime_us();
    result = (pi_result_t){ .state = PI_RUNNING };
    return true;
}

void pi_task_handle(void)
{
    if (result.state != PI_RUNNING)
    {
        return;
    }

    for (uint32_t i = 0; i < PI_TERMS_PER_CALL && next_term < total_terms; ++i)
    {
        sum += sign / (2.0 * next_term + 1.0);
        sign = -sign;
        ++next_term;
    }

    if (next_term == total_terms)
    {
        result.value = 4.0 * sum;
        result.elapsed_ms = (systime_us() - start_us) / 1000u;
        result.state = PI_DONE;
    }
}

pi_result_t pi_task_get_result(void)
{
    return result;
}
