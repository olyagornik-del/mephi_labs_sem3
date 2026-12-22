"""Строит графики и сводку замеров ЛР-2 из CSV без внешних зависимостей."""

import argparse
import csv
from itertools import groupby
from math import ceil, floor, log10
from pathlib import Path
from statistics import median
from xml.sax.saxutils import escape


POSITIONS = {
    "pos1_opening": "Дебют · 1 фигура",
    "pos2_midgame": "Середина игры · 9 фигур",
    "pos3_tactical": "Открытая тройка · 5 фигур",
}
SERIES = {
    ("minimax", "AVL"): ("Минимакс · AVL", "#633eb2"),
    ("minimax", "Hash"): ("Минимакс · хеш", "#a96a16"),
    ("alpha_beta", "AVL"): ("Альфа-бета · AVL", "#006e85"),
    ("alpha_beta", "Hash"): ("Альфа-бета · хеш", "#16834b"),
}
GROUP_COLUMNS = ("position", "algorithm", "storage", "depth")


def summarize(source):
    with source.open(encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    if not rows:
        raise ValueError(f"В файле {source} нет замеров.")

    def key(row):
        return tuple(row[column] for column in GROUP_COLUMNS)

    summary = {}
    for group, records in groupby(sorted(rows, key=key), key=key):
        runs = list(records)
        successful = [run for run in runs if run["status"] == "ok"]
        times = [float(run["time_ms"]) for run in successful]
        nodes = [int(run["nodes"]) for run in successful]
        summary[group] = {
            "runs_ok": len(successful),
            "runs_timeout": sum(run["status"] == "timeout" for run in runs),
            "median_ms": median(times) if times else None,
            "min_ms": min(times) if times else None,
            "max_ms": max(times) if times else None,
            "median_nodes": median(nodes) if nodes else None,
        }
    return summary


def draw_graph(summary, destination, linear=False):
    figure_height = 1334 if linear else 750
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="1180" height="{figure_height}" '
           f'viewBox="0 0 1180 {figure_height}">']

    def rect(x, y, width, height, color, radius=0):
        svg.append(f'<rect x="{x}" y="{y}" width="{width}" height="{height}" rx="{radius}" fill="{color}"/>')

    def text(x, y, value, size=13, anchor="start", color="#27354a", weight=400):
        svg.append(
            f'<text x="{x}" y="{y}" font-family="Arial, sans-serif" font-size="{size}" '
            f'fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{escape(str(value))}</text>'
        )

    def line(x1, y1, x2, y2, color, width=1):
        svg.append(
            f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" '
            f'stroke="{color}" stroke-width="{width}"/>'
        )

    rect(0, 0, 1180, figure_height, "#edf2f7")
    text(32, 49, "Крестики-нолики · сравнение поиска", 32, weight=700)
    subtitle = ("Линейные шкалы · медианы успешных прогонов · отрезки от минимума до максимума времени"
                if linear else
                "Медианы успешных прогонов · вертикальные отрезки показывают минимум и максимум времени")
    text(33, 78, subtitle, 15)
    for index, (name, color) in enumerate(SERIES.values()):
        x = 33 + 231 * index
        line(x, 105, x + 24, 105, color, 3)
        text(x + 33, 110, name, 13, color=color, weight=700)

    panels = [
        ("median_ms", "Время, мс", ("min_ms", "max_ms"), SERIES),
        ("median_nodes", "Число узлов", ("median_nodes",), SERIES),
    ]
    if linear:
        alpha_beta = {key: value for key, value in SERIES.items() if key[0] == "alpha_beta"}
        panels.extend((
            ("median_ms", "Альфа-бета · время, мс", ("min_ms", "max_ms"), alpha_beta),
            ("median_nodes", "Альфа-бета · число узлов", ("median_nodes",), alpha_beta),
        ))

    for row_index, (metric, unit, bounds, plotted_series) in enumerate(panels):
        values = [stats[field] for stats in summary.values() for field in bounds
                  if stats[field] is not None and stats[field] > 0]
        lower = floor(log10(min(values))) if values else 0
        upper = max(lower + 1, ceil(log10(max(values)))) if values else 1
        tick_step = max(1, ceil((upper - lower) / 5))

        for column, (position, title) in enumerate(POSITIONS.items()):
            x, y = 28 + 378 * column, 130 + 292 * row_index
            left, right, top, bottom = x + 59, x + 328, y + 67, y + 222

            if linear:
                panel_values = [stats[field] for key, stats in summary.items()
                                if key[0] == position and key[1:3] in plotted_series
                                for field in bounds if stats[field] is not None]
                target_step = (max(panel_values, default=0) or 1) / 6
                scale = 10 ** floor(log10(target_step))
                step = next(factor * scale for factor in (1, 2, 2.5, 5, 10)
                            if factor * scale >= target_step)
                if metric == "median_nodes":
                    step = max(1, ceil(step))
                tick_count = max(1, ceil(max(panel_values, default=0) / step))
                axis_max = tick_count * step
                ticks = [i * step for i in range(tick_count + 1)]

                def to_y(value):
                    return bottom - value / axis_max * (bottom - top)
            else:
                ticks = [10 ** exponent for exponent in range(lower, upper + 1, tick_step)]

                def to_y(value):
                    return bottom - (log10(value) - lower) / (upper - lower) * (bottom - top)

            rect(x, y, 366, 266, "#ffffff", 10)
            text(x + 16, y + 27, title, 17, weight=700)
            text(left, top - 13, unit, 12)
            for tick in ticks:
                tick_y = to_y(tick)
                line(left, tick_y, right, tick_y, "#e1e7ef")
                text(left - 8, tick_y + 4, f"{tick:g}", 11, anchor="end")
            for depth in (1, 2, 3):
                tick_x = left + 37 + 98 * (depth - 1)
                line(tick_x, top, tick_x, bottom, "#e1e7ef")
                text(tick_x, bottom + 21, depth, 12, anchor="middle")
            text((left + right) / 2, bottom + 38, "Глубина поиска", 12, anchor="middle")

            for index, ((algorithm, storage), (_, color)) in enumerate(plotted_series.items()):
                prev = None
                for depth in (1, 2, 3):
                    stats = summary.get((position, algorithm, storage, str(depth)))
                    if not stats or stats[metric] is None or (not linear and stats[metric] <= 0):
                        prev = None
                        continue
                    point_x = left + 37 + 98 * (depth - 1) + 7 * (index - (len(plotted_series) - 1) / 2)
                    point_y = to_y(stats[metric])
                    if prev:
                        line(*prev, point_x, point_y, color, 2)
                    if metric == "median_ms" and (linear or stats["min_ms"] > 0):
                        low_y, high_y = to_y(stats["min_ms"]), to_y(stats["max_ms"])
                        line(point_x, low_y, point_x, high_y, color, 1.5)
                        for end_y in (low_y, high_y):
                            line(point_x - 3, end_y, point_x + 3, end_y, color, 1.5)
                    svg.append(f'<circle cx="{point_x:.2f}" cy="{point_y:.2f}" r="3.5" fill="{color}"/>')
                    prev = point_x, point_y

    timeouts = sum(stats["runs_timeout"] for stats in summary.values())
    footer = ("Нижние два ряда показывают альфа-бета на увеличенном масштабе."
              if linear else "Вертикальные шкалы логарифмические.")
    text(33, figure_height - 24, f"{footer} Прогонов с тайм-аутом: {timeouts}.", 13)
    destination.write_text("\n".join(svg + ["</svg>"]), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    default_csv = Path(__file__).resolve().parents[1] / "results/lab2/benchmark.csv"
    parser.add_argument("csv", type=Path, nargs="?", default=default_csv)
    args = parser.parse_args()

    summary = summarize(args.csv)
    summary_file = args.csv.with_name("benchmark_summary.csv")
    columns = [*GROUP_COLUMNS, *next(iter(summary.values()))]
    with summary_file.open("w", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=columns, lineterminator="\n")
        writer.writeheader()
        for key, stats in summary.items():
            writer.writerow(dict(zip(GROUP_COLUMNS, key)) | stats)
    draw_graph(summary, args.csv.with_name("benchmark.svg"))
    draw_graph(summary, args.csv.with_name("benchmark_linear.svg"), linear=True)


if __name__ == "__main__":
    main()
