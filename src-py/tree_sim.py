/*
 * Project: ATmega128 51-LED Xmas Tree Lights
 * Author: Lekhtin / UncleAlexDev / AK
 * Copyright (c) 2026
 * 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
 * 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
 * Contact: avl.mail.post@gmail.com
 */

import tkinter as tk
import math
import random

# Таблицы гамма-коррекции (вход 0..31 -> выход 0..255 для экрана)
GAMMA_TREE = [
    int((i / 31.0) ** 2.2 * 255) for i in range(32)
]
GAMMA_RED = [
    int((i / 31.0) ** 2.5 * 255) for i in range(32)
]

class TreeSimulator:
    def __init__(self, root):
        self.root = root
        self.root.title("Симулятор гирлянды ATmega128 (51 LED)")
        self.root.configure(bg="#121417")

        # Виртуальный буфер (как в C: 5 уровней по 10 диодов, яркость 0..31)
        self.tree = [[0 for _ in range(10)] for _ in range(5)]
        self.star = 0

        self.current_effect = 1
        self.auto_mode = tk.BooleanVar(value=True)
        self.step = 0
        self.sub_step = 0

        self._build_ui()
        self._init_leds_coords()
        self.update_loop()

    def _build_ui(self):
        # Холст для отрисовки елки
        self.canvas = tk.Canvas(
            self.root, width=420, height=500,
            bg="#0b0d10", highlightthickness=0
        )
        self.canvas.pack(pady=10, padx=10)

        # Панель управления эффектами
        ctrl_frame = tk.Frame(self.root, bg="#121417")
        ctrl_frame.pack(fill=tk.X, padx=10, pady=5)

        tk.Checkbutton(
            ctrl_frame, text="Автосмена режимов (демо)",
            variable=self.auto_mode, bg="#121417", fg="#e0e0e0",
            selectcolor="#252830", activebackground="#121417",
            activeforeground="white", font=("Segoe UI", 10)
        ).pack(anchor=tk.W, pady=(0, 5))

        effects = [
            ("1. Светлячки", 1), ("2. Шахматка", 2),
            ("3. Кометы", 3),    ("4. Встречные", 4),
            ("5. Спираль", 5),   ("6. Водопад", 6),
            ("7. Радар", 7),     ("8. Налив", 8)
        ]

        btn_grid = tk.Frame(ctrl_frame, bg="#121417")
        btn_grid.pack(fill=tk.X)

        for idx, (name, eff_id) in enumerate(effects):
            btn = tk.Button(
                btn_grid, text=name, width=14,
                bg="#1f242d", fg="#ffffff", relief=tk.FLAT,
                activebackground="#343b48", activeforeground="white",
                command=lambda e=eff_id: self.select_effect(e)
            )
            btn.grid(row=idx // 4, column=idx % 4, padx=3, pady=3)

    def _init_leds_coords(self):
        # Рисуем силуэт елки на фоне
        self.canvas.create_polygon(
            210, 65, 60, 440, 360, 440,
            fill="#131c17", outline="#1e2d24", width=2
        )

        self.led_items = [[None for _ in range(10)] for _ in range(5)]

        # 5 горизонтальных уровней (lvl=0 внизу, lvl=4 вверху)
        for lvl in range(5):
            y_base = 400 - lvl * 72
            radius_x = 135 - lvl * 22
            radius_y = 22 - lvl * 2

            for pos in range(10):
                # Располагаем 10 диодов по кругу (передняя и задняя полусферы)
                angle = (pos / 10.0) * 2 * math.pi - math.pi / 2
                x = 210 + radius_x * math.cos(angle)
                y = y_base + radius_y * math.sin(angle)

                # Диоды на "задней" стороне елки рисуем чуть меньше
                is_front = math.sin(angle) >= 0
                r = 7 if is_front else 5

                item = self.canvas.create_oval(
                    x - r, y - r, x + r, y + r,
                    fill="#1a1a1a", outline="#333333", width=1
                )
                self.led_items[lvl][pos] = item

        # Звезда на вершине (51-й LED)
        self.star_item = self.canvas.create_polygon(
            210, 22, 217, 42, 238, 42, 221, 54, 227, 74,
            210, 62, 193, 74, 199, 54, 182, 42, 203, 42,
            fill="#2a1010", outline="#552222", width=1
        )

    def select_effect(self, eff_id):
        self.auto_mode.set(False)
        self.current_effect = eff_id
        self.step = 0
        self.sub_step = 0
        self.clear_all()

    def clear_all(self):
        for l in range(5):
            for p in range(10):
                self.tree[l][p] = 0
        self.star = 0

    def fade_tree(self, amount):
        for l in range(5):
            for p in range(10):
                self.tree[l][p] = max(0, self.tree[l][p] - amount)

    def render(self):
        # Отрисовка 50 диодов (теплый золотисто-зеленый оттенок)
        for l in range(5):
            for p in range(10):
                val = min(31, max(0, int(self.tree[l][p])))
                g = GAMMA_TREE[val]
                # От темно-серого к яркому тепло-желтому/зеленому
                r_col = 26 + int(g * 0.85)
                g_col = 26 + int(g * 0.90)
                b_col = 26 + int(g * 0.20)
                color = f"#{r_col:02x}{g_col:02x}{b_col:02x}"
                self.canvas.itemconfig(self.led_items[l][p], fill=color)

        # Отрисовка красной Звезды
        s_val = min(31, max(0, int(self.star)))
        sr = GAMMA_RED[s_val]
        star_color = f"#{40 + int(sr * 0.84):02x}{15:02x}{15:02x}"
        self.canvas.itemconfig(self.star_item, fill=star_color)

    # --- ЛОГИКА 8 ЭФФЕКТОВ (ПОРТ С C) ---
    def step_effects(self):
        eff = self.current_effect
        s = self.step

        if eff == 1:  # Светлячки + дыхание Звезды
            self.fade_tree(1)
            if s % 2 == 0:
                self.tree[random.randint(0, 4)][random.randint(0, 9)] = 31
            self.star = int(16 + 15 * math.sin(s * 0.12))
            delay = 30
            max_steps = 220

        elif eff == 2:  # Бархатная шахматка
            phase = (s // 32) % 2
            br = s % 32 if (s // 32) % 2 == 0 else 31 - (s % 32)
            for l in range(5):
                for p in range(10):
                    self.tree[l][p] = br if (l + p) % 2 == 0 else (31 - br)
            self.star = br
            delay = 25
            max_steps = 192

        elif eff == 3:  # Кометы по уровням
            self.fade_tree(6)
            pos = s % 10
            for l in range(5):
                self.tree[l][pos] = 31
            self.star = (s % 10) * 6 if (s % 10) < 5 else (9 - (s % 10)) * 6
            delay = 60
            max_steps = 80

        elif eff == 4:  # Встречные волны
            self.fade_tree(7)
            for l in range(5):
                pos = (s % 10) if (l % 2 == 0) else (9 - (s % 10))
                self.tree[l][pos] = 31
            self.star = 31 if (s % 4 < 2) else 6
            delay = 65
            max_steps = 80

        elif eff == 5:  # Спираль к Звезде + вспышка
            if s < 50:
                self.fade_tree(4)
                lvl, pos = s // 10, s % 10
                self.tree[lvl][pos] = 31
                self.star = 4
                delay = 40
            elif s < 58:
                self.fade_tree(4)
                delay = 40
            elif s < 90:
                b = s - 58
                self.star = b
                for l in range(5):
                    for p in range(10):
                        self.tree[l][p] = b
                delay = 20
            else:
                self.fade_tree(2)
                self.star = max(0, self.star - 2)
                delay = 25
            max_steps = 110

        elif eff == 6:  # Водопад
            for l in range(4):
                for p in range(10):
                    self.tree[l][p] = max(0, self.tree[l + 1][p] - 3)
            for p in range(10):
                self.tree[4][p] = max(0, self.tree[4][p] - 10)
            if s % 2 == 0:
                self.tree[4][random.randint(0, 9)] = 31
            self.star = 12 + (s % 18)
            delay = 75
            max_steps = 80

        elif eff == 7:  # Вертикальный радар
            self.fade_tree(6)
            col = s % 10
            for l in range(5):
                self.tree[l][col] = 31
            self.star = 31
            delay = 65
            max_steps = 80

        elif eff == 8:  # Налив снизу вверх
            # Вычисляем текущую заполняемую ячейку
            total_cells = 50
            cell_idx = s // 5
            drop_phase = s % 5
            if cell_idx < total_cells:
                t_lvl = cell_idx // 10
                t_pos = cell_idx % 10
                drop_lvl = 4 - drop_phase
                if drop_lvl >= t_lvl:
                    if drop_lvl < 4:
                        self.tree[drop_lvl + 1][t_pos] = 0
                    self.tree[drop_lvl][t_pos] = 31
                self.star = int((cell_idx / 50.0) * 15)
                delay = 22
            else:
                self.star = min(31, 15 + (s - 250))
                delay = 30
            max_steps = 280

        self.step += 1
        if self.step >= max_steps:
            self.step = 0
            if self.auto_mode.get():
                self.current_effect = (self.current_effect % 8) + 1
                self.clear_all()

        return delay

    def update_loop(self):
        delay = self.step_effects()
        self.render()
        self.root.after(delay, self.update_loop)

if __name__ == "__main__":
    root = tk.Tk()
    app = TreeSimulator(root)
    root.mainloop()

