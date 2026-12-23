# -*- coding: utf-8 -*-
"""Figures for the course project report."""

import os
import random
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch, Polygon, FancyArrowPatch
import matplotlib.patheffects as pe

HERE = os.path.dirname(os.path.abspath(__file__))
FIG = os.path.join(HERE, "fig")
OUT = os.path.join(HERE, "out")
os.makedirs(FIG, exist_ok=True)

plt.rcParams["font.family"] = "Times New Roman"
plt.rcParams["font.size"] = 11

W_TOP, W_RIGHT, W_BOTTOM, W_LEFT = 1, 2, 4, 8
DX = [0, 1, 0, -1]
DY = [-1, 0, 1, 0]
WBIT = [W_TOP, W_RIGHT, W_BOTTOM, W_LEFT]
OPP = [W_BOTTOM, W_LEFT, W_TOP, W_RIGHT]


# ---------------------------------------------------------------- maze model
class Maze:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.wall = [[15] * w for _ in range(h)]
        self.cost = [[1] * w for _ in range(h)]
        self.start = (0, 0)
        self.finish = (w - 1, h - 1)

    def open(self, x, y, d):
        nx, ny = x + DX[d], y + DY[d]
        if not (0 <= nx < self.w and 0 <= ny < self.h):
            return False
        return not (self.wall[y][x] & WBIT[d])

    def carve(self, x1, y1, x2, y2):
        for d in range(4):
            if x1 + DX[d] == x2 and y1 + DY[d] == y2:
                self.wall[y1][x1] &= ~WBIT[d]
                self.wall[y2][x2] &= ~OPP[d]
                return


def parse_maze(path):
    with open(path, encoding="utf-8") as f:
        lines = [ln.rstrip("\n\r") for ln in f if ln.strip()]
    rows = len(lines)
    cols = max(len(ln) for ln in lines)
    grid = [ln.ljust(cols) for ln in lines]
    if rows % 2 == 0:
        rows -= 1
    if cols % 2 == 0:
        cols -= 1
    w, h = (cols - 1) // 2, (rows - 1) // 2
    m = Maze(w, h)
    for y in range(h):
        for x in range(w):
            m.wall[y][x] = 0
            if grid[2 * y][2 * x + 1] in "-+#":
                m.wall[y][x] |= W_TOP
            if grid[2 * y + 2][2 * x + 1] in "-+#":
                m.wall[y][x] |= W_BOTTOM
            if grid[2 * y + 1][2 * x] in "|+#":
                m.wall[y][x] |= W_LEFT
            if grid[2 * y + 1][2 * x + 2] in "|+#":
                m.wall[y][x] |= W_RIGHT
            ch = grid[2 * y + 1][2 * x + 1]
            m.cost[y][x] = 3 if ch == "~" else 1
            if ch == "S":
                m.start = (x, y)
            if ch == "E":
                m.finish = (x, y)
    return m


# ---------------------------------------------------------------- drawing
def draw_maze(ax, m, path=None, order=None, show_cost=True, lw=1.6):
    ax.set_xlim(-0.05, m.w + 0.05)
    ax.set_ylim(m.h + 0.05, -0.05)
    ax.set_aspect("equal")
    ax.axis("off")

    for y in range(m.h):
        for x in range(m.w):
            if show_cost and m.cost[y][x] > 1:
                ax.add_patch(Rectangle((x, y), 1, 1, facecolor="#d9e8d0",
                                       edgecolor="none", zorder=0))

    if path:
        xs = [p[0] + 0.5 for p in path]
        ys = [p[1] + 0.5 for p in path]
        ax.plot(xs, ys, color="#c0392b", lw=3.2, solid_capstyle="round",
                zorder=3)

    if order:
        for idx, (x, y) in enumerate(order, 1):
            ax.text(x + 0.5, y + 0.5, str(idx), ha="center", va="center",
                    fontsize=7.5, color="#1f4e79", zorder=4)

    for y in range(m.h):
        for x in range(m.w):
            if m.wall[y][x] & W_TOP:
                ax.plot([x, x + 1], [y, y], color="black", lw=lw, zorder=5)
            if m.wall[y][x] & W_BOTTOM:
                ax.plot([x, x + 1], [y + 1, y + 1], color="black", lw=lw,
                        zorder=5)
            if m.wall[y][x] & W_LEFT:
                ax.plot([x, x], [y, y + 1], color="black", lw=lw, zorder=5)
            if m.wall[y][x] & W_RIGHT:
                ax.plot([x + 1, x + 1], [y, y + 1], color="black", lw=lw,
                        zorder=5)

    sx, sy = m.start
    fx, fy = m.finish
    ax.add_patch(Rectangle((sx + 0.12, sy + 0.12), 0.76, 0.76,
                           facecolor="#2e7d32", edgecolor="none", zorder=2))
    ax.text(sx + 0.5, sy + 0.5, "S", ha="center", va="center", color="white",
            fontsize=11, fontweight="bold", zorder=6)
    ax.add_patch(Rectangle((fx + 0.12, fy + 0.12), 0.76, 0.76,
                           facecolor="#b71c1c", edgecolor="none", zorder=2))
    ax.text(fx + 0.5, fy + 0.5, "E", ha="center", va="center", color="white",
            fontsize=11, fontweight="bold", zorder=6)


# ---------------------------------------------------------------- algorithms
def solve_dfs(m):
    vis = [[False] * m.w for _ in range(m.h)]
    order, path = [], []

    def go(x, y):
        vis[y][x] = True
        order.append((x, y))
        path.append((x, y))
        if (x, y) == m.finish:
            return True
        for d in range(4):
            if not m.open(x, y, d):
                continue
            nx, ny = x + DX[d], y + DY[d]
            if vis[ny][nx]:
                continue
            if go(nx, ny):
                return True
        path.pop()
        return False

    ok = go(*m.start)
    return (path if ok else []), order


def solve_bfs(m):
    from collections import deque
    prev = {}
    vis = [[False] * m.w for _ in range(m.h)]
    order = []
    q = deque([m.start])
    vis[m.start[1]][m.start[0]] = True
    prev[m.start] = None
    while q:
        x, y = q.popleft()
        order.append((x, y))
        if (x, y) == m.finish:
            break
        for d in range(4):
            if not m.open(x, y, d):
                continue
            nx, ny = x + DX[d], y + DY[d]
            if vis[ny][nx]:
                continue
            vis[ny][nx] = True
            prev[(nx, ny)] = (x, y)
            q.append((nx, ny))
    if not vis[m.finish[1]][m.finish[0]]:
        return [], order
    path, cur = [], m.finish
    while cur is not None:
        path.append(cur)
        cur = prev[cur]
    return path[::-1], order


def generate(w, h, seed, braid=0, swamp=0, snapshots=None):
    rnd = random.Random(seed)
    m = Maze(w, h)
    total = w * h
    vis = [False] * total
    cur = rnd.randrange(total)
    vis[cur] = True
    active = [cur]
    step = 0
    if snapshots is not None:
        snapshots[0] = (copy_maze(m), list(active))
    while active:
        pick = rnd.randrange(len(active))
        cur = active[pick]
        x, y = cur % w, cur // w
        cand = []
        for d in range(4):
            nx, ny = x + DX[d], y + DY[d]
            if 0 <= nx < w and 0 <= ny < h and not vis[ny * w + nx]:
                cand.append(d)
        if cand:
            d = rnd.choice(cand)
            nx, ny = x + DX[d], y + DY[d]
            m.carve(x, y, nx, ny)
            vis[ny * w + nx] = True
            active.append(ny * w + nx)
        else:
            active[pick] = active[-1]
            active.pop()
        step += 1
        if snapshots is not None:
            snapshots[step] = (copy_maze(m), list(active))
    if braid:
        for y in range(h):
            for x in range(w):
                cand = [d for d in range(4)
                        if 0 <= x + DX[d] < w and 0 <= y + DY[d] < h
                        and (m.wall[y][x] & WBIT[d])]
                if len(cand) == 3 and rnd.randrange(100) < braid:
                    d = rnd.choice(cand)
                    m.carve(x, y, x + DX[d], y + DY[d])
    for y in range(h):
        for x in range(w):
            if rnd.randrange(100) < swamp:
                m.cost[y][x] = 3
    m.cost[0][0] = 1
    m.cost[h - 1][w - 1] = 1
    return m


def copy_maze(m):
    n = Maze(m.w, m.h)
    n.wall = [row[:] for row in m.wall]
    n.cost = [row[:] for row in m.cost]
    n.start, n.finish = m.start, m.finish
    return n


# ---------------------------------------------------------------- console shot
def console_shot(text, out, fontsize=10.0, two_columns=False):
    lines = text.rstrip("\n").split("\n")

    if two_columns:
        cut = next((i for i, ln in enumerate(lines) if ln.startswith("+-")),
                   len(lines))
        left = lines[:cut]
        right = lines[cut:]
        gap = 3
        wl = max((len(x) for x in left), default=0)
        wr = max((len(x) for x in right), default=0)
        width = wl + gap + wr
        n = max(len(left), len(right))
        rows = []
        for i in range(n):
            a = left[i] if i < len(left) else ""
            b = right[i] if i < len(right) else ""
            rows.append(a.ljust(wl + gap) + b)
        lines = rows
    else:
        width = max(len(ln) for ln in lines) if lines else 1
        n = len(lines)

    char_w = 0.55 * fontsize / 72.0
    line_h = 1.32 * fontsize / 72.0
    fig_w = char_w * width + 0.22
    fig_h = line_h * n + 0.22

    fig = plt.figure(figsize=(fig_w, fig_h), dpi=200)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")
    fig.patch.set_facecolor("#0c0c0c")
    ax.set_facecolor("#0c0c0c")

    y = 1 - 0.11 / fig_h
    for ln in lines:
        ax.text(0.11 / fig_w, y, ln, family="Consolas", fontsize=fontsize,
                color="#d4d4d4", va="top", ha="left")
        y -= line_h / fig_h
    fig.savefig(out, facecolor="#0c0c0c")
    plt.close(fig)


# ---------------------------------------------------------------- flowcharts
def flow_node(ax, x, y, text, kind="process", w=1.9, h=0.9, fs=8.5):
    if kind == "terminator":
        p = FancyBboxPatch((x - w / 2, y - h / 2), w, h,
                           boxstyle="round,pad=0.02,rounding_size=0.3",
                           fc="white", ec="black", lw=1.2, zorder=2)
    elif kind == "decision":
        p = Polygon([[x, y - h / 2 - 0.12], [x + w / 2 + 0.12, y],
                     [x, y + h / 2 + 0.12], [x - w / 2 - 0.12, y]],
                    closed=True, fc="white", ec="black", lw=1.2, zorder=2)
    elif kind == "io":
        p = Polygon([[x - w / 2 + 0.18, y - h / 2], [x + w / 2, y - h / 2],
                     [x + w / 2 - 0.18, y + h / 2], [x - w / 2, y + h / 2]],
                    closed=True, fc="white", ec="black", lw=1.2, zorder=2)
    else:
        p = Rectangle((x - w / 2, y - h / 2), w, h, fc="white", ec="black",
                      lw=1.2, zorder=2)
    ax.add_patch(p)
    if kind == "predefined":
        for inner in (x - w / 2 + 0.22, x + w / 2 - 0.22):
            ax.plot([inner, inner], [y - h / 2, y + h / 2],
                    color="black", lw=1.2, zorder=3)
    ax.text(x, y, text, ha="center", va="center", fontsize=fs, zorder=3,
            linespacing=1.25)


def flow_arrow(ax, p1, p2, label=None, lx=0.0, ly=0.0, rad=0.0):
    a = FancyArrowPatch(p1, p2, arrowstyle="-|>", mutation_scale=11,
                        lw=1.1, color="black", zorder=1,
                        connectionstyle="arc3,rad=%s" % rad,
                        shrinkA=0, shrinkB=0)
    ax.add_patch(a)
    if label:
        ax.text((p1[0] + p2[0]) / 2 + lx, (p1[1] + p2[1]) / 2 + ly, label,
                fontsize=8.5, ha="center", va="center",
                bbox=dict(fc="white", ec="none", pad=1.0), zorder=4)


def flow_line(ax, pts):
    """polyline without an arrow head"""
    for i in range(len(pts) - 1):
        ax.plot([pts[i][0], pts[i + 1][0]], [pts[i][1], pts[i + 1][1]],
                color="black", lw=1.1, zorder=1, solid_capstyle="butt")


def flow_poly(ax, pts, label=None, lpos=None):
    """polyline with an arrow head on the last segment"""
    flow_line(ax, pts[:-1])
    a = FancyArrowPatch(pts[-2], pts[-1], arrowstyle="-|>", mutation_scale=11,
                        lw=1.1, color="black", zorder=1, shrinkA=0, shrinkB=0)
    ax.add_patch(a)
    if label and lpos:
        ax.text(lpos[0], lpos[1], label, fontsize=8.5, ha="center",
                va="center", bbox=dict(fc="white", ec="none", pad=1.0),
                zorder=4)


def new_flow(w=4.6, h=7.4):
    fig, ax = plt.subplots(figsize=(w, h))
    ax.set_xlim(0, 12)
    ax.set_ylim(0, 16.6)
    ax.axis("off")
    ax.set_aspect("equal")
    return fig, ax


# ================================================================ figures
def fig_maze():
    m = parse_maze(os.path.join(HERE, "..", "examples", "maze8x8.txt"))
    fig, ax = plt.subplots(figsize=(4.2, 4.2))
    draw_maze(ax, m)
    fig.tight_layout(pad=0.2)
    fig.savefig(os.path.join(FIG, "fig01_maze.png"), dpi=220)
    plt.close(fig)
    return m


def fig_cell():
    fig, ax = plt.subplots(figsize=(6.4, 2.8))
    ax.set_xlim(-2.2, 10.4)
    ax.set_ylim(-1.2, 5.0)
    ax.axis("off")
    ax.set_aspect("equal")

    x0, y0, s = 1.4, 0.9, 2.8
    ax.add_patch(Rectangle((x0, y0), s, s, fc="#eef3f8", ec="black", lw=2.2))
    ax.text(x0 + s / 2, y0 + s / 2, "(x, y)", ha="center", va="center",
            fontsize=11)
    ax.annotate("верхняя стена\nбит 0 (1)", xy=(x0 + s / 2, y0 + s),
                xytext=(x0 + s / 2, y0 + s + 0.85), ha="center", fontsize=9,
                arrowprops=dict(arrowstyle="-|>", lw=1.0))
    ax.annotate("правая стена\nбит 1 (2)", xy=(x0 + s, y0 + s / 2),
                xytext=(x0 + s + 1.5, y0 + s / 2), ha="center", fontsize=9,
                arrowprops=dict(arrowstyle="-|>", lw=1.0))
    ax.annotate("нижняя стена\nбит 2 (4)", xy=(x0 + s / 2, y0),
                xytext=(x0 + s / 2, y0 - 0.85), ha="center", fontsize=9,
                arrowprops=dict(arrowstyle="-|>", lw=1.0))
    ax.annotate("левая стена\nбит 3 (8)", xy=(x0, y0 + s / 2),
                xytext=(x0 - 1.5, y0 + s / 2), ha="center", fontsize=9,
                arrowprops=dict(arrowstyle="-|>", lw=1.0))

    ax.text(6.6, 3.9, "Маска стен ячейки:", fontsize=10)
    ax.text(6.6, 3.25, "15 = 1111$_{2}$ — все стены", fontsize=9.5)
    ax.text(6.6, 2.75, "13 = 1101$_{2}$ — нет верхней", fontsize=9.5)
    ax.text(6.6, 2.25, " 0 = 0000$_{2}$ — проход со всех", fontsize=9.5)
    ax.text(6.6, 1.75, "                 четырёх сторон", fontsize=9.5)
    fig.tight_layout(pad=0.2)
    fig.savefig(os.path.join(FIG, "fig02_cell.png"), dpi=220)
    plt.close(fig)


def fig_growing():
    snaps = {}
    generate(7, 5, seed=2026, snapshots=snaps)
    keys = sorted(snaps.keys())
    picks = [keys[0], keys[len(keys) // 4], keys[len(keys) // 2], keys[-1]]

    fig, axes = plt.subplots(1, 4, figsize=(11.0, 2.5))
    titles = ["а) стартовая ячейка", "б) рост дерева",
              "в) продолжение роста", "г) готовый лабиринт"]
    for ax, k, t in zip(axes, picks, titles):
        m, active = snaps[k]
        draw_maze(ax, m, show_cost=False, lw=1.3)
        for idx in active:
            x, y = idx % m.w, idx // m.w
            ax.add_patch(Rectangle((x + 0.18, y + 0.18), 0.64, 0.64,
                                   fc="#f6c343", ec="none", zorder=1))
        ax.set_title(t, fontsize=10)
    fig.tight_layout(pad=0.4)
    fig.savefig(os.path.join(FIG, "fig03_growing.png"), dpi=220)
    plt.close(fig)


def fig_orders(m):
    path_d, order_d = solve_dfs(m)
    path_b, order_b = solve_bfs(m)

    fig, axes = plt.subplots(1, 2, figsize=(10.4, 4.4))
    draw_maze(axes[0], m, path=path_d, order=order_d, show_cost=False)
    axes[0].set_title("а) поиск в глубину (DFS)", fontsize=11)
    draw_maze(axes[1], m, path=path_b, order=order_b, show_cost=False)
    axes[1].set_title("б) поиск в ширину (BFS)", fontsize=11)
    fig.tight_layout(pad=0.5)
    fig.savefig(os.path.join(FIG, "fig04_orders.png"), dpi=220)
    plt.close(fig)
    return path_d, order_d, path_b, order_b


def fig_flow_dfs():
    fig, ax = new_flow(5.8, 7.8)
    flow_node(ax, 5, 15.4, "Начало DFS(x, y)", "terminator", w=3.0)
    flow_node(ax, 5, 14.0, "Отметить посещение;\nдобавить (x, y) в путь", w=4.8)
    flow_node(ax, 5, 12.4, "(x, y) — выход?", "decision", w=3.8, h=1.1)
    flow_node(ax, 9.8, 12.4, "Путь найден", "terminator", w=2.6)
    flow_node(ax, 5, 10.9, "d = 0", w=2.0)
    flow_node(ax, 5, 9.4, "d < 4?", "decision", w=3.2)
    flow_node(ax, 9.8, 9.4, "Убрать (x, y)\nиз пути", w=3.1, h=1.2)
    flow_node(ax, 9.8, 7.4, "Путь не найден", "terminator", w=3.1)
    flow_node(ax, 5, 7.4, "Проход открыт, сосед\nне посещён?", "decision", w=5.1, h=1.5)
    flow_node(ax, 5, 5.4, "Выполнить DFS\nиз соседней ячейки", "predefined", w=4.8, h=1.1)
    flow_node(ax, 5, 3.5, "Путь найден?", "decision", w=3.6)
    flow_node(ax, 9.8, 3.5, "Путь найден", "terminator", w=2.6)
    flow_node(ax, 5, 1.8, "d = d + 1", w=2.2)

    flow_arrow(ax, (5, 14.95), (5, 14.45))
    flow_arrow(ax, (5, 13.55), (5, 13.07))
    flow_arrow(ax, (7.02, 12.4), (8.5, 12.4), "да", ly=0.25)
    flow_arrow(ax, (5, 11.73), (5, 11.35), "нет", lx=0.4)
    flow_arrow(ax, (5, 10.45), (5, 9.97))
    flow_arrow(ax, (6.72, 9.4), (8.25, 9.4), "нет", ly=0.25)
    flow_arrow(ax, (9.8, 8.8), (9.8, 7.85))
    flow_arrow(ax, (5, 8.83), (5, 8.27), "да", lx=0.35)
    flow_arrow(ax, (5, 6.53), (5, 5.95), "да", lx=0.35)
    flow_arrow(ax, (5, 4.85), (5, 4.07))
    flow_arrow(ax, (6.92, 3.5), (8.5, 3.5), "да", ly=0.25)
    flow_arrow(ax, (5, 2.93), (5, 2.25), "нет", lx=0.4)
    flow_poly(ax, [(2.33, 7.4), (1.65, 7.4), (1.65, 1.8), (3.9, 1.8)],
              "нет", (1.93, 7.72))
    flow_poly(ax, [(5, 1.35), (5, 0.7), (0.7, 0.7), (0.7, 9.4), (3.28, 9.4)])
    fig.tight_layout(pad=0.1)
    fig.savefig(os.path.join(FIG, "fig05_dfs_flow.png"), dpi=220)
    plt.close(fig)


def fig_flow_bfs():
    fig, ax = new_flow(5.8, 7.8)
    flow_node(ax, 5, 15.4, "Начало BFS", "terminator", w=2.8)
    flow_node(ax, 5, 13.9, "Отметить старт s;\nprev[s] = −1, очередь = {s}", w=5.2, h=1.2)
    flow_node(ax, 5, 12.1, "Очередь пуста?", "decision", w=4.0, h=1.1)
    flow_node(ax, 9.8, 12.1, "Путь не найден", "terminator", w=3.1)
    flow_node(ax, 5, 10.5, "Извлечь v из очереди;\nучесть посещение", w=4.8, h=1.1)
    flow_node(ax, 5, 8.8, "v — выход?", "decision", w=3.6, h=1.0)
    flow_node(ax, 9.8, 8.8, "Восстановить путь\nпо массиву prev", w=3.4, h=1.1)
    flow_node(ax, 9.8, 7.1, "Путь найден", "terminator", w=2.6)
    flow_node(ax, 5, 6.7, "Есть доступный\nнеотмеченный сосед u?", "decision", w=5.5, h=1.5)
    flow_node(ax, 5, 4.6, "Отметить u; prev[u] = v;\nдобавить u в очередь", w=5.2, h=1.2)

    flow_arrow(ax, (5, 14.95), (5, 14.5))
    flow_arrow(ax, (5, 13.3), (5, 12.77))
    flow_arrow(ax, (7.12, 12.1), (8.25, 12.1), "да", ly=0.25)
    flow_arrow(ax, (5, 11.43), (5, 11.05), "нет", lx=0.4)
    flow_arrow(ax, (5, 9.95), (5, 9.42))
    flow_arrow(ax, (6.92, 8.8), (8.1, 8.8), "да", ly=0.25)
    flow_arrow(ax, (9.8, 8.25), (9.8, 7.55))
    flow_arrow(ax, (5, 8.18), (5, 7.57), "нет", lx=0.4)
    flow_arrow(ax, (5, 5.83), (5, 5.2), "да", lx=0.35)
    flow_poly(ax, [(2.13, 6.7), (0.8, 6.7), (0.8, 12.1), (2.88, 12.1)],
              "нет", (1.55, 7.02))
    flow_poly(ax, [(5, 4.0), (5, 3.5), (8.35, 3.5), (8.35, 6.7), (7.87, 6.7)])
    ax.set_ylim(3.1, 16.3)
    fig.tight_layout(pad=0.1)
    fig.savefig(os.path.join(FIG, "fig06_bfs_flow.png"), dpi=220)
    plt.close(fig)


def fig_flow_weighted(name, start_key, next_key, filename):
    fig, ax = new_flow(6.8, 9.4)
    ax.set_xlim(0, 15.5)
    ax.set_ylim(0, 21)
    flow_node(ax, 6, 20, f"Начало: {name}", "terminator", w=4)
    flow_node(ax, 6, 18.35, "dist = ∞, prev = −1, done = 0;\n"
              f"dist[s] = cost[s]; положить в кучу ({start_key}, s)", w=8.2, h=1.25)
    flow_node(ax, 6, 16.5, "Куча пуста?", "decision", w=4.2, h=1)
    flow_node(ax, 12.4, 16.5, "Путь не найден", "terminator", w=3.3)
    flow_node(ax, 6, 14.85, "Извлечь v с минимальным ключом", w=6.2)
    flow_node(ax, 6, 13.3, "done[v] = 1?", "decision", w=4.0, h=1)
    flow_node(ax, 6, 11.65, "done[v] = 1;\nучесть посещение", w=4.6, h=1.05)
    flow_node(ax, 6, 9.95, "v — выход?", "decision", w=3.9, h=1)
    flow_node(ax, 12.4, 9.95, "Восстановить путь\nпо массиву prev", w=4, h=1.15)
    flow_node(ax, 12.4, 8.2, "Путь найден", "terminator", w=3.1)
    flow_node(ax, 6, 7.9, "Есть следующий\nдоступный сосед u?", "decision", w=5.7, h=1.55)
    flow_node(ax, 6, 5.95, "nd = dist[v] + cost[u]", w=5.0)
    flow_node(ax, 6, 4.35, "nd < dist[u]?", "decision", w=4.3, h=1)
    flow_node(ax, 6, 2.55, "dist[u] = nd; prev[u] = v;\n"
              f"положить в кучу ({next_key}, u)", w=6.6, h=1.2)

    for top, bottom in [(19.55, 18.975), (17.725, 17.12), (14.4, 13.92), (5.5, 4.97)]:
        flow_arrow(ax, (6, top), (6, bottom))
    for top, bottom, label in [(15.88, 15.3, "нет"), (12.68, 12.175, "нет"),
                               (11.125, 10.57, None), (9.33, 8.795, "нет"),
                               (7.005, 6.4, "да"), (3.73, 3.15, "да")]:
        flow_arrow(ax, (6, top), (6, bottom), label, lx=0.43)
    flow_arrow(ax, (8.22, 16.5), (10.75, 16.5), "да", ly=0.26)
    flow_arrow(ax, (8.07, 9.95), (10.4, 9.95), "да", ly=0.26)
    flow_arrow(ax, (12.4, 9.375), (12.4, 8.65))
    flow_poly(ax, [(3.88, 13.3), (2.25, 13.3), (2.25, 16.5), (3.78, 16.5)],
              "да", (2.9, 13.65))
    flow_poly(ax, [(3.03, 7.9), (0.85, 7.9), (0.85, 16.5), (2.25, 16.5)],
              "нет", (2.0, 8.22))
    flow_poly(ax, [(8.27, 4.35), (9.9, 4.35), (9.9, 7.9), (8.97, 7.9)],
              "нет", (9.1, 4.65))
    flow_line(ax, [(6, 1.95), (6, 1.05), (9.9, 1.05), (9.9, 4.35)])
    fig.tight_layout(pad=0.1)
    fig.savefig(os.path.join(FIG, filename), dpi=240)
    plt.close(fig)


def fig_flow_dijkstra():
    fig_flow_weighted("Дейкстра", "dist[s]", "nd", "fig07_dijkstra_flow.png")


def fig_flow_astar():
    fig_flow_weighted("A*", "dist[s] + h(s)", "nd + h(u)", "fig08_astar_flow.png")


def fig_manual(m, path_d):
    fig, ax = plt.subplots(figsize=(5.0, 5.0))
    draw_maze(ax, m, path=path_d, show_cost=False)
    for i, (x, y) in enumerate(path_d, 1):
        ax.text(x + 0.26, y + 0.26, str(i), ha="center", va="center",
                fontsize=8.0, color="#7b1a12", fontweight="bold", zorder=9,
                bbox=dict(boxstyle="circle,pad=0.13", fc="white",
                          ec="#c0392b", lw=0.7))
    fig.tight_layout(pad=0.2)
    fig.savefig(os.path.join(FIG, "fig18_manual.png"), dpi=220)
    plt.close(fig)


def fig_compare_chart():
    names = ["Поиск\nв глубину", "Поиск\nв ширину", "Дейкстра", "A*"]
    visited = [76, 119, 116, 84]
    length = [23, 21, 23, 23]
    cost = [31, 31, 29, 29]

    fig, ax = plt.subplots(figsize=(7.0, 3.6))
    x = list(range(len(names)))
    ax.bar([i - 0.26 for i in x], visited, width=0.26,
           label="посещено ячеек", color="#4c72b0")
    ax.bar([i for i in x], length, width=0.26, label="ячеек в пути",
           color="#dd8452")
    ax.bar([i + 0.26 for i in x], cost, width=0.26, label="стоимость пути",
           color="#55a868")
    for i, v in enumerate(visited):
        ax.text(i - 0.26, v + 2, str(v), ha="center", fontsize=8)
    for i, v in enumerate(length):
        ax.text(i, v + 2, str(v), ha="center", fontsize=8)
    for i, v in enumerate(cost):
        ax.text(i + 0.26, v + 2, str(v), ha="center", fontsize=8)
    ax.set_xticks(x)
    ax.set_xticklabels(names, fontsize=9)
    ax.set_ylabel("количество ячеек", fontsize=9)
    ax.set_ylim(0, 135)
    ax.legend(fontsize=8.5, loc="upper right")
    ax.grid(axis="y", ls=":", lw=0.7)
    ax.set_axisbelow(True)
    fig.tight_layout(pad=0.3)
    fig.savefig(os.path.join(FIG, "fig17_chart.png"), dpi=220)
    plt.close(fig)


def read_text(path):
    with open(path, "rb") as f:
        raw = f.read()
    if raw.startswith(b"\xff\xfe"):
        return raw.decode("utf-16")
    if raw.startswith(b"\xef\xbb\xbf"):
        return raw.decode("utf-8-sig")
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        return raw.decode("cp1251", errors="replace")


def main():
    m = fig_maze()
    fig_cell()
    fig_growing()
    path_d, order_d, path_b, order_b = fig_orders(m)
    fig_flow_dfs()
    fig_flow_bfs()
    fig_flow_dijkstra()
    fig_flow_astar()
    m5 = parse_maze(os.path.join(HERE, "..", "examples", "maze5x5.txt"))
    p5, _ = solve_dfs(m5)
    fig_manual(m5, p5)
    fig_compare_chart()

    shots = [
        ("menu_short.txt", "fig09_menu.png"),
        ("gen_short.txt", "fig10_gen.png"),
        ("dfs_short.txt", "fig11_dfs.png"),
        ("bfs_short.txt", "fig12_bfs.png"),
        ("dij_short.txt", "fig13_dij.png"),
        ("astar_short.txt", "fig14_astar.png"),
        ("cmp_short.txt", "fig15_cmp.png"),
        ("nopath_short.txt", "fig16_nopath.png"),
    ]
    for src, dst in shots:
        p = os.path.join(OUT, src)
        if os.path.exists(p):
            two = src in ("dfs_short.txt", "bfs_short.txt", "dij_short.txt",
                          "astar_short.txt", "nopath_short.txt")
            console_shot(read_text(p), os.path.join(FIG, dst),
                         two_columns=two)

    print("figures:", len(os.listdir(FIG)))
    print("dfs path:", path_d)
    print("dfs order len:", len(order_d), "bfs order len:", len(order_b))


if __name__ == "__main__":
    main()
