#include "msp.h"
#include <stdint.h>


// Simple busy-wait delay (used for debounce)
static void delay_cycles(volatile uint32_t n) {
    while (n--) { __NOP(); }
}

volatile uint8_t which_led = 0;   
volatile uint8_t rgb_state = 0; 
int main(void) {
    // watchdog off
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;

    const uint8_t P1_BTN_MASK = (BIT1 | BIT4);        // P1.1 (SW1), P1.4 (SW2)
    const uint8_t P1_RED_MASK = BIT0;                 // P1.0 (RED LED)
    const uint8_t P2_RGB_MASK = (BIT0 | BIT1 | BIT2); // P2.0/1/2 (RGB)

    // function = GPIO (clear SEL0/SEL1)
    P1->SEL0 &= ~(P1_BTN_MASK | P1_RED_MASK);
    P1->SEL1 &= ~(P1_BTN_MASK | P1_RED_MASK);
    P2->SEL0 &= ~P2_RGB_MASK;
    P2->SEL1 &= ~P2_RGB_MASK;

    // directions
    P1->DIR &= ~P1_BTN_MASK;  
    P1->DIR |=  P1_RED_MASK;  
    P2->DIR |=  P2_RGB_MASK;  

    //  pull-ups
    P1->REN |= P1_BTN_MASK; 
    P1->OUT |= P1_BTN_MASK; 

    // initialize LED outputs
    P1->OUT &= ~P1_RED_MASK;  
    P2->OUT &= ~P2_RGB_MASK;  

    for (;;) {
        // 1) Wait for any button press
        while ( (P1->IN & P1_BTN_MASK) == P1_BTN_MASK ) {
        }

        delay_cycles(30000);

        uint8_t p1_now = P1->IN;

        // active-low
        uint8_t sw1_pressed = ((p1_now & BIT1) == 0); // P1.1
        uint8_t sw2_pressed = ((p1_now & BIT4) == 0); // P1.4

        if (sw1_pressed) {
            // --- Button 1: select LED group ---
            which_led ^= 1u;

            P1->OUT &= ~P1_RED_MASK; 
            P2->OUT &= ~P2_RGB_MASK;  

            // wait-for-release
            while ( (P1->IN & BIT1) == 0 ) {}
        }
        else if (sw2_pressed) {
            // --- Button 2: act on selected group ---
            if (which_led == 0u) {
                // RED selected: 
                P1->OUT ^= P1_RED_MASK;
            } else {
                // RGB selected: 
                P2->OUT &= ~P2_RGB_MASK;                       
                P2->OUT |=  (rgb_state & P2_RGB_MASK);   
                rgb_state = (rgb_state + 1u) & 0x07u;            

            while ( (P1->IN & BIT4) == 0 ) { }
        }
        // else: debounce false positive -> ignore and continue
    }
}
