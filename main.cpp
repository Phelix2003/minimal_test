
#include <stdio.h>
#include "hardware/clocks.h"
#include "hardware/xosc.h"
#include "hardware/pll.h"
#include "hardware/resets.h"
#include "pico/multicore.h"
#include "power_management_mini.h"
#include "pico/multicore.h"
#include "clock_wb.h"
#include "hardware/watchdog.h" 




struct repeating_timer led_timer;

bool core1_sleep_prepare_request = false;
bool core1_sleep_ready = false;

int sleep_steps = 0;




// Interrupts callbacks ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++


bool R_Timer_callback(repeating_timer_t *rt){
        printf("T\n");
        return true; // keep repeating
}

void GPIO_Interrupt_callback(uint gpio, uint32_t events){
    // Callback function for GPIO interrupts
    //printf("GPIO Interrupt on pin %d, event: %d\n", gpio, events);
        if(gpio == 7){
                // Handle CC1101 GD2 interrupt
                printf("CC1101 GD2 Interrupt\n");
        }
        else if(gpio == 23){
                // Handle GPS Time interrupt
                printf("GPS Time Interrupt\n");
        }
        else if(gpio == 25){
                // Handle IR Receiver interrupt
                printf("IR Receiver Interrupt\n");
        }
        else{
                printf("Oups\n");
                display_clocks_registers();
        }

}




System_power system_power = System_power(1, 2); 


void core1_entry(void){
        //flash_safe_execute_core_init(); 

        printf("Core 1 started\n");

        uint64_t tasks_lastExec_Power = time_us_64();

        // Main loop for core 1

        ENABLE_CC1101_INTERRUPTS();
        ENABLE_GPSTIME_INTERRUPTS();
        ENABLE_IR_INTERRUPTS();
        int nb_loops = 0;

        while (true) {
                nb_loops++;
                uint64_t currentTime_us = time_us_64();

                if(core1_sleep_prepare_request && !core1_sleep_ready) {
                        // Disable interrupts that were enabled by this core
                        DISABLE_CC1101_INTERRUPTS();
                        DISABLE_GPSTIME_INTERRUPTS();
                        DISABLE_IR_INTERRUPTS();
                        
                        // Signal that core1 is ready for sleep
                        core1_sleep_ready = true;
                }

                // Power management task +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
                if(currentTime_us - tasks_lastExec_Power >= 107000){           
                        tasks_lastExec_Power = currentTime_us;
                        printf("P\n");

                        //display_clocks_registers();


                }

                system_power.sleep_monitor();



                
        }
}




int main(){
        sleep_ms(2000); // Wait for a while to let the usb serial be ready
        printf("Core 0 started\n");
        hw_init();

        //flash_safe_execute_core_init(); 
        multicore_launch_core1(core1_entry); 

        // LED Interrupt enable on Core 0
        add_repeating_timer_us(100000, R_Timer_callback, NULL, &led_timer);

        bool sleep_done = false;

        while(1){
                uint64_t currentTime_us = time_us_64();
                printf(".");

                if(currentTime_us > 10000000 && !sleep_done){
                        system_power.deep_sleep(5);
                        sleep_done = true;
                }

                system_power.sleep_monitor();

                
        }

        return 0;

}