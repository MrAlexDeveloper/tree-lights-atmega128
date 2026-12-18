//
// Project: ATmega128 51-LED Xmas Tree Lights
// Author: Lekhtin / github:UncleAlexDev / AK
// Copyright (c) 2026
// Dual Licensed:
// 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
// 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
// Contact: avl.mail.post@gmail.com
//

///// #ifndef __AVR_ATmega128__
///// #define __AVR_ATmega128__
///// #endif

#define F_CPU 8000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#define PWM_LEVELS 64
#define STAR_MASK  (1 << PORTG4)

static const uint8_t gamma_red[32] = {
    0, 1, 1, 1, 1, 2, 2, 3,
    3, 4, 5, 6, 7, 9, 11, 13,
    15, 17, 20, 23, 26, 29, 32, 36,
    40, 44, 48, 52, 56, 60, 62, 64
};

static volatile uint8_t pwm_buf[2][PWM_LEVELS] = {0};
static volatile uint8_t active_buf = 0;

//---------------------------------------------------------
static void init_hardware(void)
{
    DDRG = 0x10;
    PORTG = 0x00;

    // Timer0: CTC, предделитель 8 (1 тик = 1 мкс), прерывание каждые 64 мкс (~244 Гц ШИМ)
    TCCR0 = (1 << WGM01) | (1 << CS01);
    OCR0 = 63;
    TIMSK |= (1 << OCIE0);
    sei();
}

//---------------------------------------------------------
ISR(TIMER0_COMP_vect)
{
    static uint8_t tick = 0;
    PORTG = pwm_buf[active_buf][tick];

    if (++tick >= PWM_LEVELS) {
        tick = 0;
    }
}

//---------------------------------------------------------
static void render_star(uint8_t brightness)
{
    const uint8_t back_buf = active_buf ^ 1;
    const uint8_t s_br = gamma_red[brightness & 0x1F];

    for (uint8_t t = 0; t < PWM_LEVELS; t++) {
        pwm_buf[back_buf][t] = (t < s_br) ? STAR_MASK : 0;
    }

    active_buf = back_buf;
}

//---------------------------------------------------------
int main(void)
{
    init_hardware();

    while (1) {

        render_star(31);
        _delay_ms(300);

        render_star(0);
        _delay_ms(300);

        render_star(31);
        _delay_ms(300);

        render_star(0);
        _delay_ms(500);

        // Плавное включение (1 сек)
        for (uint8_t b = 0; b <= 31; b++) {
            render_star(b);
            _delay_ms(32);
        }

        _delay_ms(1000);

        // Плавное гашение (1 сек)
        for (int8_t b = 31; b >= 0; b--) {
            render_star((uint8_t)b);
            _delay_ms(32);
        }

    }
}
