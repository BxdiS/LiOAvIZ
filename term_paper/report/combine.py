# -*- coding: utf-8 -*-
"""Combine the four algorithm screenshots into one 2x2 figure."""

import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FIG = os.path.join(HERE, "fig")

names = ["fig11_dfs.png", "fig12_bfs.png", "fig13_dij.png", "fig14_astar.png"]
labels = ["а) поиск в глубину", "б) поиск в ширину",
          "в) алгоритм Дейкстры", "г) алгоритм A*"]

imgs = [Image.open(os.path.join(FIG, n)).convert("RGB") for n in names]

pad = 26
label_h = 46
w = max(i.width for i in imgs)
h = max(i.height for i in imgs)

W = 2 * w + 3 * pad
H = 2 * (h + label_h) + 3 * pad

canvas = Image.new("RGB", (W, H), "white")
draw = ImageDraw.Draw(canvas)

try:
    font = ImageFont.truetype("C:/Windows/Fonts/times.ttf", 34)
except OSError:
    font = ImageFont.load_default()

for k, (im, lab) in enumerate(zip(imgs, labels)):
    col = k % 2
    row = k // 2
    x = pad + col * (w + pad)
    y = pad + row * (h + label_h + pad)
    canvas.paste(im, (x, y))
    tw = draw.textlength(lab, font=font)
    draw.text((x + (w - tw) / 2, y + h + 6), lab, fill="black", font=font)

out = os.path.join(FIG, "fig11_all.png")
canvas.save(out, dpi=(220, 220))
print("saved", out, canvas.size)
