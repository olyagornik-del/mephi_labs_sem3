"""Рисует графики ЛР-1 из CSV без внешних зависимостей."""
import csv
from math import log10
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "results/lab1"
with (root / "benchmark.csv").open() as source:
    rows = list(csv.DictReader(source))

svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1180" height="840" viewBox="0 0 1180 840">']
colors = {"AVL": "#6242bd", "Hash": "#007d70", "HashPrime": "#b34e14"}


def rect(x, y, w, h, color, radius=0):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" fill="{color}"/>')


def label(x, y, value, size=13, color="#344054", anchor="start", bold=False):
    weight = 700 if bold else 400
    svg.append(f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" '
               f'fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{value}</text>')


def line(x, y, end_x, end_y, color):
    svg.append(f'<line x1="{x}" y1="{y}" x2="{end_x}" y2="{end_y}" stroke="{color}"/>')


rect(0, 0, 1180, 840, "#eef2f7")
label(38, 51, "AVL-дерево и хеш-таблица", 34, "#14213b", bold=True)
label(40, 82, "Время одной операции · медиана пяти прогонов · логарифмические шкалы", 16)
names = {"AVL": "AVL", "Hash": "Хеш ×2", "HashPrime": "Хеш · простые"}
for x, (name, color) in zip((735, 825, 965), colors.items()):
    rect(x, 41, 17, 5, color, 2)
    label(x + 24, 50, names[name], 15, color, bold=True)

max_size = max(int(row["size"]) for row in rows)
bottom_power = 0
top_power = max(3, int(log10(max(float(row["median_ns"]) for row in rows))) + 1)
for r, (scenario, title) in enumerate((
        ("dense", "Ключи подряд · порядок вставки перемешан"),
        ("stride1024", "Ключи с шагом 1024 · стресс для корзин"))):
    card_y = 150 + 330 * r
    label(40, card_y - 15, title, 19, "#14213b", bold=True)
    for c, (operation, title) in enumerate((
            ("insert", "Вставка"), ("lookup", "Поиск · 50% попаданий"), ("remove", "Удаление"))):
        card_x = 38 + 372 * c
        rect(card_x, card_y, 360, 284, "#ffffff", 14)
        label(card_x + 18, card_y + 30, title, 17, "#14213b", bold=True)
        left, top = card_x + 60, card_y + 58
        width, height = 270, 166

        def px(n):
            return left + (log10(n) - 3) * width / (log10(max_size) - 3)

        def py(ns):
            return top + height - (log10(ns) - bottom_power) * height / (top_power - bottom_power)

        for power in range(bottom_power, top_power + 1):
            y = py(10 ** power)
            line(left, y, left + width, y, "#e5e9f1")
            label(left - 8, y + 4, f"{10 ** power:,}".replace(",", " "), 10, anchor="end")
        for size in (1000, 10000, max_size):
            x = px(size)
            line(x, top, x, top + height, "#e5e9f1")
            label(x, top + height + 18, f"{size//1000} тыс.", 11, anchor="middle")
        label(left, top - 7, "нс / операция", 11)
        label(left + width / 2, top + height + 40, "число записей", 11, anchor="middle")
        for name, color in colors.items():
            points = sorted((int(row["size"]), float(row["median_ns"])) for row in rows
                            if (row["scenario"], row["operation"], row["storage"]) ==
                            (scenario, operation, name))
            coords = " ".join(f"{px(n):.2f},{py(ns):.2f}" for n, ns in points)
            svg.append(f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="3"/>')
            for n, ns in points:
                svg.append(f'<circle cx="{px(n):.2f}" cy="{py(ns):.2f}" r="4" fill="{color}"/>')

label(40, 807, "Меньше — быстрее. Для вставки и удаления учтена перестройка хеш-таблицы.", 15)
(root / "benchmark.svg").write_text("\n".join(svg + ["</svg>"]), encoding="utf-8")
