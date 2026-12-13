#include "clock.h"

#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "log.h"

static const uint32_t CLK_SYS_LOW_KHZ = 62500;

static void print_clock(const char *name, clock_handle_t clock, uint source)
{
    const uint32_t set_khz = clock_get_hz(clock) / 1000u;
    const uint32_t measured_khz = frequency_count_khz(source);
    printf("%-8s %9u %12u\n", name, (unsigned)set_khz, (unsigned)measured_khz);
}

void clk_info(void)
{
    printf("signal     set_khz measured_khz\n");
    print_clock("clk_ref", clk_ref, CLOCKS_FC0_SRC_VALUE_CLK_REF);
    print_clock("clk_sys", clk_sys, CLOCKS_FC0_SRC_VALUE_CLK_SYS);
    print_clock("clk_peri", clk_peri, CLOCKS_FC0_SRC_VALUE_CLK_PERI);
    print_clock("clk_usb", clk_usb, CLOCKS_FC0_SRC_VALUE_CLK_USB);
    print_clock("clk_adc", clk_adc, CLOCKS_FC0_SRC_VALUE_CLK_ADC);
    const uint32_t rosc_khz = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_ROSC_CLKSRC);
    printf("%-8s %9s %12u\n", "rosc", "-", (unsigned)rosc_khz);
}

void uptime(void)
{
    printf("uptime: %llu ms\n", (unsigned long long)(time_us_64() / 1000u));
}

// В Pico SDK set_sys_clock_pll() переводит clk_peri на PLL USB, 48 МГц,
// когда PICO_CLOCK_ADJUST_PERI_CLOCK_WITH_SYS_CLOCK равен 0 (по умолчанию).
static void clk_sys_set(uint32_t khz)
{
    if (set_sys_clock_khz(khz, false))
    {
        LOG_INF("clk_sys %u kHz\n", (unsigned)khz);
    }
    else
    {
        LOG_ERR("clk_sys %u kHz is not set\n", (unsigned)khz);
    }
}

void clk_sys_low(void)
{
    clk_sys_set(CLK_SYS_LOW_KHZ);
}

void clk_sys_default(void)
{
    clk_sys_set(SYS_CLK_KHZ);
}
