#include "msp.h"

static void delay_cycles(volatile uint32_t n) { while (n--) { __NOP(); } }

volatile uint8_t which_led = 0;   // 0 = RED, 1 = RGB
volatile uint8_t rgb_state = 0;   // 0..7

static void timerA0_init(void) {
    TA0CTL  = TASSEL__ACLK | ID__8 | MC__STOP;
    TA0EX0  = TAIDEX_7;
    TA0CCR0 = 2048 - 1;
    TA0CCTL0 = CCIE;
    NVIC->ISER[0] = 1u << (TA0_0_IRQn & 31);
    TA0CTL |= MC__UP;
}

int main(void) {
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;

    const uint8_t P1_BTN_MASK = BIT1 | BIT4;
    const uint8_t P1_RED_MASK = BIT0;
    const uint8_t P2_RGB_MASK = BIT0 | BIT1 | BIT2;

    P1->SEL0 &= ~(P1_BTN_MASK | P1_RED_MASK);
    P1->SEL1 &= ~(P1_BTN_MASK | P1_RED_MASK);
    P2->SEL0 &= ~P2_RGB_MASK;
    P2->SEL1 &= ~P2_RGB_MASK;

    P1->DIR &= ~P1_BTN_MASK;
    P1->DIR |=  P1_RED_MASK;
    P2->DIR |=  P2_RGB_MASK;

    P1->REN |= P1_BTN_MASK;
    P1->OUT |= P1_BTN_MASK;

    P1->OUT &= ~P1_RED_MASK;
    P2->OUT &= ~P2_RGB_MASK;

    timerA0_init();
    __enable_irq();

    for (;;) {
        while ( (P1->IN & P1_BTN_MASK) == P1_BTN_MASK );
        delay_cycles(30000);

        uint8_t p = P1->IN;
        uint8_t sw1 = !(p & BIT1);
        uint8_t sw2 = !(p & BIT4);

        if (sw1) {
            which_led ^= 1u;
            P1->OUT &= ~P1_RED_MASK;
            P2->OUT &= ~P2_RGB_MASK;
            while (!(P1->IN & BIT1));
        } else if (sw2) {
            if (which_led == 0u)
                P1->OUT ^= P1_RED_MASK;
            else {
                P2->OUT &= ~P2_RGB_MASK;
                P2->OUT |=  rgb_state & P2_RGB_MASK;
                rgb_state = (rgb_state + 1u) & 0x07u;
            }
            while (!(P1->IN & BIT4));
        }
    }
}

void TA0_0_IRQHandler(void) {
    if (TA0CCTL0 & CCIFG) {
        TA0CCTL0 &= ~CCIFG;
        const uint8_t P1_RED_MASK = BIT0;
        const uint8_t P2_RGB_MASK = BIT0 | BIT1 | BIT2;

        if (which_led == 0u)
            P1->OUT ^= P1_RED_MASK;
        else {
            P2->OUT &= ~P2_RGB_MASK;
            P2->OUT |=  rgb_state & P2_RGB_MASK;
            rgb_state = (rgb_state + 1u) & 0x07u;
        }
    }
}
