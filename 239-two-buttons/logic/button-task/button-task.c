#include "button-task/button-task.h"

#include <stddef.h>

#include "systime/systime.h"

typedef enum
{
    BUTTON_RELEASED,
    BUTTON_CONFIRM_PRESS,
    BUTTON_PRESSED,
    BUTTON_CONFIRM_RELEASE,
} button_state_t;

static const uint64_t DEBOUNCE_US = 20000;
static const uint64_t LONG_PRESS_US = 1000000;

typedef struct
{
    button_state_t state;
    uint64_t changed_us;
    uint64_t pressed_us;
    uint32_t presses;
    button_task_callback_t on_press;
    button_task_callback_t on_long_press;
    bool long_press_reported;
} button_context_t;

static button_context_t buttons[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button, button_task_callback_t on_press, button_task_callback_t on_long_press)
{
    buttons[button] = (button_context_t){ .on_press = on_press, .on_long_press = on_long_press };
}

static void update_button(button_context_t *button, bool pressed, uint64_t now)
{
    switch (button->state)
    {
    case BUTTON_RELEASED:
        if (pressed)
        {
            button->changed_us = now;
            button->state = BUTTON_CONFIRM_PRESS;
        }
        break;
    case BUTTON_CONFIRM_PRESS:
        if (!pressed)
        {
            button->state = BUTTON_RELEASED;
        }
        else if (now - button->changed_us >= DEBOUNCE_US)
        {
            button->state = BUTTON_PRESSED;
            button->pressed_us = now;
            button->long_press_reported = false;
            ++button->presses;
            if (button->on_long_press == NULL && button->on_press != NULL)
            {
                button->on_press();
            }
        }
        break;
    case BUTTON_PRESSED:
        if (!pressed)
        {
            button->changed_us = now;
            button->state = BUTTON_CONFIRM_RELEASE;
        }
        else if (button->on_long_press != NULL && !button->long_press_reported &&
                 now - button->pressed_us >= LONG_PRESS_US)
        {
            button->long_press_reported = true;
            button->on_long_press();
        }
        break;
    case BUTTON_CONFIRM_RELEASE:
        if (pressed)
        {
            button->state = BUTTON_PRESSED;
        }
        else if (now - button->changed_us >= DEBOUNCE_US)
        {
            button->state = BUTTON_RELEASED;
            if (button->on_long_press != NULL && !button->long_press_reported && button->on_press != NULL)
            {
                button->on_press();
            }
        }
        break;
    }
}

void button_task_handle(void)
{
    const uint64_t now = systime_us();
    for (platform_button_t button = PLATFORM_BUTTON_LED; button < PLATFORM_BUTTON_COUNT; ++button)
    {
        update_button(&buttons[button], platform_button_read(button), now);
    }
}

bool button_task_is_pressed(platform_button_t button)
{
    const button_state_t state = buttons[button].state;
    return state == BUTTON_PRESSED || state == BUTTON_CONFIRM_RELEASE;
}

uint32_t button_task_get_press_count(platform_button_t button)
{
    return buttons[button].presses;
}
