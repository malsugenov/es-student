#include "memory.h"

#include <stdint.h>
#include <stdio.h>

#include "hardware/regs/addressmap.h"
#include "pico/stdlib.h"

#define RP2040_ROM_SIZE_BYTES (16u * 1024u)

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
