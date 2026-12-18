//
// Project: ATmega128 51-LED Xmas Tree Lights
// Author: Lekhtin / github:UncleAlexDev / AK
// Copyright (c) 2026
// Dual Licensed:
// 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
// 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
// Contact: avl.mail.post@gmail.com
//

#ifndef __AVR_ATmega128A__
#define __AVR_ATmega128A__
#endif

#define F_CPU 8000000UL

enum
{
    DELAY_FLASH   = 150,
    DELAY_BETWEEN = 150,
    DELAY_PAUSE   = 1000 - DELAY_FLASH - DELAY_BETWEEN,
};

#include <avr/io.h>
#include <util/delay.h>

int main(void)
{
    DDRG = 0x10;
    PORTG = 0x00;

    while (1)
    {
        PORTG = 0x10;
        _delay_ms(DELAY_FLASH);

        PORTG = 0x00;
        _delay_ms(DELAY_BETWEEN);

        PORTG = 0x10;
        _delay_ms(DELAY_FLASH);

        PORTG = 0x00;
        _delay_ms(DELAY_PAUSE);

    }
}
