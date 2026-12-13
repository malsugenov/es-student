#include "api.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "device/device.h"
#include "firmware.h"
#include "profiling/profiling.h"
#include "systime/systime.h"
#include "led-task.h"
#include "button-task.h"
#include "pi-task.h"

typedef struct
{
    const char *name;
    const char *help;
    void (*callback)(const command_t *command);
} api_command_t;

static bool parse_u32(const char *text, uint32_t *value)
{
    if (*text < '0' || *text > '9')
    {
        return false;
    }

    char *end;
    errno = 0;
    const unsigned long number = strtoul(text, &end, 10);
    if (*end != '\0' || errno == ERANGE || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;
    return true;
}

static void cmd_info(const command_t *command)
{
    (void)command;

    device_info_t info;
    device_get_info(&info);
    printf("name: %s\n", FIRMWARE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial);
    printf("chip: manufacturer 0x%03" PRIx32 ", part 0x%04" PRIx32 ", revision %" PRIu32 "\n",
           info.manufacturer, info.part, info.revision);
    printf("pico-sdk: %s\n", info.sdk_version);
}

static void cmd_uptime(const command_t *command)
{
    (void)command;
    printf("uptime: %" PRIu64 " ms\n", systime_ms());
}

static void print_led(void)
{
    static const char *const states[] = {
        [LED_STATE_OFF] = "off",
        [LED_STATE_ON] = "on",
        [LED_STATE_BLINK] = "blink",
    };
    printf("led: %s, period %" PRIu32 " ms\n", states[led_task_get_state()], led_task_get_period_ms());
}

static void cmd_led_enable(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_ON);
    print_led();
}

static void cmd_led_disable(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_OFF);
    print_led();
}

static void cmd_led_blink(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_BLINK);
    print_led();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms))
    {
        puts("error: usage led_period <period_ms>");
        return;
    }
    if (!led_task_set_period_ms(period_ms))
    {
        puts("error: period_ms must be greater than 0");
        return;
    }
    print_led();
}

static void cmd_button(const command_t *command)
{
    (void)command;
    printf("button: %s, presses %" PRIu32 "\n",
           button_task_is_pressed() ? "pressed" : "released", button_task_get_press_count());
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = 1000000;
    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &terms)))
    {
        puts("error: usage pi_start [<terms>]");
        return;
    }
    if (terms == 0)
    {
        puts("error: terms must be greater than 0");
        return;
    }
    if (!pi_task_start(terms))
    {
        puts("error: pi is busy");
        return;
    }
    printf("pi: started, %" PRIu32 " terms\n", terms);
}

static void cmd_pi(const command_t *command)
{
    (void)command;
    const pi_result_t result = pi_task_get_result();
    switch (result.state)
    {
    case PI_NOT_STARTED:
        puts("pi: not started");
        break;
    case PI_RUNNING:
        puts("pi: running");
        break;
    case PI_DONE:
        printf("pi: %.9f in %" PRIu64 " ms\n", result.value, result.elapsed_ms);
        break;
    }
}

static void cmd_profiling(const command_t *command)
{
    (void)command;

#if PROFILING_ENABLED
    for (uint32_t i = 0; i < PROFILING_MAX_STOPWATCHES; ++i)
    {
        profiling_result_t result;
        if (profiling_get(i, &result))
        {
            printf("%-10s count %" PRIu32 " mean %.2f us max %" PRIu32 " us\n",
                   result.name, result.count, result.mean_us, result.max_us);
        }
    }
#else
    puts("profiling is disabled in this build");
#endif
}

static void cmd_profiling_reset(const command_t *command)
{
    (void)command;
    profiling_reset();
    puts("profiling reset");
}

static const api_command_t api_commands[] = {
    { "info", "device passport", cmd_info },
    { "uptime", "time since reset", cmd_uptime },
    { "led_enable", "turn the LED on", cmd_led_enable },
    { "led_disable", "turn the LED off", cmd_led_disable },
    { "led_blink", "blink the LED", cmd_led_blink },
    { "led_period", "<period_ms> set the blink period", cmd_led_period },
    { "button", "button state and press count", cmd_button },
    { "pi_start", "[<terms>] start a calculation", cmd_pi_start },
    { "pi", "calculation state or result", cmd_pi },
    { "profiling", "show stopwatch results", cmd_profiling },
    { "profiling_reset", "reset all stopwatches", cmd_profiling_reset },
};

static const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);

void api_handle(const command_t *command)
{
    if (command->truncated)
    {
        puts("error: command longer than 63 characters or 4 arguments");
        return;
    }

    if (strcmp(command->name, "help") == 0)
    {
        printf("%-16s %s\n", "help", "list of commands");
        for (uint32_t i = 0; i < api_command_count; ++i)
        {
            printf("%-16s %s\n", api_commands[i].name, api_commands[i].help);
        }
        return;
    }

    for (uint32_t i = 0; i < api_command_count; ++i)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            api_commands[i].callback(command);
            return;
        }
    }
    printf("error: unknown command '%s', try help\n", command->name);
}
