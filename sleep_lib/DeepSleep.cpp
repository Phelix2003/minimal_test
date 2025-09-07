/*
 * DeepSleep.cpp
 *
 *  Created on: 16 Jul 2024
 *      Author: jondurrant
 */

#include "DeepSleep.h"
#include "pico/sleep.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include "hardware/rtc.h"
#include "hardware/rosc.h"
#include "hardware/structs/scb.h"
#include "hardware/sync.h"
#include "hardware/rtc.h"
#include "pico/util/datetime.h"
#include "pico/runtime_init.h"


DeepSleep::DeepSleep() {
	 storeClocks();

}

DeepSleep::~DeepSleep() {
	// TODO Auto-generated destructor stub
}

void DeepSleep::setRTC(DS3231 *rtc){
	pRTC = rtc;
}

void DeepSleep::gpio_callback(uint gpio, uint32_t events) {
	DeepSleep::singleton()->recover();

	//DEBUG
	//printf("GPIO Triggered Wake %d\n", gpio);
}

void DeepSleep::sleep(uint8_t wakePad){
	if (wakePad <= 28){
		gpio_init(wakePad);
		gpio_pull_up(wakePad);
		gpio_set_dir(wakePad, GPIO_IN);
		uint core = get_core_num();
		if (!xOwnGPIOCallbacks) {
			//Have callback function so just enable
			gpio_set_irq_enabled(
						wakePad,
					   GPIO_IRQ_EDGE_FALL |
					   GPIO_IRQ_EDGE_RISE,
					   true);
		} else {
	
			gpio_set_irq_enabled_with_callback(
					wakePad,
				   GPIO_IRQ_EDGE_FALL |
				   GPIO_IRQ_EDGE_RISE,
				   true,
				   DeepSleep::gpio_callback
				   );
		}
	}

	storeClocks();	// collect the latest clock configuration before going to sleep

	sleep_run_from_xosc();
	sleep_until_interupt();

	recover_from_sleep(scb_orig, clock0_orig, clock1_orig);


	if (wakePad <= 28){
		gpio_set_irq_enabled(
				wakePad,
			   GPIO_IRQ_EDGE_FALL |
			   GPIO_IRQ_EDGE_RISE,
			   false);
		gpio_disable_pulls(wakePad);
	}

}

void DeepSleep::rtcCB(void) {
	//gpio_put(5, true);

	DeepSleep::singleton()->recover();
	//DEBUG
	//printf("Int RTC Triggered Waked\n");
}

void DeepSleep::recover(){
	recover_from_sleep(scb_orig, clock0_orig, clock1_orig);
}


void DeepSleep::sleep(uint seconds, uint8_t wakePad){
	notifyObservers(seconds, false);

	if (!rtc_running()){
		rtc_init();
		datetime_t t = {
				.year  = 2020,
				.month = 06,
				.day   = 05,
				.dotw  = 5, // 0 is Sunday, so 5 is Friday
				.hour  = 15,
				.min   = 45,
				.sec   = 00
		};
		if(!rtc_set_datetime(&t)){
			printf("RTC Set Failed\n");
			uart_default_tx_wait_blocking();
		}
		//Wait for RTC to update
		sleep_ms(250);
	}

	datetime_t t;
	if (!rtc_get_datetime (&t)){
		printf("RTC Broken\n");
		uart_default_tx_wait_blocking();
	}
	//printf("Current Time %d:%d:%d \n", t.hour, t.min, t.sec);

    // Add the desired seconds to the current time
    uint total_seconds = t.sec + seconds;
    t.sec = total_seconds % 60;
    uint additional_minutes = total_seconds / 60;

    uint total_minutes = t.min + additional_minutes;
    t.min = total_minutes % 60;
    uint additional_hours = total_minutes / 60;

    t.hour = (t.hour + additional_hours) % 24;

    // Ignore fields that don't matter for the alarm
    t.year = -1;
    t.month = -1;
    t.day = -1;
    t.dotw = -1;

	rtc_set_alarm ( &t,  DeepSleep::rtcCB);

	sleep(wakePad);
	notifyObservers(seconds, true);
}

void DeepSleep::sleepMin(uint minutes){
	sleep(minutes * 60, 0xFF);
}

void DeepSleep::sleepSec(uint seconds){
	sleep(seconds, 0xFF);
}

void DeepSleep::recover_from_sleep(uint scb_orig, uint clock0_orig, uint clock1_orig){

    //Re-enable ring Oscillator control
    rosc_write(&rosc_hw->ctrl, ROSC_CTRL_ENABLE_LSB);
    //gpio_put(8, true); //DEBUG

    //reset procs back to default
    scb_hw->scr = scb_orig;
    clocks_hw->sleep_en0 = clock0_orig;
    clocks_hw->sleep_en1 = clock1_orig;

    //reset clocks
    clocks_init();
   	stdio_init_all();

	// re enable the LED

	return;
}

void DeepSleep::sleep_until_interupt( ) {
    // Turn off all clocks when in sleep mode except for RTC
	if (pRTC == NULL){
		clocks_hw->sleep_en0 =
				xClocks |
				CLOCKS_SLEEP_EN0_CLK_RTC_RTC_BITS;			//keep on the RTC clock on
	} else {
		clocks_hw->sleep_en0 = xClocks;
	}
	clocks_hw->sleep_en0 = 0x0;								// desable any other clocks
    clocks_hw->sleep_en1 = 0x0;								// desable any other clocks

    uint save = scb_hw->scr;					
    // Enable deep sleep at the proc
    scb_hw->scr = save | M0PLUS_SCR_SLEEPDEEP_BITS;		// Set the deep sleep bit

    // Go to sleep
    __wfi();			// Wait for interrupt
}


DeepSleep * DeepSleep::pSingleton  = NULL;
DeepSleep * DeepSleep::singleton(){
	if (pSingleton == NULL){
		pSingleton = new DeepSleep;
	}
	return pSingleton;
}

void DeepSleep::addObserver(DormantNotification *obs){
	xObservers.push_back(obs);
}

void DeepSleep::delObserver(DormantNotification *obs){
	xObservers.remove(obs);
}

void DeepSleep::notifyObservers(uint minutes, bool wake){
	for (auto itr = xObservers.begin();
	        itr != xObservers.end(); itr++) {
			if (!wake) {
				(*itr)->notifyDormant(minutes);
			} else {
				(*itr)->notifyWake(minutes);
			}
	    }
}

void DeepSleep::storeClocks(){
	  scb_orig = scb_hw->scr;
	  clock0_orig = clocks_hw->sleep_en0;
	  clock1_orig = clocks_hw->sleep_en1;
}


void DeepSleep::enablePWM(){
	xClocks = xClocks | CLOCKS_SLEEP_EN0_CLK_SYS_PWM_BITS;
}

void DeepSleep::enableRTC(){
	xClocks = xClocks |  CLOCKS_SLEEP_EN0_CLK_RTC_RTC_BITS;
}

void DeepSleep::enableJTAG(){
	xClocks = xClocks |  CLOCKS_SLEEP_EN0_CLK_SYS_JTAG_BITS;
}

void DeepSleep::enableUart0(){
	xClocks = xClocks |  CLOCKS_SLEEP_EN1_CLK_SYS_UART0_BITS;
}


void DeepSleep::enableUart1(){
	xClocks = xClocks |  CLOCKS_SLEEP_EN1_CLK_PERI_UART0_BITS;
}

void DeepSleep::enableTimer(){
	xClocks = xClocks |  CLOCKS_SLEEP_EN1_CLK_SYS_TIMER_BITS;
}

void DeepSleep::enableUSB(){
	xClocks = xClocks |  CLOCKS_ENABLED0_CLK_SYS_PLL_USB_BITS;
}

void DeepSleep::enablePIO0(){
	xClocks = xClocks |  CLOCKS_ENABLED0_CLK_SYS_PADS_BITS;
}

void DeepSleep::enablePIO1(){
	xClocks = xClocks |  CLOCKS_ENABLED0_CLK_SYS_PIO1_BITS;
}


void DeepSleep::enableDMA(){
	xClocks = xClocks |  CLOCKS_ENABLED0_CLK_SYS_DMA_BITS;
}

void DeepSleep::setOwnGPIOCallbacks(bool on){
	xOwnGPIOCallbacks = on;
}

