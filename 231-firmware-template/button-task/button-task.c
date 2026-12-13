#include "button-task.h"

#include "hardware/gpio.h"
#include "led-task.h"
#include "pico/stdlib.h"
#include "systime/systime.h"

typedef enum
{
    BUTTON_RELEASED,
    BUTTON_CONFIRM_PRESS,
    BUTTON_PRESSED,
    BUTTON_CONFIRM_RELEASE,
} button_state_t;

static const uint BUTTON_PIN = 15;
static const uint64_t DEBOUNCE_US = 20000;
static button_state_t state;
static uint64_t changed_us;
static uint32_t presses;

void button_task_init(void)
{
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    state = BUTTON_RELEASED;
    changed_us = 0;
    presses = 0;
}

void button_task_handle(void)
{
    const bool pressed = !gpio_get(BUTTON_PIN);
    const uint64_t now = systime_us();

    switch (state)
    {
    case BUTTON_RELEASED:
        if (pressed)
        {
            changed_us = now;
            state = BUTTON_CONFIRM_PRESS;
        }
        break;
    case BUTTON_CONFIRM_PRESS:
        if (!pressed)
        {
            state = BUTTON_RELEASED;
        }
        else if (now - changed_us >= DEBOUNCE_US)
        {
            state = BUTTON_PRESSED;
            ++presses;
            led_task_next_state();
        }
        break;
    case BUTTON_PRESSED:
        if (!pressed)
        {
            changed_us = now;
            state = BUTTON_CONFIRM_RELEASE;
        }
        break;
    case BUTTON_CONFIRM_RELEASE:
        if (pressed)
        {
            state = BUTTON_PRESSED;
        }
        else if (now - changed_us >= DEBOUNCE_US)
        {
            state = BUTTON_RELEASED;
        }
        break;
    }
}

bool button_task_is_pressed(void)
{
    return state == BUTTON_PRESSED || state == BUTTON_CONFIRM_RELEASE;
}

uint32_t button_task_get_press_count(void)
{
    return presses;
}
