#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static size_t line_length;
static bool line_overflow;
static command_t command;

void stdio_text_protocol_init(void)
{
    line_length = 0;
    line_overflow = false;
}

static const command_t *finish_line(void)
{
    if (line_length == 0)
    {
        return NULL;
    }

    putchar('\n');
    line[line_length] = '\0';
    command = (command_t){ .truncated = line_overflow };
    line_length = 0;
    line_overflow = false;
    if (command.truncated)
    {
        return &command;
    }

    command.name = strtok(line, " ");
    if (command.name == NULL)
    {
        return NULL;
    }

    for (const char *argument = strtok(NULL, " "); argument != NULL; argument = strtok(NULL, " "))
    {
        if (command.argc == STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            command.truncated = true;
            break;
        }
        command.argv[command.argc++] = argument;
    }
    return &command;
}

const command_t *stdio_text_protocol_handle(void)
{
    const int symbol = getchar_timeout_us(0);

    if (symbol == '\r' || symbol == '\n')
    {
        return finish_line();
    }
    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (line_length > 0)
        {
            --line_length;
            line_overflow = false;
            stdio_put_string("\b \b", 3, false, false);
        }
    }
    else if (symbol >= 0x20 && symbol <= 0x7e)
    {
        if (line_length < sizeof(line) - 1)
        {
            line[line_length++] = (char)symbol;
            putchar(symbol);
        }
        else
        {
            line_overflow = true;
        }
    }
    return NULL;
}
