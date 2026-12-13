#include "led-task/led-task.h"

#include "platform/platform.h"
#include "systime/systime.h"

static led_state_t led_state;
static uint32_t period_ms;
static uint64_t half_period_us;
static uint64_t last_toggle_us;
static bool led_level;

static void set_level(bool on)
{
    led_level = on;
    platform_led_set(on);
}

void led_task_init(void)
{
    led_task_set_period_ms(1000);
    led_task_set_state(LED_STATE_OFF);
    led_task_set_state(LED_STATE_BLINK);
}

void led_task_set_state(led_state_t state)
{
    led_state = state;
    switch (state)
    {
    case LED_STATE_OFF:
        set_level(false);
        break;
    case LED_STATE_ON:
        set_level(true);
        break;
    case LED_STATE_BLINK:
        last_toggle_us = systime_us();
        set_level(!led_level);
        break;
    }
}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, half_period_us))
        {
            set_level(!led_level);
        }
        break;
    case LED_STATE_OFF:
    case LED_STATE_ON:
        break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

bool led_task_set_period_ms(uint32_t new_period_ms)
{
    if (new_period_ms == 0)
    {
        return false;
    }

    period_ms = new_period_ms;
    half_period_us = (uint64_t)period_ms * 500u;
    last_toggle_us = systime_us();
    return true;
}

uint32_t led_task_get_period_ms(void)
{
    return period_ms;
}

void led_task_next_state(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_task_set_state(LED_STATE_ON);
        break;
    case LED_STATE_ON:
        led_task_set_state(LED_STATE_BLINK);
        break;
    case LED_STATE_BLINK:
        led_task_set_state(LED_STATE_OFF);
        break;
    }
}

void led_task_next_period(void)
{
    switch (period_ms)
    {
    case 250:
        led_task_set_period_ms(500);
        break;
    case 500:
        led_task_set_period_ms(1000);
        break;
    default:
        led_task_set_period_ms(250);
        break;
    }
}

void led_task_blink(void)
{
    led_task_set_state(LED_STATE_BLINK);
}
