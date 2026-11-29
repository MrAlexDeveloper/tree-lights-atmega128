#include "raylib.h"
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

#define LEVELS 5
#define LEDS_PER_LEVEL 10

// =========================================================================
// 1. ТОЧНАЯ КОПИЯ ДАННЫХ И ГАММЫ ИЗ ПРОШИВКИ ATMEGA128
// =========================================================================

// Гамма-таблица (вход 0..31 -> выход 0..255 для рендера)
const uint8_t gamma_tree[32] = {
      0,   2,   3,   5,   8,  11,  15,  20,
     25,  31,  38,  45,  53,  62,  72,  82,
     93, 105, 118, 131, 145, 160, 175, 191,
    208, 225, 240, 245, 249, 252, 254, 255
};

const uint8_t gamma_red[32] = {
      0,   1,   2,   3,   5,   7,  10,  14,
     18,  23,  29,  36,  44,  53,  63,  74,
     86,  99, 113, 128, 144, 160, 177, 194,
    210, 225, 238, 246, 250, 253, 254, 255
};

// Виртуальный буфер (1-в-1 как в ATmega128: яркость 0..31)
uint8_t tree[LEVELS][LEDS_PER_LEVEL] = {0};
uint8_t star = 0;

// =========================================================================
// 2. НЕБЛОКИРУЮЩИЙ ДВИЖОК ЭФФЕКТОВ (STATE MACHINE)
// =========================================================================

typedef struct {
    int current_effect;
    bool auto_mode;
    uint32_t step;
    float timer;
    float step_delay;
} EffectEngine;

void clear_all(void) {
    for (int l = 0; l < LEVELS; l++) {
        for (int p = 0; p < LEDS_PER_LEVEL; p++) {
            tree[l][p] = 0;
        }
    }
    star = 0;
}

void fade_tree(uint8_t amount) {
    for (int l = 0; l < LEVELS; l++) {
        for (int p = 0; p < LEDS_PER_LEVEL; p++) {
            if (tree[l][p] > amount) tree[l][p] -= amount;
            else tree[l][p] = 0;
        }
    }
}

void update_effects(EffectEngine *eng, float dt) {
    eng->timer += dt;
    if (eng->timer < eng->step_delay) return;
    eng->timer = 0.0f;

    uint32_t s = eng->step;
    uint32_t max_steps = 100;

    switch (eng->current_effect) {
        case 1: { // 1. Мягкие светлячки + дыхание красной Звезды
            fade_tree(1);
            if (s % 2 == 0) {
                tree[rand() % LEVELS][rand() % LEDS_PER_LEVEL] = 31;
            }
            star = (uint8_t)(16.0f + 15.0f * sinf(s * 0.12f));
            eng->step_delay = 0.030f;
            max_steps = 220;
            break;
        }
        case 2: { // 2. Бархатный шахматный перелив
            uint8_t phase = (s / 32) % 2;
            uint8_t br = (phase == 0) ? (s % 32) : (31 - (s % 32));
            for (int l = 0; l < LEVELS; l++) {
                for (int p = 0; p < LEDS_PER_LEVEL; p++) {
                    tree[l][p] = ((l + p) % 2 == 0) ? br : (31 - br);
                }
            }
            star = br;
            eng->step_delay = 0.025f;
            max_steps = 192;
            break;
        }
        case 3: { // 3. Кометы по уровням
            fade_tree(6);
            uint8_t pos = s % LEDS_PER_LEVEL;
            for (int l = 0; l < LEVELS; l++) {
                tree[l][pos] = 31;
            }
            star = (pos < 5) ? (pos * 6) : ((9 - pos) * 6);
            eng->step_delay = 0.060f;
            max_steps = 80;
            break;
        }
        case 4: { // 4. Встречные плавные волны
            fade_tree(7);
            for (int l = 0; l < LEVELS; l++) {
                uint8_t pos = (l % 2 == 0) ? (s % 10) : (9 - (s % 10));
                tree[l][pos] = 31;
            }
            star = (s % 4 < 2) ? 31 : 6;
            eng->step_delay = 0.065f;
            max_steps = 80;
            break;
        }
        case 5: { // 5. Спираль снизу вверх + зажжение Звезды
            if (s < 50) {
                fade_tree(4);
                tree[s / 10][s % 10] = 31;
                star = 4;
                eng->step_delay = 0.038f;
            } else if (s < 58) {
                fade_tree(4);
                eng->step_delay = 0.038f;
            } else if (s < 90) {
                uint8_t b = s - 58;
                star = b;
                for (int l = 0; l < LEVELS; l++)
                    for (int p = 0; p < LEDS_PER_LEVEL; p++) tree[l][p] = b;
                eng->step_delay = 0.020f;
            } else {
                fade_tree(2);
                star = (star > 2) ? (star - 2) : 0;
                eng->step_delay = 0.025f;
            }
            max_steps = 110;
            break;
        }
        case 6: { // 6. Водопад со шлейфом
            for (int l = 0; l < LEVELS - 1; l++) {
                for (int p = 0; p < LEDS_PER_LEVEL; p++) {
                    tree[l][p] = (tree[l + 1][p] > 3) ? (tree[l + 1][p] - 3) : 0;
                }
            }
            for (int p = 0; p < LEDS_PER_LEVEL; p++) {
                tree[LEVELS - 1][p] = (tree[LEVELS - 1][p] > 10) ? (tree[LEVELS - 1][p] - 10) : 0;
            }
            if (s % 2 == 0) {
                tree[LEVELS - 1][rand() % LEDS_PER_LEVEL] = 31;
            }
            star = 12 + (s % 18);
            eng->step_delay = 0.075f;
            max_steps = 80;
            break;
        }
        case 7: { // 7. Вертикальный радар
            fade_tree(6);
            uint8_t col = s % LEDS_PER_LEVEL;
            for (int l = 0; l < LEVELS; l++) {
                tree[l][col] = 31;
            }
            star = 31;
            eng->step_delay = 0.065f;
            max_steps = 80;
            break;
        }
        case 8: { // 8. Налив снизу вверх + плавная Звезда
            uint32_t cell_idx = s / 5;
            uint32_t drop_phase = s % 5;
            if (cell_idx < 50) {
                int t_lvl = cell_idx / 10;
                int t_pos = cell_idx % 10;
                int drop_lvl = 4 - (int)drop_phase;
                if (drop_lvl >= t_lvl) {
                    if (drop_lvl < 4) tree[drop_lvl + 1][t_pos] = 0;
                    tree[drop_lvl][t_pos] = 31;
                }
                star = (uint8_t)((cell_idx * 15) / 50);
                eng->step_delay = 0.022f;
            } else {
                uint32_t extra = s - 250;
                star = (15 + extra > 31) ? 31 : (uint8_t)(15 + extra);
                eng->step_delay = 0.030f;
            }
            max_steps = 280;
            break;
        }
    }

    eng->step++;
    if (eng->step >= max_steps) {
        eng->step = 0;
        if (eng->auto_mode) {
            eng->current_effect = (eng->current_effect % 8) + 1;
            clear_all();
        }
    }
}

// =========================================================================
// 3. 3D-ВИЗУАЛИЗАЦИЯ НА RAYLIB
// =========================================================================

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT); // Сглаживание 4x
    InitWindow(900, 720, "ATmega128 51-LED Tree 3D Simulator (Raylib)");
    SetTargetFPS(60);

    // Настройка 3D-камеры
    Camera3D camera = { 0 };
    camera.position = (Vector3){ 0.0f, 3.2f, 7.5f };
    camera.target = (Vector3){ 0.0f, 2.2f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    EffectEngine engine = {
        .current_effect = 1,
        .auto_mode = true,
        .step = 0,
        .timer = 0.0f,
        .step_delay = 0.03f
    };

    const char *effect_names[] = {
        "",
        "1. Smooth Twinkle (Fireflies)",
        "2. Velvet Chessboard",
        "3. Level Comets",
        "4. Counter-Rotating Waves",
        "5. Spiral Climb -> Star Climax",
        "6. Waterfall / Snowfall",
        "7. Vertical 3D Radar",
        "8. Bottom-Up Fill"
    };

    bool auto_rotate = true;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // Управление с клавиатуры (1..8 выбор эффекта, Space - авторежим, R - вращение)
        for (int k = KEY_ONE; k <= KEY_EIGHT; k++) {
            if (IsKeyPressed(k)) {
                engine.current_effect = (k - KEY_ONE) + 1;
                engine.auto_mode = false;
                engine.step = 0;
                clear_all();
            }
        }
        if (IsKeyPressed(KEY_SPACE)) engine.auto_mode = !engine.auto_mode;
        if (IsKeyPressed(KEY_R)) auto_rotate = !auto_rotate;

        // Вращение камеры мышкой при зажатой ЛКМ или автоповорот
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            UpdateCamera(&camera, CAMERA_ORBITAL);
        } else if (auto_rotate) {
            float angle = 0.35f * dt;
            float x = camera.position.x * cosf(angle) - camera.position.z * sinf(angle);
            float z = camera.position.x * sinf(angle) + camera.position.z * cosf(angle);
            camera.position.x = x;
            camera.position.z = z;
        }

        // Шаг логики эффектов
        update_effects(&engine, dt);

        // Отрисовка
        BeginDrawing();
        ClearBackground((Color){ 12, 15, 20, 255 });

        BeginMode3D(camera);
            // Каркас елки (полупрозрачный темно-зеленый конус + ствол)
            DrawCylinder((Vector3){0.0f, 0.2f, 0.0f}, 0.25f, 0.3f, 0.5f, 12, (Color){45, 30, 20, 255});
            DrawCylinder((Vector3){0.0f, 2.35f, 0.0f}, 0.05f, 1.75f, 3.8f, 24, (Color){18, 42, 26, 180});
            DrawCylinderWires((Vector3){0.0f, 2.35f, 0.0f}, 0.05f, 1.75f, 3.8f, 10, (Color){30, 70, 42, 120});

            // Отрисовка 50 светодиодов по ярусам
            for (int l = 0; l < LEVELS; l++) {
                float y = 0.8f + l * 0.72f;
                float radius = 1.65f - l * 0.31f;

                for (int p = 0; p < LEDS_PER_LEVEL; p++) {
                    float theta = (p / (float)LEDS_PER_LEVEL) * 2.0f * PI;
                    Vector3 pos = {
                        radius * cosf(theta),
                        y,
                        radius * sinf(theta)
                    };

                    uint8_t raw = tree[l][p];
                    if (raw > 31) raw = 31;
                    uint8_t br = gamma_tree[raw];

                    // Теплый золотисто-белый светодиод
                    Color led_col = {
                        (uint8_t)(30 + (br * 225) / 255),
                        (uint8_t)(32 + (br * 215) / 255),
                        (uint8_t)(30 + (br * 120) / 255),
                        255
                    };

                    DrawSphere(pos, 0.085f, led_col);

                    // Эффект свечения (ореол), если диод горит
                    if (br > 15) {
                        Color glow = { led_col.r, led_col.g, led_col.b, (uint8_t)(br / 3) };
                        DrawSphere(pos, 0.16f, glow);
                    }
                }
            }

            // Отрисовка красной Звезды на вершине (51-й LED)
            uint8_t s_raw = (star > 31) ? 31 : star;
            uint8_t s_br = gamma_red[s_raw];
            Vector3 star_pos = { 0.0f, 4.45f, 0.0f };
            Color star_col = {
                (uint8_t)(45 + (s_br * 210) / 255),
                (uint8_t)(12 + (s_br * 20) / 255),
                (uint8_t)(12 + (s_br * 20) / 255),
                255
            };
            // Звезда в виде объемного октаэдра + сфера ядра
            DrawCylinderEx((Vector3){0.0f, 4.45f, 0.0f}, (Vector3){0.0f, 4.78f, 0.0f}, 0.24f, 0.0f, 5, star_col);
            DrawCylinderEx((Vector3){0.0f, 4.45f, 0.0f}, (Vector3){0.0f, 4.12f, 0.0f}, 0.24f, 0.0f, 5, star_col);
            DrawSphere(star_pos, 0.16f, star_col);
            if (s_br > 10) {
                DrawSphere(star_pos, 0.34f, (Color){ 255, 30, 30, (uint8_t)(s_br / 3) });
            }

        EndMode3D();

        // HUD / Интерфейс поверх 3D-сцены
        DrawRectangle(15, 15, 450, 115, (Color){ 20, 25, 34, 210 });
        DrawRectangleLines(15, 15, 450, 115, (Color){ 60, 75, 95, 255 });

        DrawText(effect_names[engine.current_effect], 28, 26, 20, RAYWHITE);
        DrawText(engine.auto_mode ? "Mode: AUTO DEMO [Space]" : "Mode: MANUAL [Space]", 28, 56, 16, SKYBLUE);
        DrawText("Keys [1-8]: Select Effect | [R]: Auto-Rotate | Mouse LMB: Orbit", 28, 82, 13, LIGHTGRAY);
        DrawFPS(810, 20);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
