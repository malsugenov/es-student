#include "memory.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "command.h"
#include "device.h"
#include "hardware/gpio.h"
#include "hardware/regs/addressmap.h"
#include "hardware/regs/sio.h"
#include "led.h"
#include "pico/stdlib.h"

#define RP2040_ROM_SIZE_BYTES (16u * 1024u)
#define VECTOR_TABLE 0x10000100u

int main(void);

static uint32_t data_variable = 100;
static uint32_t bss_variable;

extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;

static void print_region(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

void mem_info(void)
{
    const uintptr_t flash_end = XIP_BASE + PICO_FLASH_SIZE_BYTES;
    const uintptr_t image_start = (uintptr_t)&__flash_binary_start;
    const uintptr_t image_end = (uintptr_t)&__flash_binary_end;
    const uintptr_t boot2_start = (uintptr_t)&__boot2_start__;
    const uintptr_t text_start = (uintptr_t)&__boot2_end__;
    const uintptr_t data_flash_start = (uintptr_t)&__etext;
    const uintptr_t data_start = (uintptr_t)&__data_start__;
    const uintptr_t data_end = (uintptr_t)&__data_end__;
    const uintptr_t bss_start = (uintptr_t)&__bss_start__;
    const uintptr_t bss_end = (uintptr_t)&__bss_end__;
    const uintptr_t heap_end = (uintptr_t)&__HeapLimit;
    const uintptr_t stack_start = (uintptr_t)&__StackBottom;
    const uintptr_t stack_end = (uintptr_t)&__StackTop;

    const uintptr_t data_size = data_end - data_start;
    const uintptr_t bss_size = bss_end - bss_start;

    printf("area       start      end        size\n");
    print_region("flash", XIP_BASE, flash_end);
    print_region("sram", SRAM_BASE, SRAM_END);
    print_region("rom", ROM_BASE, ROM_BASE + RP2040_ROM_SIZE_BYTES);
    print_region("image", image_start, image_end);
    print_region("free", image_end, flash_end);
    print_region("boot2", boot2_start, text_start);
    print_region("text", text_start, data_flash_start);
    print_region("data flash", data_flash_start, data_flash_start + data_size);
    print_region("data ram", data_start, data_end);
    print_region("bss", bss_start, bss_end);
    print_region("heap", bss_end, heap_end);
    print_region("stack", stack_start, stack_end);

    printf("\ntotal\n");
    printf("  flash image %8u = boot2 %u + text %u + data %u\n",
           (unsigned)(image_end - image_start), (unsigned)(text_start - boot2_start),
           (unsigned)(data_flash_start - text_start), (unsigned)data_size);
    printf("  flash free  %8u of %u\n",
           (unsigned)(flash_end - image_end), (unsigned)PICO_FLASH_SIZE_BYTES);
    printf("  ram used    %8u = data %u + bss %u\n",
           (unsigned)(data_size + bss_size), (unsigned)data_size, (unsigned)bss_size);
    printf("  ram free    %8u for heap and %u for stack\n",
           (unsigned)(heap_end - bss_end), (unsigned)(stack_end - stack_start));
}

void fw_info(void)
{
    ++data_variable;
    ++bss_variable;

    const uintptr_t main_address = (uintptr_t)main;
    const uintptr_t fw_info_address = (uintptr_t)fw_info;
    const uint16_t *const main_code = (const uint16_t *)(main_address & ~1u);
    const uint16_t *const fw_info_code = (const uint16_t *)(fw_info_address & ~1u);
    const uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(*heap_variable));
    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
    }

    printf("object          address     value\n");
    printf("main            0x%08x  0x%04x\n", (unsigned)main_address, (unsigned)*main_code);
    printf("fw_info         0x%08x  0x%04x\n", (unsigned)fw_info_address, (unsigned)*fw_info_code);
    printf("commands        0x%08x\n", (unsigned)(uintptr_t)commands);
    for (uint i = 0; i < command_count; ++i)
    {
        printf("- %-13s 0x%08x\n", commands[i].name, (unsigned)(uintptr_t)commands[i].handler);
    }
    printf("DEVICE_PROJECT  0x%08x  %s\n", (unsigned)(uintptr_t)DEVICE_PROJECT, DEVICE_PROJECT);
    printf("DEVICE_BOARD    0x%08x  %s\n", (unsigned)(uintptr_t)DEVICE_BOARD, DEVICE_BOARD);
    printf("data_variable   0x%08x  %u\n", (unsigned)(uintptr_t)&data_variable, (unsigned)data_variable);
    printf("bss_variable    0x%08x  %u\n", (unsigned)(uintptr_t)&bss_variable, (unsigned)bss_variable);
    printf("stack_variable  0x%08x  %u\n", (unsigned)(uintptr_t)&stack_variable, (unsigned)stack_variable);
    if (heap_variable != NULL)
    {
        printf("heap_variable   0x%08x  %u\n", (unsigned)(uintptr_t)heap_variable, (unsigned)*heap_variable);
        free(heap_variable);
    }
    else
    {
        printf("heap_variable   allocation failed\n");
    }
}

void boot_info(void)
{
    const uint32_t *const vectors = (const uint32_t *)VECTOR_TABLE;
    const uint32_t stack_top = vectors[0];
    const uint32_t reset_handler = vectors[1];
    const volatile uint32_t *const gpio_in = (const volatile uint32_t *)(SIO_BASE + SIO_GPIO_IN_OFFSET);
    const uint pin = led_pin();
    const uint32_t led_bit = (*gpio_in >> pin) & 1u;
    const bool sdk_level = gpio_get(pin);

    printf("vector table   0x%08x\n", (unsigned)VECTOR_TABLE);
    printf("  stack top    0x%08x\n", (unsigned)stack_top);
    printf("  reset        0x%08x\n", (unsigned)reset_handler);
    printf("  reset (even) 0x%08x\n", (unsigned)(reset_handler & ~1u));
    printf("gpio in        0x%08x\n", (unsigned)(uintptr_t)gpio_in);
    printf("  led bit      %u\n", (unsigned)led_bit);
    printf("  gpio_get     %u\n", (unsigned)sdk_level);
}
