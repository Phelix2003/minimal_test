
#include <string.h> // Add this line to include the string.h header
#include <assert.h>
#include "power_management_mini.h"
#include "hardware/structs/scb.h"
//#include "hardware/rosc.h"
#include "pico/stdio.h"
#include "hardware/watchdog.h" 
#include "hardware/sync.h"  // For __wfi()
#include "hardware/pll.h"   // For PLL registers
#include "hardware/clocks.h" // For clock registers
#include "hardware/pio.h"   // For PIO registers
#include "clock_wb.h"




/*
void recover_from_sleep(uint scb_orig, uint clock0_orig, uint clock1_orig){

    //Re-enable ring Oscillator control
    rosc_write(&rosc_hw->ctrl, ROSC_CTRL_ENABLE_BITS);

    //reset procs back to default
    scb_hw->scr = scb_orig;
    clocks_hw->sleep_en0 = clock0_orig;
    clocks_hw->sleep_en1 = clock1_orig;

    //reset clocks
    //clocks_init();
    stdio_init_all();

    return;
}
*/

void display_clocks_registers(void){
    // Function to display a 32-bit value in binary, grouped by 8 bits
    auto print_binary_32 = [](const char* name, uint32_t value) {
        printf("%s: 0x%08X = ", name, value);
        for(int i = 31; i >= 0; i--) {
            printf("%c", (value & (1U << i)) ? '1' : '0');
            if(i % 8 == 0 && i > 0) printf(" ");
        }
        printf("\n");
    };

    printf("\n=== CLOCK REGISTERS STATUS ===\n");
    
    // PLL SYS registers
    printf("\n--- PLL SYS ---\n");
    print_binary_32("PLL_SYS_CS    ", pll_sys_hw->cs);
    print_binary_32("PLL_SYS_PWR   ", pll_sys_hw->pwr);
    print_binary_32("PLL_SYS_FBDIV ", pll_sys_hw->fbdiv_int);
    print_binary_32("PLL_SYS_PRIM  ", pll_sys_hw->prim);
    
    // PLL USB registers  
    printf("\n--- PLL USB ---\n");
    print_binary_32("PLL_USB_CS    ", pll_usb_hw->cs);
    print_binary_32("PLL_USB_PWR   ", pll_usb_hw->pwr);
    print_binary_32("PLL_USB_FBDIV ", pll_usb_hw->fbdiv_int);
    print_binary_32("PLL_USB_PRIM  ", pll_usb_hw->prim);

    // Clock control registers
    printf("\n--- CLOCK CONTROL ---\n");
    print_binary_32("CLK_SYS_CTRL  ", clocks_hw->clk[clk_sys].ctrl);
    print_binary_32("CLK_SYS_DIV   ", clocks_hw->clk[clk_sys].div);
    print_binary_32("CLK_PERI_CTRL ", clocks_hw->clk[clk_peri].ctrl);
    print_binary_32("CLK_PERI_DIV  ", clocks_hw->clk[clk_peri].div);
    print_binary_32("CLK_USB_CTRL  ", clocks_hw->clk[clk_usb].ctrl);
    print_binary_32("CLK_USB_DIV   ", clocks_hw->clk[clk_usb].div);
    print_binary_32("CLK_ADC_CTRL  ", clocks_hw->clk[clk_adc].ctrl);
    print_binary_32("CLK_ADC_DIV   ", clocks_hw->clk[clk_adc].div);
    print_binary_32("CLK_RTC_CTRL  ", clocks_hw->clk[clk_rtc].ctrl);
    print_binary_32("CLK_RTC_DIV   ", clocks_hw->clk[clk_rtc].div);

    // Sleep enable registers
    printf("\n--- SLEEP ENABLE ---\n");
    print_binary_32("SLEEP_EN0     ", clocks_hw->sleep_en0);
    print_binary_32("SLEEP_EN1     ", clocks_hw->sleep_en1);

    // Wake enable registers  
    printf("\n--- WAKE ENABLE ---\n");
    print_binary_32("WAKE_EN0      ", clocks_hw->wake_en0);
    print_binary_32("WAKE_EN1      ", clocks_hw->wake_en1);

    // Clock enable registers
    printf("\n--- ENABLE ---\n");
    print_binary_32("ENABLED0      ", clocks_hw->enabled0);
    print_binary_32("ENABLED1      ", clocks_hw->enabled1);

    printf("\n--- GPIO (IO_BANK0) RAW (INTR) ---\n");
    // Chaque entrée couvre 8 GPIO : [0]=0..7, [1]=8..15, [2]=16..23, [3]=24..31 ...
    print_binary_32("IO_INTR0        ", io_bank0_hw->intr[0]); // GPIO 0..7
    print_binary_32("IO_INTR1        ", io_bank0_hw->intr[1]); // GPIO 8..15
    print_binary_32("IO_INTR2        ", io_bank0_hw->intr[2]); // GPIO 16..23
    print_binary_32("IO_INTR3        ", io_bank0_hw->intr[3]); // GPIO 24..31
    // Si besoin (selon ta carte) :
    // print_binary_32("IO_INTR4        ", io_bank0_hw->intr[4]); // 32..39
    // print_binary_32("IO_INTR5        ", io_bank0_hw->intr[5]); // 40..47

    printf("\n--- GPIO (IO_BANK0) PROC0 (INTE/INTF/INTS) ---\n");
    print_binary_32("IO_PROC0_INTE0  ", io_bank0_hw->proc0_irq_ctrl.inte[0]); // 0..7
    print_binary_32("IO_PROC0_INTF0  ", io_bank0_hw->proc0_irq_ctrl.intf[0]);
    print_binary_32("IO_PROC0_INTS0  ", io_bank0_hw->proc0_irq_ctrl.ints[0]);

    print_binary_32("IO_PROC0_INTE1  ", io_bank0_hw->proc0_irq_ctrl.inte[1]); // 8..15
    print_binary_32("IO_PROC0_INTF1  ", io_bank0_hw->proc0_irq_ctrl.intf[1]);
    print_binary_32("IO_PROC0_INTS1  ", io_bank0_hw->proc0_irq_ctrl.ints[1]);

    print_binary_32("IO_PROC0_INTE2  ", io_bank0_hw->proc0_irq_ctrl.inte[2]); // 16..23
    print_binary_32("IO_PROC0_INTF2  ", io_bank0_hw->proc0_irq_ctrl.intf[2]);
    print_binary_32("IO_PROC0_INTS2  ", io_bank0_hw->proc0_irq_ctrl.ints[2]);

    print_binary_32("IO_PROC0_INTE3  ", io_bank0_hw->proc0_irq_ctrl.inte[3]); // 24..31
    print_binary_32("IO_PROC0_INTF3  ", io_bank0_hw->proc0_irq_ctrl.intf[3]);
    print_binary_32("IO_PROC0_INTS3  ", io_bank0_hw->proc0_irq_ctrl.ints[3]);

       printf("\n--- GPIO (IO_BANK0) PROC1 (INTE/INTF/INTS) ---\n");

    // tranche 0 : GPIO 0..7
    print_binary_32("IO_PROC1_INTE0  ", io_bank0_hw->proc1_irq_ctrl.inte[0]);
    print_binary_32("IO_PROC1_INTF0  ", io_bank0_hw->proc1_irq_ctrl.intf[0]);
    print_binary_32("IO_PROC1_INTS0  ", io_bank0_hw->proc1_irq_ctrl.ints[0]);

    // tranche 1 : GPIO 8..15
    print_binary_32("IO_PROC1_INTE1  ", io_bank0_hw->proc1_irq_ctrl.inte[1]);
    print_binary_32("IO_PROC1_INTF1  ", io_bank0_hw->proc1_irq_ctrl.intf[1]);
    print_binary_32("IO_PROC1_INTS1  ", io_bank0_hw->proc1_irq_ctrl.ints[1]);

    // tranche 2 : GPIO 16..23
    print_binary_32("IO_PROC1_INTE2  ", io_bank0_hw->proc1_irq_ctrl.inte[2]);
    print_binary_32("IO_PROC1_INTF2  ", io_bank0_hw->proc1_irq_ctrl.intf[2]);
    print_binary_32("IO_PROC1_INTS2  ", io_bank0_hw->proc1_irq_ctrl.ints[2]);

    // tranche 3 : GPIO 24..31
    print_binary_32("IO_PROC1_INTE3  ", io_bank0_hw->proc1_irq_ctrl.inte[3]);
    print_binary_32("IO_PROC1_INTF3  ", io_bank0_hw->proc1_irq_ctrl.intf[3]);
    print_binary_32("IO_PROC1_INTS3  ", io_bank0_hw->proc1_irq_ctrl.ints[3]);



    printf("\n=== END CLOCK REGISTERS ===\n\n");
}

bool wb_awake = true;



void hw_init(void){
        init_clock_wb();
        stdio_init_all();


        gpio_init(PIN_GD2);
        gpio_set_dir(PIN_GD2, GPIO_IN);

        gpio_init (PIN_GPS_TIME);
        gpio_set_dir(PIN_GPS_TIME, GPIO_IN);

        gpio_init(IR_RECEIVER_PIN);
        gpio_set_dir(IR_RECEIVER_PIN, GPIO_IN);
}







System_power::System_power(uint8_t low_pwr_pin, uint8_t led_pwr_pin){

    // Initialize I/O pins
    //set up power GPIO 
    gpio_init(low_pwr_pin);
    gpio_set_dir(low_pwr_pin, GPIO_OUT);
    
    gpio_init(led_pwr_pin);
    gpio_set_dir(led_pwr_pin, GPIO_OUT);

    last_tick_core0_time = time_us_32();
    last_tick_core1_time = time_us_32();
    core0_tick_index = 0;
    core1_tick_index = 0;
    tick_cnt_core0 = 0;
    tick_cnt_core1 = 0;
    activity_on_core0_flag = false;
    activity_on_core1_flag = false;
    core0_activity_process_name[0] = '\0';
    core1_activity_process_name[0] = '\0';
    core0_avg_time = 0;
    core0_max_time = 0;
    core1_avg_time = 0;
    core1_max_time = 0;
    core0_min_time = 0;
    core1_min_time = 0;
    last_proc_freq_update_time = time_us_32();
    decrease_pwr_time_reference = time_us_32();
    plan_time_for_sleep = time_us_32() + 10;
    core0_activity_unlisted = false;
    core1_activity_unlisted = false;
    is_power_connected_flag = false;
    low_power_control_pin = low_pwr_pin;
    led_power_control_pin = led_pwr_pin;    
}


void sleep_wake_up_tasks(void){
        // Re-enable the ring oscillator, which will essentially kickstart the proc
    rosc_enable();

    // Reset the sleep enable register so peripherals and other hardware can be used
    clocks_hw->sleep_en0 |= ~(0u);
    clocks_hw->sleep_en1 |= ~(0u);

    hw_init();

    // UART needs to be reinitialised with the new clock frequencies for stable output
    setup_default_uart();


}

void sleep_callback(void){
    // Callback function for sleep
    printf("AON Timer woke us up\n");
    uart_default_tx_wait_blocking();

    wb_awake = true; // Set the awake flag to true to enable intterrupts again from the cores


    // Réactivation du watchdog
    //watchdog_enable(WATCHDOG_TIME_OUT, true);
}

void aon_sleep(uint32_t sleep_duration) {
    
    // Get current time and add sleep duration
    struct timespec ts;
    //aon_timer_get_time(&ts);
    ts.tv_sec += sleep_duration;
        
    //printf("Sleeping for %d seconds\n", sleep_duration);
    //uart_default_tx_wait_blocking();
    
    // Go to sleep using the same function as the working example
    //sleep_goto_sleep_until(&ts, &sleep_callback);
    //aon_timer_enable_alarm(&ts, &sleep_callback, false);

}

 
void System_power::deep_sleep(uint32_t time_s){     

    // Request core1 to disable its interrupts and prepare for sleep
    sleep_steps=1;
    core1_sleep_ready = false;
    core1_sleep_prepare_request = true;
    sleep_steps=2;
    // Wait for core1 to be ready (with timeout to avoid infinite wait)
    uint32_t timeout_start = time_us_32();
    const uint32_t TIMEOUT_US = 600000; // 100ms timeout
    while (!core1_sleep_ready && (time_us_32() - timeout_start) < TIMEOUT_US) {
        tight_loop_contents(); // Yield CPU while waiting
    }
    
    if (!core1_sleep_ready) {
        #ifdef DEBUG_OUTPUT_ON
        dbg_h->log_event("POWER","Warning: Core1 did not respond to sleep preparation request");
        #endif
        assert(false);
    }

    printf("Switching to XOSC\n");
    // Wait for the fifo to be drained so we get reliable output
    uart_default_tx_wait_blocking();


    // Set the crystal oscillator as the dormant clock source, UART will be reconfigured from here
    // This is only really necessary before sending the pico into dormancy but running from xosc while asleep saves power
    //irq_set_enabled(IO_IRQ_BANK0, false);                 // Stopper l’IRQ groupée GPIO // ne fontionne pas car est écrasé après par la fonction aon pour enregistrer le timmer 
    //gpio_acknowledge_irq(8, GPIO_IRQ_LEVEL_LOW | GPIO_IRQ_LEVEL_HIGH | GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE);                // Nettoyer les flags latents
    //stdio_deinit_all();

    sleep_steps=3;
    sleep_run_from_xosc();

    wb_awake = false;

    // turn watchdog off
    sleep_steps=4;
    //watchdog_disable();
    sleep_steps=5;
    //aon_sleep(time_s);

    while(!wb_awake){
        printf("Should be sleeping\n");
    }
    sleep_steps=6;
    sleep_wake_up_tasks();

    // Reset communication flags
    core1_sleep_prepare_request = false;
    core1_sleep_ready = false;

}

// This function has to be called in both cores. 
//  This will apply _wfi() in case of sleep request
void System_power::sleep_monitor(void){
    uint core_num = get_core_num();
    if(!wb_awake){
        __wfi();
    }

    // wake up again the interrupts from core 1
    if(wb_awake){
        // In case the system is waking up interruptions and led should be re-enabled
        // Interruption can only be reinitiated from respectives cores
        if(core_num == 0){
            add_repeating_timer_us(100000, R_Timer_callback, NULL, &led_timer);
            // Reset communication flags after wakeup from core0
            core1_sleep_prepare_request = false;
            core1_sleep_ready = false;
        }
        else if(core_num == 1){
            ENABLE_CC1101_INTERRUPTS();
            ENABLE_GPSTIME_INTERRUPTS();
            ENABLE_IR_INTERRUPTS();
        }
    }   
}





