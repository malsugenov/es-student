#include "platform/platform.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"

static const uint LED_PIN = PICO_DEFAULT_LED_PIN;
static const uint button_pins[PLATFORM_BUTTON_COUNT] = {
    [PLATFORM_BUTTON_LED] = 15,
    [PLATFORM_BUTTON_PERIOD] = 14,
};

void platform_init(void)
{
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_put(LED_PIN, false);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    for (platform_button_t button = PLATFORM_BUTTON_LED; button < PLATFORM_BUTTON_COUNT; ++button)
    {
        const uint pin = button_pins[button];
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

bool platform_button_read(platform_button_t button)
{
    return !gpio_get(button_pins[button]);
}
