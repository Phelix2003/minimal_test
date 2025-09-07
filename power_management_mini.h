#ifndef POWER_MGNT_MINI_H
#define POWER_MGNT_MINI_H


#include <stdio.h>
#include "pico/stdlib.h"
//#include "/home/jha/projects/sdk/pico-extras/src/rp2_common/pico_sleep/include/pico/sleep.h"        // Issue to find the file. TO BE CORRECTED
#include "pico/sleep.h"
#include "hardware/clocks.h"
#include "sleep_lib/DeepSleep.h"


#define CORE_TICK_BUF_SIZE 64
#define MAX_PROCESS_NAME_LENGTH 8

// Timer and GPIO definitions
#define LED_TIMER_TIME_US       1000
#define LED_TIMER_IRQ_TIME_US   -LED_TIMER_TIME_US
#define GO_TO_SLEEP_TIME        5000000  // 5 seconds in microseconds

// Pin definitions (temporary placeholders)
#define BATTERY_NSTATES         0
#define USB_VBUS_PIN           0

#define PIN_GD2  7
#define PIN_GPS_TIME  23               
#define IR_RECEIVER_PIN  25

#define LED_TIMER_TIME_US       1000                     // Hardware timer time in µS interrupt to refresh led output.
#define LED_TIMER_IRQ_TIME_US   -LED_TIMER_TIME_US 


// External declarations for inter-core communication
extern bool core1_sleep_prepare_request;
extern bool core1_sleep_ready;

// External declaration for LED timer
extern struct repeating_timer led_timer;

// External function declarations
extern bool R_Timer_callback(repeating_timer_t *rt);
extern void GPIO_Interrupt_callback(uint gpio, uint32_t events);

extern int sleep_steps;

#define DISABLE_CC1101_INTERRUPTS()     gpio_set_irq_enabled_with_callback(7, GPIO_IRQ_EDGE_RISE, false, &GPIO_Interrupt_callback);
#define ENABLE_CC1101_INTERRUPTS()      gpio_set_irq_enabled_with_callback(7, GPIO_IRQ_EDGE_RISE, true, &GPIO_Interrupt_callback);
#define DISABLE_GPSTIME_INTERRUPTS()    gpio_set_irq_enabled_with_callback(23, GPIO_IRQ_EDGE_RISE, false, &GPIO_Interrupt_callback);
#define ENABLE_GPSTIME_INTERRUPTS()     gpio_set_irq_enabled_with_callback(23, GPIO_IRQ_EDGE_RISE, true, &GPIO_Interrupt_callback);
#define DISABLE_IR_INTERRUPTS()         gpio_set_irq_enabled_with_callback(25, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, false, &GPIO_Interrupt_callback);
#define ENABLE_IR_INTERRUPTS()          gpio_set_irq_enabled_with_callback(25, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &GPIO_Interrupt_callback);




//void display_system_clocks(void);
void display_clocks_registers(void);

void hw_init(void);




static void alarm_sleep_callback(uint alarm_id);




class System_power {
    public:
        System_power(uint8_t low_pwr_pin, uint8_t led_power_pin);
        
        ~System_power();


        void wake_up(void);
        //void set_objects(LED_cpp *led_i, LED_cpp *led_o, Gps_module *my_gps, Accelerometer_module *my_accelerometer, RF_CC1101 *cc1101);


        void deep_sleep(uint32_t time_s);
        void sleep_monitor(void);



        
    private:
        bool awake;
        uint8_t low_power_control_pin;
        uint8_t led_power_control_pin;
        uint32_t last_tick_core0_time, last_tick_core1_time;
        uint32_t core0_tick_index, core1_tick_index;
        uint32_t keep_alive_time;
        uint32_t last_proc_freq_update_time;
        uint32_t tick_cnt_core0, tick_cnt_core1;
        uint32_t core0_avg_time;
        uint32_t core0_max_time;
        char core0_max_time_process_name[MAX_PROCESS_NAME_LENGTH + 1];
        uint32_t core1_avg_time;
        uint32_t core1_max_time;
        char core1_max_time_process_name[MAX_PROCESS_NAME_LENGTH + 1];
        uint32_t core0_min_time;
        uint32_t core1_min_time;
        bool core0_activity_unlisted, core1_activity_unlisted;
        bool activity_on_core0_flag;
        char core0_activity_process_name[MAX_PROCESS_NAME_LENGTH + 1];
        bool activity_on_core1_flag;
        char core1_activity_process_name[MAX_PROCESS_NAME_LENGTH + 1];



        uint32_t plan_time_for_sleep;

        uint32_t decrease_pwr_time_reference;
        bool is_power_connected_flag;      


};

#endif
