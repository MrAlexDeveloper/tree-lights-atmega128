//
// Project: ATmega128 51-LED Xmas Tree Lights
// Author: Lekhtin / github:UncleAlexDev / AK
// Copyright (c) 2026
// Dual Licensed:
// 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
// 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
// Contact: avl.mail.post@gmail.com
//

#include <stdlib.h>

#ifndef __AVR_ATmega128__
#define __AVR_ATmega128__
#endif

#ifndef F_CPU
#define F_CPU 8000000UL
#endif

#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/io.h>

//---------------------------------------------------------
#define EEPROM_MAGIC 0xA5

typedef enum mode_t
{
    TREE_LIGHTS_MODE = 0,
    TEST_MODE1,
    TEST_LINE1,
    TEST_LINE2,
    TEST_LINE3,
    TEST_LINE4,
    TEST_LINE5,
    TEST_LAST,
} mode_t;

typedef struct eeprom_t
{
    uint8_t magic;
    uint8_t mode;
} eeprom_t;

static eeprom_t EEMEM nv_eeprom = {.magic = EEPROM_MAGIC, .mode = TREE_LIGHTS_MODE};

//---------------------------------------------------------
#define LEVELS 5
#define LEDS_PER_LEVEL 10
#define PWM_LEVELS 64 // 64 physical PWM steps

enum
{
    P_A = 0,
    P_B,
    P_C,
    P_D,
    P_E,
    P_F,
    P_G
};

typedef struct
{
    uint8_t port_idx;
    uint8_t bit;
} FastPin;

//---------------------------------------------------------
#if 0
// Pin mapping for 50 tree LEDs (5 levels x 10 LEDs)
// sequential placement of LEDs
static const FastPin led_map[LEVELS][LEDS_PER_LEVEL] = {
    // Level 0 (top) Orange
    {{P_A, 0}, {P_A, 1}, {P_A, 2}, {P_A, 3}, {P_A, 4}, {P_A, 5}, {P_A, 6}, {P_A, 7}, {P_C, 0}, {P_C, 1}},

    // Level 1 Yellow
    {{P_C, 2}, {P_C, 3}, {P_C, 4}, {P_C, 5}, {P_C, 6}, {P_C, 7}, {P_D, 0}, {P_D, 1}, {P_D, 2}, {P_D, 3}},

    // Level 2 Green
    {{P_D, 4}, {P_D, 5}, {P_D, 6}, {P_D, 7}, {P_E, 1}, {P_E, 2}, {P_E, 3}, {P_E, 4}, {P_E, 5}, {P_E, 6}},

    // Level 3 IceBlue
    {{P_B, 0}, {P_B, 2}, {P_B, 3}, {P_B, 4}, {P_B, 5}, {P_B, 6}, {P_B, 7}, {P_G, 2}, {P_G, 3}, {P_E, 7}},

    // Level 4 Blue
    {{P_F, 0}, {P_F, 1}, {P_F, 2}, {P_F, 3}, {P_F, 4}, {P_F, 5}, {P_F, 6}, {P_F, 7}, {P_G, 0}, {P_G, 1}}};
#endif

//---------------------------------------------------------
#if 1
// Test sample of lights

static const FastPin led_map[LEVELS][LEDS_PER_LEVEL] = {
// Level 0 (top) Orange
{{P_A, 0}, {P_A, 1}, {P_A, 2}, {P_A, 3}, {P_A, 4}, {P_A, 5}, {P_A, 6}, {P_A, 7}, {P_C, 0}, {P_C, 1}},

// Level 1 Yellow
  {{P_C, 2}, {P_C, 4}, {P_C, 3}, {P_D, 3}, {P_D, 2}, {P_D, 1}, {P_D, 0}, {P_C, 7}, {P_C, 6}, {P_C, 5}},

// Level 2 Green
{{P_D, 4}, {P_D, 5}, {P_D, 6}, {P_D, 7}, {P_E, 1}, {P_E, 2}, {P_E, 3}, {P_E, 4}, {P_E, 5}, {P_E, 6}},

// Level 3 IceBlue
{{P_B, 0}, {P_B, 2}, {P_B, 3}, {P_B, 4}, {P_B, 5}, {P_B, 6}, {P_B, 7}, {P_G, 2}, {P_G, 3}, {P_E, 7}},

// Level 4 Blue
{{P_F, 0}, {P_F, 1}, {P_F, 2}, {P_F, 3}, {P_F, 4}, {P_F, 5}, {P_F, 6}, {P_F, 7}, {P_G, 0}, {P_G, 1}}};
#endif

//---------------------------------------------------------
// Pin for the Red Star (51st LED): PG4
static const FastPin star_pin = {.port_idx = P_G, .bit = 4};

//---------------------------------------------------------
// Gamma correction LUT for main tree LEDs (input 0..31 -> output 0..64)
static const uint8_t gamma_tree[32] = {0,  1,  1,  1,  2,  2,  3,  4,  5,  6,  7,  9,  10, 12, 14, 16,
                                       18, 20, 23, 25, 28, 31, 34, 38, 41, 45, 49, 53, 57, 60, 62, 64};

//---------------------------------------------------------
// Gamma correction LUT for the Red Star (softer low-end response)
static const uint8_t gamma_red[32] = {0,  1,  1,  1,  1,  2,  2,  3,  3,  4,  5,  6,  7,  9,  11, 13,
                                      15, 17, 20, 23, 26, 29, 32, 36, 40, 44, 48, 52, 56, 60, 62, 64};

//---------------------------------------------------------
// Precomputed sine-like wave (0..30) for smooth Star breathing without float math
static const uint8_t breath_lut[32] = {15, 18, 21, 24, 26, 28, 29, 30, 30, 29, 28, 26, 24, 21, 18, 15,
                                       12, 9,  6,  4,  2,  1,  0,  0,  1,  2,  4,  6,  9,  12, 14, 15};

//---------------------------------------------------------
// Logical brightness buffer (0..31)
static uint8_t tree[LEVELS][LEDS_PER_LEVEL] = {0};
static uint8_t star = 0;

//---------------------------------------------------------
// Double buffer for PWM ISR: [2 buffers][64 steps][7 ports]
static volatile uint8_t pwm_buf[2][PWM_LEVELS][7] = {0};
static volatile uint8_t active_buf = 0;
static volatile uint32_t sys_millis = 0;

//---------------------------------------------------------
typedef struct
{
    uint8_t current_effect;
    uint8_t auto_mode;
    uint16_t step;
    uint32_t last_tick_ms;
    uint16_t step_delay_ms;
} EffectEngine;

//---------------------------------------------------------
// Fast 51-channel PWM Interrupt
ISR(TIMER0_COMP_vect)
{
    static uint8_t tick = 0;
    const uint8_t buf = active_buf;

    PORTA = pwm_buf[buf][tick][P_A];
    PORTB = (pwm_buf[buf][tick][P_B] & 0xFD) | 0x02; // PB1 (0x02) ignored
    PORTC = pwm_buf[buf][tick][P_C];
    PORTD = pwm_buf[buf][tick][P_D];
    PORTE = (pwm_buf[buf][tick][P_E] & 0xFE) | 0x01; // PE0 (0x01) ignored
    PORTF = pwm_buf[buf][tick][P_F];
    PORTG = pwm_buf[buf][tick][P_G] & 0x1F;

    tick++;
    if (tick >= PWM_LEVELS)
        tick = 0;
}

//---------------------------------------------------------
// 1 ms non-blocking system clock
ISR(TIMER1_COMPA_vect)
{
    sys_millis++;
}

//---------------------------------------------------------
// Thread-safe read of sys_millis
static uint32_t millis(void)
{
    uint32_t m;
    uint8_t sreg = SREG;
    cli();
    m = sys_millis;
    SREG = sreg;
    return m;
}

//---------------------------------------------------------
static void init_hardware(void)
{
    // Disable JTAG so PF4..PF7 work as standard GPIO
    MCUCSR |= (1 << JTD);
    MCUCSR |= (1 << JTD);

    // Configure 51 LED pins as outputs
    DDRA = 0xFF;
    DDRB = 0xFD; // 0b11111101 — PB1 input (reserved)
    DDRC = 0xFF;
    DDRD = 0xFF;
    DDRE = 0xFE; // 0b11111110 — PE0 input (reserved)
    DDRF = 0xFF;
    DDRG = 0x1F; // 0b00011111 — PG0..PG3 (tree) + PG4 (star)

    PORTA = 0x00;
    PORTB = 0x00;
    PORTC = 0x00;
    PORTD = 0x00;
    PORTE = 0x00;
    PORTF = 0x00;
    PORTG = 0x00;

    // Timer0: Software PWM (CTC mode, prescaler 8 -> 1 tick = 1 us @ 8MHz)
    // Interrupt every 64 us -> PWM frequency = 8,000,000 / (8 * 64 * 64) = 244.14 Hz
    TCCR0 = (1 << WGM01) | (1 << CS01);
    OCR0 = 63;

    // Timer1: 1 ms system tick (CTC mode, prescaler 64 -> 1 tick = 8 us)
    // 125 ticks * 8 us = 1000 us = 1 ms
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
    OCR1A = 124;

    // Enable Timer0 Compare and Timer1 Compare A interrupts
    TIMSK |= (1 << OCIE0) | (1 << OCIE1A);

    sei();
}

//---------------------------------------------------------
// Fast double-buffered renderer
static void render(void)
{
    const uint8_t back_buf = active_buf ^ 1;
    uint8_t pin_pwm[7][8] = {0};
    uint8_t current_masks[7] = {0};

    // Map tree LEDs through gamma_tree LUT
    for (uint8_t l = 0; l < LEVELS; l++) {
        for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
            uint8_t val = tree[l][p];
            if (val > 0) {
                if (val > 31)
                    val = 31;
                const uint8_t br = gamma_tree[val];
                const uint8_t p_idx = led_map[l][p].port_idx;
                const uint8_t bit = led_map[l][p].bit;

                pin_pwm[p_idx][bit] = br;
                current_masks[p_idx] |= (1 << bit);
            }
        }
    }

    // Map Red Star through gamma_red LUT
    if (star > 0) {
        const uint8_t s_val = (star > 31) ? 31 : star;
        const uint8_t s_br = gamma_red[s_val];
        pin_pwm[star_pin.port_idx][star_pin.bit] = s_br;
        current_masks[star_pin.port_idx] |= (1 << star_pin.bit);
    }

    // Sweep across 64 PWM steps
    for (uint8_t t = 0; t < PWM_LEVELS; t++) {
        for (uint8_t port = 0; port < 7; port++) {
            pwm_buf[back_buf][t][port] = current_masks[port];
        }

        const uint8_t next_t = t + 1;
        for (uint8_t port = 0; port < 7; port++) {
            if (current_masks[port] == 0)
                continue;
            for (uint8_t bit = 0; bit < 8; bit++) {
                if (pin_pwm[port][bit] == next_t) {
                    current_masks[port] &= ~(1 << bit);
                }
            }
        }
    }

    // Atomic buffer swap
    active_buf = back_buf;
}

//---------------------------------------------------------
static void clear_all(void)
{
    for (uint8_t l = 0; l < LEVELS; l++) {
        for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
            tree[l][p] = 0;
        }
    }
    star = 0;
}

//---------------------------------------------------------
static void fill_level(const uint8_t level, const uint8_t brightness)
{
    if (level >= LEVELS)
        return;
    for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
        tree[level][p] = brightness;
    }
}

//---------------------------------------------------------
static void fill_tree(const uint8_t brightness)
{
    for (uint8_t l = 0; l < LEVELS; l++) {
        fill_level(l, brightness);
    }
}

//---------------------------------------------------------
static void fade_tree(const uint8_t amount)
{
    for (uint8_t l = 0; l < LEVELS; l++) {
        for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
            if (tree[l][p] > amount)
                tree[l][p] -= amount;
            else
                tree[l][p] = 0;
        }
    }
}

//---------------------------------------------------------
static void update_effects(EffectEngine *eng)
{
    const uint32_t now = millis();
    if ((now - eng->last_tick_ms) < eng->step_delay_ms) {
        return; // Not time for next frame yet
    }
    eng->last_tick_ms = now;

    const uint16_t s = eng->step;
    uint16_t max_steps = 100;

    switch (eng->current_effect) {
        case 1:
        {
            // Smooth Twinkle (Fireflies) + Breathing Red Star
            fade_tree(1);
            if ((s % 2) == 0) {
                tree[random() % LEVELS][random() % LEDS_PER_LEVEL] = 31;
            }
            star = 1 + breath_lut[(s >> 1) & 31];
            eng->step_delay_ms = 30;
            max_steps = 220;
            break;
        }
        case 2:
        {
            // Velvet Chessboard
            const uint8_t phase = (s / 32) % 2;
            const uint8_t br = (phase == 0) ? (s % 32) : (31 - (s % 32));
            for (uint8_t l = 0; l < LEVELS; l++) {
                for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
                    tree[l][p] = (((l + p) % 2) == 0) ? br : (31 - br);
                }
            }
            star = br;
            eng->step_delay_ms = 25;
            max_steps = 192;
            break;
        }
        case 3:
        {
            // Level Comets
            fade_tree(6);
            const uint8_t pos = s % LEDS_PER_LEVEL;
            for (uint8_t l = 0; l < LEVELS; l++) {
                tree[l][pos] = 31;
            }
            star = (pos < 5) ? (pos * 6) : ((9 - pos) * 6);
            eng->step_delay_ms = 60;
            max_steps = 80;
            break;
        }
        case 4:
        {
            // Counter-Rotating Waves
            fade_tree(7);
            for (uint8_t l = 0; l < LEVELS; l++) {
                const uint8_t pos = ((l % 2) == 0) ? (s % 10) : (9 - (s % 10));
                tree[l][pos] = 31;
            }
            star = ((s % 4) < 2) ? 31 : 6;
            eng->step_delay_ms = 65;
            max_steps = 80;
            break;
        }
        case 5:
        {
            // Spiral Climb -> Star Climax
            if (s < 50) {
                fade_tree(4);
                tree[s / 10][s % 10] = 31;
                star = 4;
                eng->step_delay_ms = 38;
            } else if (s < 58) {
                fade_tree(4);
                eng->step_delay_ms = 38;
            } else if (s < 90) {
                const uint8_t b = (uint8_t)(s - 58);
                star = b;
                fill_tree(b);
                eng->step_delay_ms = 20;
            } else {
                fade_tree(2);
                star = (star > 2) ? (star - 2) : 0;
                eng->step_delay_ms = 25;
            }
            max_steps = 110;
            break;
        }
        case 6:
        {
            // Waterfall / Snowfall
            for (uint8_t l = 0; l < LEVELS - 1; l++) {
                for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
                    tree[l][p] = (tree[l + 1][p] > 3) ? (tree[l + 1][p] - 3) : 0;
                }
            }
            for (uint8_t p = 0; p < LEDS_PER_LEVEL; p++) {
                tree[4][p] = (tree[4][p] > 10) ? (tree[4][p] - 10) : 0;
            }
            if ((s % 2) == 0) {
                tree[4][random() % LEDS_PER_LEVEL] = 31;
            }
            star = 12 + (s % 18);
            eng->step_delay_ms = 75;
            max_steps = 80;
            break;
        }
        case 7:
        {
            // Vertical Radar
            fade_tree(6);
            const uint8_t col = s % LEDS_PER_LEVEL;
            for (uint8_t l = 0; l < LEVELS; l++) {
                tree[l][col] = 31;
            }
            star = 31;
            eng->step_delay_ms = 65;
            max_steps = 80;
            break;
        }
        case 8:
        {
            // Bottom-Up Fill
            const uint16_t cell_idx = s / 5;
            const uint16_t drop_phase = s % 5;
            if (cell_idx < 50) {
                const int8_t t_lvl = (int8_t)(cell_idx / 10);
                const uint8_t t_pos = (uint8_t)(cell_idx % 10);
                const int8_t drop_lvl = (int8_t)((int8_t)4 - (int8_t)drop_phase);
                if (drop_lvl >= t_lvl) {
                    if (drop_lvl < 4)
                        tree[drop_lvl + 1][t_pos] = 0;
                    tree[drop_lvl][t_pos] = 31;
                }
                star = (uint8_t)((cell_idx * 15) / 50);
                eng->step_delay_ms = 22;
            } else {
                const uint16_t extra = s - 250;
                star = ((15 + extra) > 31) ? 31 : (uint8_t)(15 + extra);
                eng->step_delay_ms = 30;
            }
            max_steps = 280;
            break;
        }
        default:
            break;
    }
    // Update PWM double buffer after modifying tree/star
    render();
    eng->step++;
    if (eng->step >= max_steps) {
        eng->step = 0;
        if (eng->auto_mode) {
            eng->current_effect = (eng->current_effect % 8) + 1;
            clear_all();
        }
    }
}

//---------------------------------------------------------
static void Christmas_Tree_Light(void)
{
    EffectEngine engine = {.current_effect = 1, .auto_mode = 1, .step = 0, .last_tick_ms = 0, .step_delay_ms = 30};
    while (1) {
        update_effects(&engine);
    }
}

//---------------------------------------------------------
// Test 1: Heartbeat double-blink on the Red Star (repeats `cycles` times)
static void test_helloworld(const uint8_t cycles)
{
    EffectEngine eng = {0};
    const uint16_t total_steps = (uint16_t)cycles * 4;

    while (eng.step < total_steps) {
        const uint32_t now = millis();
        if ((now - eng.last_tick_ms) < eng.step_delay_ms) {
            continue;
        }
        eng.last_tick_ms = now;

        clear_all();
        switch (eng.step % 4) {
            case 0:
                star = 31;
                eng.step_delay_ms = 100;
                break;
            case 1:
                star = 0;
                eng.step_delay_ms = 100;
                break;
            case 2:
                star = 31;
                eng.step_delay_ms = 100;
                break;
            case 3:
            default:
                star = 0;
                eng.step_delay_ms = 500;
                break;
        }

        render();
        eng.step++;
    }
}

//---------------------------------------------------------
// Test 2: Smooth Star breathing cycle
static void test_star_fade_in_out(const uint8_t cycles)
{
    EffectEngine eng = {0};
    const uint16_t total_steps = (uint16_t)cycles * 32;

    while (eng.step < total_steps) {
        const uint32_t now = millis();
        if ((now - eng.last_tick_ms) < eng.step_delay_ms) {
            continue;
        }
        eng.last_tick_ms = now;

        clear_all();
        // Start from index 22 (brightness 0) -> rise to 30 -> fall back to 0
        star = breath_lut[(eng.step + 22) & 31];
        eng.step_delay_ms = 60; // 32 * 60 ms ≈ 1.92 sec per breath

        render();
        eng.step++;
    }
}

//---------------------------------------------------------
// Test 3: Sequential hardware verification of Star, Levels 0..4, All-On, All-Off
static void test_led_rows(const uint8_t cycles)
{
    EffectEngine eng = {0};
    const uint16_t total_steps = (uint16_t)cycles * 7;

    while (eng.step < total_steps) {
        const uint32_t now = millis();
        if ((now - eng.last_tick_ms) < eng.step_delay_ms) {
            continue;
        }
        eng.last_tick_ms = now;

        clear_all();
        eng.step_delay_ms = 600;

        switch (eng.step % 8) {
            case 0: // Level 0 (Top - Orange)
                fill_level(0, 31);
                break;
            case 1: // Level 1 (Yellow)
                fill_level(1, 31);
                break;
            case 2: // Level 2 (Green)
                fill_level(2, 31);
                break;
            case 3: // Level 3 (IceBlue)
                fill_level(3, 31);
                break;
            case 4: // Level 4 (Bottom - Blue)
                fill_level(4, 31);
                break;
            case 5: // All 51 LEDs ON (full power & pin check)
                fill_tree(31);
                star = 31;
                eng.step_delay_ms = 800;
                break;
            case 6: // All 51 LEDs OFF
            default:
                eng.step_delay_ms = 600;
                break;
        }

        render();
        eng.step++;
    }
}

//---------------------------------------------------------
// Test 4: Sequential verification of every single LED (50 tree LEDs + Red Star)
static void test_each_rows_each_led(const uint16_t msec)
{
    EffectEngine eng = {0};
    const uint16_t total_leds = (LEVELS * LEDS_PER_LEVEL) + 1; // 50 + 1 star

    while (eng.step < total_leds) {
        const uint32_t now = millis();
        if ((now - eng.last_tick_ms) < eng.step_delay_ms) {
            continue;
        }
        eng.last_tick_ms = now;
        eng.step_delay_ms = msec;

        clear_all();

        if (eng.step < (LEVELS * LEDS_PER_LEVEL)) {
            const uint8_t lvl = eng.step / LEDS_PER_LEVEL;
            const uint8_t pos = eng.step % LEDS_PER_LEVEL;
            tree[lvl][pos] = 31;
        } else {
            star = 31;
        }

        render();
        eng.step++;
    }

    // Wait for the last LED (star) to stop glowing before exiting.
    const uint32_t end_start = millis();
    while ((millis() - end_start) < msec) {}
}

//---------------------------------------------------------
// Test 5: Sequential verification of a single row (row: 1..LEVELS)
// - LED 0 lights up for 2 * msec
// - LEDs 1..9 light up for msec each
// - Entire row lights up for msec at the end
static void test_rows(const uint8_t row, const uint16_t msec)
{
    if (row == 0 || row > LEVELS) {
        return;
    }

    const uint8_t lvl = row - 1;
    EffectEngine eng = {0};

    // Шаги 0..9: поочерёдно светодиоды, шаг 10: вся линия, шаг 11: выход из цикла
    while (eng.step <= (LEDS_PER_LEVEL + 1)) {
        const uint32_t now = millis();
        if ((now - eng.last_tick_ms) < eng.step_delay_ms) {
            continue;
        }
        eng.last_tick_ms = now;

        if (eng.step > LEDS_PER_LEVEL) {
            break; // Задержка для всей линии завершена, выходим
        }

        clear_all();

        if (eng.step < LEDS_PER_LEVEL) {
            tree[lvl][eng.step] = 31;
            eng.step_delay_ms = (eng.step == 0) ? (uint16_t)(msec * 2) : msec;
        } else {
            // Финальный шаг (eng.step == LEDS_PER_LEVEL): зажигаем всю линию
            fill_level(lvl, 31);
            eng.step_delay_ms = msec;
        }

        render();
        eng.step++;
    }
}

//---------------------------------------------------------
static void read_eeprom(eeprom_t *dst)
{
    eeprom_read_block(dst, &nv_eeprom, sizeof(eeprom_t));

    // Если EEPROM пуста (0xFF) или данные повреждены — сбрасываем в режим по умолчанию
    if (dst->magic != EEPROM_MAGIC || dst->mode > TEST_LAST) {
        dst->magic = EEPROM_MAGIC;
        dst->mode = TREE_LIGHTS_MODE;
    }
}

//---------------------------------------------------------
static void write_eeprom(const eeprom_t *data)
{
    const eeprom_t eeprom = {.magic = EEPROM_MAGIC, .mode = data->mode};
    eeprom_update_block(&eeprom, &nv_eeprom, sizeof(eeprom_t));
}

//---------------------------------------------------------
int main(void)
{
    init_hardware();

    eeprom_t eeprom;
    read_eeprom(&eeprom);
    const mode_t mode = (mode_t)eeprom.mode;

    eeprom.mode++;
    if (eeprom.mode == TEST_LAST) {
        eeprom.mode = TREE_LIGHTS_MODE;
    }
    write_eeprom(&eeprom);

    if (mode == TREE_LIGHTS_MODE) {
        Christmas_Tree_Light();

    } else if (mode == TEST_MODE1) {
        while (1) {
            test_helloworld(1);
            test_star_fade_in_out(1);
            test_led_rows(1);
        }
    } else if (mode >= TEST_LINE1 && mode <= TEST_LINE5) {
        while (1) {
            test_rows(mode - TEST_LINE1 + 1, 500); // ms for each led
        }
    } else if (mode >= TEST_LAST) {
        while (1) {
            test_each_rows_each_led(500); // ms for each led
        }
    }

    return 0;
}
