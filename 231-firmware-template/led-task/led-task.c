#include "led-task.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"
static const uint LED_PIN = PICO_DEFAULT_LED_PIN;
static led_state_t led_state;
static uint32_t period_ms;
static uint64_t half_period_us;
static uint64_t last_toggle_us;
static bool led_level;

static bool period_elapsed(uint64_t *last_us, uint64_t period_us)
{
    const uint64_t now_us = time_us_64();
    if (now_us - *last_us < period_us)
    {
        return false;
    }

    *last_us += period_us;
    if (now_us - *last_us >= period_us)
    {
        *last_us = now_us;
    }
    return true;
}

static void set_level(bool on)
{
    led_level = on;
    gpio_put(LED_PIN, on);
}

void led_task_init(void)
{
    gpio_init(LED_PIN);
    gpio_put(LED_PIN, false);
    gpio_set_dir(LED_PIN, GPIO_OUT);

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
        last_toggle_us = time_us_64();
        set_level(!led_level);
        break;
    }
}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_BLINK:
        if (period_elapsed(&last_toggle_us, half_period_us))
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
    last_toggle_us = time_us_64();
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
