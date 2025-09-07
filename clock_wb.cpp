#include "clock_wb.h"
#include "hardware/clocks.h"
#include "hardware/xosc.h"
#include "hardware/pll.h"
#include "hardware/rtc.h"
#include "hardware/resets.h"
#include "pico/aon_timer.h"



void init_clk_ref(void){
        // Calé sur XOSC / 12MHz
    clock_configure_undivided(clk_ref,
                    CLOCKS_CLK_REF_CTRL_SRC_VALUE_XOSC_CLKSRC,
                    0,
                    XOSC_HZ);

    // This must be done after we've configured CLK_REF to XOSC due to the need to time a delay
    #if SYS_CLK_VREG_VOLTAGE_AUTO_ADJUST && defined(SYS_CLK_VREG_VOLTAGE_MIN)
        if (vreg_get_voltage() < SYS_CLK_VREG_VOLTAGE_MIN) {
            vreg_set_voltage(SYS_CLK_VREG_VOLTAGE_MIN);
            // wait for voltage to settle; must use CPU cycles as TIMER is not yet clocked correctly
            busy_wait_at_least_cycles((uint32_t)((SYS_CLK_VREG_VOLTAGE_AUTO_ADJUST_DELAY_US * (uint64_t)XOSC_HZ) / 1000000));
        }
    #endif

}

void init_clk_sys(void){
        // Calé sur PLL SYS / 125MHz
    clock_configure_undivided(clk_sys,
                    CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
                    CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                    CPU_FREQ_HZ_INIT);
}

void init_clk_usb(void){
        // Calé sur PLL USB / 48MHz
    clock_configure_undivided(clk_usb,
                    0,
                    CLOCKS_CLK_USB_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,
                    USB_CLK_HZ);
}

void init_clk_adc(void){
        // Calé sur PLL USB / 48MHz
    clock_configure_undivided(clk_adc,
                    0,
                    CLOCKS_CLK_ADC_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,
                    USB_CLK_HZ);
}

void init_clk_rtc(void){
    clock_configure(clk_rtc,
        0,
        CLOCKS_CLK_RTC_CTRL_AUXSRC_VALUE_XOSC_CLKSRC,
        46875,          // cible (Hz)
        12 * MHZ);      // source (Hz)
    unreset_block_wait(RESETS_RESET_RTC_BITS);
    rtc_init();
}

void init_clk_peri(void){
    clock_configure_undivided(clk_peri,
                    0,
                    CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,
                    48 * MHZ);
}





void init_clock_wb(void){
    // Initialize any clock settings specific to the wristband here

    xosc_init();

    // configuration des PLL
        // Before we touch PLLs, switch sys and ref cleanly away from their aux sources.
    hw_clear_bits(&clocks_hw->clk[clk_sys].ctrl, CLOCKS_CLK_SYS_CTRL_SRC_BITS);
    while (clocks_hw->clk[clk_sys].selected != 0x1)
        tight_loop_contents();
    hw_clear_bits(&clocks_hw->clk[clk_ref].ctrl, CLOCKS_CLK_REF_CTRL_SRC_BITS);
    while (clocks_hw->clk[clk_ref].selected != 0x1)
        tight_loop_contents();
    
        /// \tag::pll_init[]
    pll_init(pll_sys, PLL_SYS_REFDIV, PLL_SYS_VCO_FREQ_HZ, PLL_SYS_POSTDIV1, PLL_SYS_POSTDIV2);
    pll_init(pll_usb, PLL_USB_REFDIV, PLL_USB_VCO_FREQ_HZ, PLL_USB_POSTDIV1, PLL_USB_POSTDIV2);
    /// \end::pll_init[]

    init_clk_ref();
    init_clk_sys();
    init_clk_usb();
    init_clk_adc();
    init_clk_rtc();
    init_clk_peri();

    // Activate the Always On Timmer for sleep management (basé sur le RTC)
    struct timespec ts = { .tv_sec = 1723124088, .tv_nsec = 0 };
    aon_timer_start(&ts);

    // start_all_ticks(); // useful for measuring the clocks in debugging. 
    // May be intersting to disable this in low power modes.


    
}