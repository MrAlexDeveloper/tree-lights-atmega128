//
// Project: ATmega128 51-LED Xmas Tree Lights
// Author: Lekhtin / UncleAlexDev / AK
// Copyright (c) 2026
// Dual Licensed:
// 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
// 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
// Contact: avl.mail.post@gmail.com
//

// Внутренний RC-генератор 8 МГц (Low Fuse = 0xE4)
#define F_CPU 8000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdlib.h>

#define PWM_LEVELS 64 // 64 физических шага ШИМ

enum { P_A = 0, P_B, P_C, P_D, P_E, P_F, P_G };

typedef struct {
    uint8_t port_idx;
    uint8_t bit;
} FastPin;

// Карта подключения 50 светодиодов елки (5 уровней по 10 диодов)
// Поправьте порты и биты под вашу реальную разводку
const FastPin led_map[ 5 ][ 10 ] = {
    // Уровень 0 (нижний): PA0..PA7, PB0..PB1
    { {P_A,0}, {P_A,1}, {P_A,2}, {P_A,3}, {P_A,4}, {P_A,5}, {P_A,6}, {P_A,7}, {P_B,0}, {P_B,1} },
    // Уровень 1: PB2..PB7, PC0..PC3
    { {P_B,2}, {P_B,3}, {P_B,4}, {P_B,5}, {P_B,6}, {P_B,7}, {P_C,0}, {P_C,1}, {P_C,2}, {P_C,3} },
    // Уровень 2: PC4..PC7, PD0..PD5
    { {P_C,4}, {P_C,5}, {P_C,6}, {P_C,7}, {P_D,0}, {P_D,1}, {P_D,2}, {P_D,3}, {P_D,4}, {P_D,5} },
    // Уровень 3: PD6..PD7, PE0..PE7
    { {P_D,6}, {P_D,7}, {P_E,0}, {P_E,1}, {P_E,2}, {P_E,3}, {P_E,4}, {P_E,5}, {P_E,6}, {P_E,7} },
    // Уровень 4 (верхний): PF0..PF7, PG0..PG1
    { {P_F,0}, {P_F,1}, {P_F,2}, {P_F,3}, {P_F,4}, {P_F,5}, {P_F,6}, {P_F,7}, {P_G,0}, {P_G,1} }
};

// Пин красной Звезды (51-й светодиод): PG2
const FastPin star_pin = {P_G, 2};

// Гамма-таблица для основных диодов елки (вход 0..31 -> выход 0..64)
const uint8_t gamma_tree[ 32 ] = {
     0,  1,  1,  1,  2,  2,  3,  4,
     5,  6,  7,  9, 10, 12, 14, 16,
    18, 20, 23, 25, 28, 31, 34, 38,
    41, 45, 49, 53, 57, 60, 62, 64
};

// Специальная гамма-таблица для красной Звезды (более мягкий старт на малых токах)
const uint8_t gamma_red[ 32 ] = {
     0,  1,  1,  1,  1,  2,  2,  3,
     3,  4,  5,  6,  7,  9, 11, 13,
    15, 17, 20, 23, 26, 29, 32, 36,
    40, 44, 48, 52, 56, 60, 62, 64
};

// Логический буфер эффектов (яркость 0..31)
uint8_t tree[ 5 ][ 10 ] = {0};
uint8_t star = 0;

// Двойной буфер ШИМ: [ 2 буфера ][ 64 шага ][ 7 портов ]
volatile uint8_t pwm_buf[ 2 ][ PWM_LEVELS ][ 7 ] = {0};
volatile uint8_t active_buf = 0; // Индекс буфера, который сейчас читает таймер

void init_hardware(void) {
    // Отключаем JTAG, чтобы работали пины PF4..PF7 (двойная запись за 4 такта)
    MCUCSR |= (1 << JTD);
    MCUCSR |= (1 << JTD);

    // Настраиваем все порты на выход
    DDRA = 0xFF; DDRB = 0xFF; DDRC = 0xFF;
    DDRD = 0xFF; DDRE = 0xFF; DDRF = 0xFF;
    DDRG = 0x1F;

    // Timer0: режим CTC, предделитель 8 (1 тик = 1 мкс)
    // Прерывание каждые 64 мкс -> частота ШИМ = 1000000 / (64 * 64) = 244 Гц
    TCCR0 = (1 << WGM01) | (1 << CS01);
    OCR0 = 63;
    TIMSK |= (1 << OCIE0);

    sei();
}

// Сверхбыстрое прерывание ШИМ (занимает ~15 тактов из 512)
ISR(TIMER0_COMP_vect) {
    static uint8_t tick = 0;
    uint8_t buf = active_buf;

    PORTA = pwm_buf[ buf ][ tick ][ P_A ];
    PORTB = pwm_buf[ buf ][ tick ][ P_B ];
    PORTC = pwm_buf[ buf ][ tick ][ P_C ];
    PORTD = pwm_buf[ buf ][ tick ][ P_D ];
    PORTE = pwm_buf[ buf ][ tick ][ P_E ];
    PORTF = pwm_buf[ buf ][ tick ][ P_F ];
    PORTG = pwm_buf[ buf ][ tick ][ P_G ];

    tick++;
    if (tick >= PWM_LEVELS) tick = 0;
}

// Оптимизированный рендер без вложенных циклов и запрета прерываний
void render(void) {
    uint8_t back_buf = active_buf ^ 1; // Пишем в неактивный буфер
    uint8_t pin_pwm[ 7 ][ 8 ] = {0};   // Скважность для каждого из 56 пинов (7 портов * 8 бит)
    uint8_t current_masks[ 7 ] = {0};  // Текущая битовая маска горящих пинов

    // 1. Собираем гамма-скорректированную яркость по физическим пинам
    for (uint8_t l = 0; l < 5; l++) {
        for (uint8_t p = 0; p < 10; p++) {
            uint8_t val = tree[ l ][ p ];
            if (val > 0) {
                if (val > 31) val = 31;
                uint8_t br = gamma_tree[ val ];
                uint8_t p_idx = led_map[ l ][ p ].port_idx;
                uint8_t bit = led_map[ l ][ p ].bit;
                
                pin_pwm[ p_idx ][ bit ] = br;
                current_masks[ p_idx ] |= (1 << bit); // Включаем пин с 0-го тика
            }
        }
    }

    // Отдельно обрабатываем красную Звезду по ее кривой гаммы
    if (star > 0) {
        uint8_t s_val = (star > 31) ? 31 : star;
        uint8_t s_br = gamma_red[ s_val ];
        pin_pwm[ star_pin.port_idx ][ star_pin.bit ] = s_br;
        current_masks[ star_pin.port_idx ] |= (1 << star_pin.bit);
    }

    // 2. Линейный проход по 64 тикам: гасим пины по мере достижения их порога яркости
    for (uint8_t t = 0; t < PWM_LEVELS; t++) {
        // Копируем текущее состояние всех 7 портов в теневой буфер
        for (uint8_t port = 0; port < 7; port++) {
            pwm_buf[ back_buf ][ t ][ port ] = current_masks[ port ];
        }
        
        // Проверяем, какие пины нужно погасить на следующем тике (t + 1)
        uint8_t next_t = t + 1;
        for (uint8_t port = 0; port < 7; port++) {
            if (current_masks[ port ] == 0) continue; // Пропускаем полностью пустые порты
            for (uint8_t bit = 0; bit < 8; bit++) {
                if (pin_pwm[ port ][ bit ] == next_t) {
                    current_masks[ port ] &= ~(1 << bit);
                }
            }
        }
    }

    // 3. Атомарно переключаем активный буфер для прерывания (1 инструкция)
    active_buf = back_buf;
}

// =========================================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// =========================================================================

void fade_tree(uint8_t step) {
    for (uint8_t l = 0; l < 5; l++) {
        for (uint8_t p = 0; p < 10; p++) {
            if (tree[ l ][ p ] > step) tree[ l ][ p ] -= step;
            else tree[ l ][ p ] = 0;
        }
    }
}

void clear_all(void) {
    for (uint8_t l = 0; l < 5; l++) {
        for (uint8_t p = 0; p < 10; p++) {
            tree[ l ][ p ] = 0;
        }
    }
    star = 0;
}

// =========================================================================
// АЛГОРИТМЫ ЭФФЕКТОВ (8 РЕЖИМОВ)
// =========================================================================

// 1. Мягкие светлячки + плавное дыхание красной Звезды
void effect_1_smooth_twinkle(uint16_t frames) {
    clear_all();
    int8_t star_dir = 1;

    for (uint16_t f = 0; f < frames; f++) {
        fade_tree(1);
        if (f % 3 == 0) {
            tree[ rand() % 5 ][ rand() % 10 ] = 31;
        }

        star += star_dir;
        if (star >= 31) star_dir = -1;
        if (star <= 2)  star_dir = 1;

        render();
        _delay_ms(25);
    }
}

// 2. Бархатный шахматный перелив
void effect_2_smooth_chess(uint8_t cycles) {
    for (uint8_t c = 0; c < cycles; c++) {
        for (uint8_t br = 0; br <= 31; br++) {
            for (uint8_t l = 0; l < 5; l++) {
                for (uint8_t p = 0; p < 10; p++) {
                    uint8_t is_even = ((l + p) % 2 == (c % 2));
                    tree[ l ][ p ] = is_even ? br : (31 - br);
                }
            }
            star = (c % 2 == 0) ? br : (31 - br);
            render();
            _delay_ms(22);
        }
    }
}

// 3. Кометы по уровням с длинным затухающим хвостом
void effect_3_comet_waves(uint8_t steps) {
    clear_all();
    for (uint8_t s = 0; s < steps; s++) {
        fade_tree(6);
        uint8_t pos = s % 10;
        for (uint8_t l = 0; l < 5; l++) {
            tree[ l ][ pos ] = 31;
        }
        star = (s % 10 < 5) ? (s % 10) * 6 : (9 - (s % 10)) * 6;
        render();
        _delay_ms(60);
    }
}

// 4. Встречные плавные волны
void effect_4_counter_waves(uint8_t steps) {
    clear_all();
    for (uint8_t s = 0; s < steps; s++) {
        fade_tree(7);
        for (uint8_t l = 0; l < 5; l++) {
            uint8_t pos = (l % 2 == 0) ? (s % 10) : (9 - (s % 10));
            tree[ l ][ pos ] = 31;
        }
        star = (s % 4 < 2) ? 31 : 6;
        render();
        _delay_ms(65);
    }
}

// 5. Спираль снизу вверх с зажжением красной Звезды и общей вспышкой
void effect_5_spiral_to_star(uint8_t repeats) {
    for (uint8_t r = 0; r < repeats; r++) {
        clear_all();
        star = 4; // Звезда едва тлеет красным угольком

        for (uint8_t lvl = 0; lvl < 5; lvl++) {
            for (uint8_t pos = 0; pos < 10; pos++) {
                fade_tree(4);
                tree[ lvl ][ pos ] = 31;
                render();
                _delay_ms(35);
            }
        }
        // Догашиваем хвост спирали
        for (uint8_t f = 0; f < 8; f++) {
            fade_tree(4);
            render();
            _delay_ms(35);
        }

        // Плавное разгорание красной Звезды
        for (uint8_t b = 4; b <= 31; b++) {
            star = b;
            render();
            _delay_ms(16);
        }
        // Плавное разгорание всей елки вслед за Звездой
        for (uint8_t b = 0; b <= 31; b++) {
            for (uint8_t l = 0; l < 5; l++) {
                for (uint8_t p = 0; p < 10; p++) {
                    tree[ l ][ p ] = b;
                }
            }
            render();
            _delay_ms(16);
        }
        _delay_ms(350);

        // Мягкое общее затухание
        for (uint8_t b = 31; b > 0; b--) {
            fade_tree(1);
            star = b;
            render();
            _delay_ms(22);
        }
    }
}

// 6. Водопад со шлейфом капель
void effect_6_waterfall(uint8_t steps) {
    clear_all();
    for (uint8_t s = 0; s < steps; s++) {
        for (uint8_t l = 0; l < 4; l++) {
            for (uint8_t p = 0; p < 10; p++) {
                tree[ l ][ p ] = (tree[ l + 1 ][ p ] > 3) ? (tree[ l + 1 ][ p ] - 3) : 0;
            }
        }
        for (uint8_t p = 0; p < 10; p++) {
            tree[ 4 ][ p ] = (tree[ 4 ][ p ] > 10) ? (tree[ 4 ][ p ] - 10) : 0;
        }
        if (s % 2 == 0) {
            tree[ 4 ][ rand() % 10 ] = 31;
        }
        star = 12 + (s % 18);
        render();
        _delay_ms(75);
    }
}

// 7. Вертикальный радар с плавным шлейфом
void effect_7_radar(uint8_t steps) {
    clear_all();
    star = 31;
    for (uint8_t s = 0; s < steps; s++) {
        fade_tree(6);
        uint8_t col = s % 10;
        for (uint8_t l = 0; l < 5; l++) {
            tree[ l ][ col ] = 31;
        }
        render();
        _delay_ms(65);
    }
}

// 8. Налив: падение капель + плавное зажигание красной Звезды
void effect_8_fill_up(void) {
    clear_all();
    for (uint8_t target_lvl = 0; target_lvl < 5; target_lvl++) {
        for (uint8_t pos = 0; pos < 10; pos++) {
            for (int8_t drop = 4; drop >= target_lvl; drop--) {
                tree[ drop ][ pos ] = 31;
                render();
                _delay_ms(18);
                if (drop > target_lvl) {
                    tree[ drop ][ pos ] = 8;
                    render();
                    _delay_ms(8);
                    tree[ drop ][ pos ] = 0;
                }
            }
        }
    }
    // Плавное разгорание Звезды на полной елке
    for (uint8_t b = 0; b <= 31; b++) {
        star = b;
        render();
        _delay_ms(25);
    }
    _delay_ms(600);
}

int main(void) {
    init_hardware();

    while (1) {
        effect_1_smooth_twinkle(250);
        effect_3_comet_waves(80);
        effect_5_spiral_to_star(2);
        effect_2_smooth_chess(8);
        effect_4_counter_waves(70);
        effect_6_waterfall(80);
        effect_7_radar(70);
        effect_8_fill_up();
    }
}
