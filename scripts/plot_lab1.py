"""Рисует графики ЛР-1 из CSV без внешних зависимостей."""
import csv
from math import ceil, floor, log10
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "results/lab1"
with (root / "benchmark.csv").open() as source:
    rows = list(csv.DictReader(source))

max_size = max(int(row["size"]) for row in rows)
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1180" height="840" viewBox="0 0 1180 840">']
colors = {"AVL": "#6242bd", "Hash": "#007d70", "HashPrime": "#b34e14"}
operations = (("insert", "Вставка"), ("lookup", "Поиск · 50% попаданий"), ("remove", "Удаление"))


def rect(x, y, w, h, color, radius=0):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" fill="{color}"/>')


def label(x, y, value, size=13, color="#344054", anchor="start", bold=False):
    weight = 700 if bold else 400
    svg.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" '
               f'fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{value}</text>')


def line(x, y, end_x, end_y, color, stroke_width=1):
    svg.append(f'<line x1="{x}" y1="{y}" x2="{end_x}" y2="{end_y}" '
               f'stroke="{color}" stroke-width="{stroke_width}"/>')


def draw_series(points, px, py, color):
    coords = " ".join(f"{px(n):.2f},{py(ns):.2f}" for n, ns, _, _ in points)
    svg.append(f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="2.5"/>')
    for n, ns, minimum, maximum in points:
        x = px(n)
        low_y, high_y = py(minimum), py(maximum)
        line(x, low_y, x, high_y, color, 1.5)
        for end_y in (low_y, high_y):
            line(x - 4, end_y, x + 4, end_y, color, 1.5)
        svg.append(f'<circle cx="{x:.2f}" cy="{py(ns):.2f}" r="3" fill="{color}"/>')


def get_points(scenario, operation, storage):
    return sorted((int(row["size"]), float(row["median_ns"]),
                   float(row["min_ns"]), float(row["max_ns"])) for row in rows
                  if (row["scenario"], row["operation"], row["storage"]) ==
                  (scenario, operation, storage))


def draw_size_axis(px, top, bottom, left, width):
    for size in (0, max_size // 4, max_size // 2, 3 * max_size // 4, max_size):
        x = px(size)
        line(x, top, x, bottom, "#e5e9f1")
        tick = "0" if size == 0 else f"{size // 1000} тыс."
        label(x, bottom + 18, tick, 11, anchor="middle")
    label(left + width / 2, bottom + 40, "число записей", 11, anchor="middle")


rect(0, 0, 1180, 840, "#eef2f7")
label(38, 51, "AVL-дерево и хеш-таблица", 34, "#14213b", bold=True)
label(40, 82, "Медиана пяти прогонов · отрезки от минимума до максимума · время в логарифмическом масштабе", 15)
names = {"AVL": "AVL", "Hash": "Хеш ×2", "HashPrime": "Хеш · простые"}
for x, (name, color) in zip((735, 825, 965), colors.items()):
    rect(x, 41, 17, 5, color, 2)
    label(x + 24, 50, names[name], 15, color, bold=True)

bottom_power = min(0, floor(log10(min(float(row["min_ns"]) for row in rows))))
top_power = max(3, ceil(log10(max(float(row["max_ns"]) for row in rows))))
for r, (scenario, title) in enumerate((
        ("dense", "Ключи подряд · порядок вставки перемешан"),
        ("stride1024", "Ключи с шагом 1024 · стресс для корзин"))):
    card_y = 150 + 330 * r
    label(40, card_y - 15, title, 19, "#14213b", bold=True)
    for c, (operation, title) in enumerate(operations):
        card_x = 38 + 372 * c
        rect(card_x, card_y, 360, 284, "#ffffff", 14)
        label(card_x + 18, card_y + 30, title, 17, "#14213b", bold=True)
        left, top = card_x + 60, card_y + 58
        width, height = 270, 166

        def px(n):
            return left + n * width / max_size

        def py(ns):
            return top + height - (log10(ns) - bottom_power) * height / (top_power - bottom_power)

        for power in range(bottom_power, top_power + 1):
            y = py(10 ** power)
            line(left, y, left + width, y, "#e5e9f1")
            label(left - 8, y + 4, f"{10 ** power:,}".replace(",", " "), 10, anchor="end")
        draw_size_axis(px, top, top + height, left, width)
        label(left, top - 7, "нс / операция", 11)
        for name, color in colors.items():
            draw_series(get_points(scenario, operation, name), px, py, color)

label(40, 807, "Меньше — быстрее. Для вставки и удаления учтена перестройка хеш-таблицы.", 15)
(root / "benchmark.svg").write_text("\n".join(svg + ["</svg>"]), encoding="utf-8")

# Сравнение словарей на обычных линейных шкалах.
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1320" height="1065" viewBox="0 0 1320 1065">']
rect(0, 0, 1320, 1065, "#eef2f7")
label(38, 51, "AVL-дерево и хеш-таблица", 34, "#14213b", bold=True)
label(40, 82, "Линейные шкалы · медиана пяти прогонов · отрезки от минимума до максимума", 15)
for x, (name, color) in zip((860, 950, 1090), colors.items()):
    line(x, 44, x + 24, 44, color, 3)
    label(x + 33, 50, names[name], 15, color, bold=True)

for row_index, (scenario, title, storages) in enumerate((
        ("dense", "Ключи подряд", ("AVL", "Hash", "HashPrime")),
        ("stride1024", "Ключи с шагом 1024", ("AVL", "Hash", "HashPrime")),
        ("stride1024", "Шаг 1024 · увеличенный масштаб для AVL и хеша с простыми размерами",
         ("AVL", "HashPrime")))):
    card_y = 140 + 300 * row_index
    label(40, card_y - 12, title, 19, "#14213b", bold=True)
    for column, (operation, title) in enumerate(operations):
        card_x = 38 + 420 * column
        rect(card_x, card_y, 404, 263, "#ffffff", 14)
        label(card_x + 18, card_y + 29, title, 18, "#14213b", bold=True)
        left, top = card_x + 58, card_y + 56
        width, height = 319, 159
        series = {storage: get_points(scenario, operation, storage) for storage in storages}
        max_value = max(maximum for points in series.values() for _, _, _, maximum in points)
        # Подбираем шаг из обычных десятичных делений по диапазону данного графика.
        target_step = max_value / 6
        scale = 10 ** floor(log10(target_step))
        tick_step = next(factor * scale for factor in (1, 2, 2.5, 5, 10)
                         if factor * scale >= target_step)
        tick_count = ceil(max_value / tick_step)
        upper = tick_count * tick_step

        def px(n):
            return left + n * width / max_size

        def py(ns):
            return top + height - ns * height / upper

        for i in range(tick_count + 1):
            tick = i * tick_step
            y = py(tick)
            line(left, y, left + width, y, "#e5e9f1")
            label(left - 8, y + 4, f"{tick:g}", 11, anchor="end")
        draw_size_axis(px, top, top + height, left, width)
        label(left, top - 7, "нс / операция", 11)
        for storage, points in series.items():
            draw_series(points, px, py, colors[storage])

label(40, 1045, "Каждая ось времени начинается с нуля. Меньшее время одной операции соответствует более высокой производительности.", 14)
(root / "benchmark_linear.svg").write_text("\n".join(svg + ["</svg>"]), encoding="utf-8")
