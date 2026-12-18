#!/usr/bin/env python3
"""程式生成 Boss 貼圖（純標準庫，無第三方依賴）。

用法：python3 tools/make_boss_sprite.py
輸出：assets/sprites/boss_1.png … boss_4.png（128×128、RGBA、朝右、透明背景）

設計參考：組長提供的 4 張 Anglerfish／Shark 照片（boss_1..4.jpeg，僅作為
造型發想，不直接使用其像素；圖形為本專案原創繪製，無版權問題）。
風格對齊 Kenney Fish Pack 的扁平卡通風：無描邊、大色塊、圓潤 shapes。

對應關係（供 Boss 關卡 5/10/15/20 使用）：
  boss_1.png  鯊魚（藍青、張口露齒）   ← 參考 boss_1.jpeg
  boss_2.png  鮟鱇（深紫、近距離大眼） ← 參考 boss_2.jpeg
  boss_3.png  鯊魚（灰色、流線閉口）   ← 參考 boss_3.jpeg
  boss_4.png  鮟鱇（藍灰、全身垂釣燈） ← 參考 boss_4.jpeg
"""

import struct
import zlib

SS = 4          # 超取樣倍數（抗鋸齒）
SIZE = 128      # 輸出尺寸
W = SIZE * SS
S = SS          # 縮寫：以下座標皆為超取樣空間（×SS）


class Canvas:
    def __init__(self):
        self.px = [[(0, 0, 0, 0) for _ in range(W)] for _ in range(W)]

    def set(self, x, y, c):
        if 0 <= x < W and 0 <= y < W:
            self.px[y][x] = c

    def in_ellipse(self, x, y, cx, cy, rx, ry):
        return ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0

    def ellipse(self, cx, cy, rx, ry, color, clip=None):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if self.in_ellipse(x, y, cx, cy, rx, ry):
                    if clip is None or self.in_ellipse(x, y, *clip):
                        self.set(x, y, color)

    def poly(self, points, color):
        """掃描線多邊形填充（even-odd）。points 為 (x, y) 串列。"""
        ys = [p[1] for p in points]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            xs = []
            n = len(points)
            for i in range(n):
                x1, y1 = points[i]
                x2, y2 = points[(i + 1) % n]
                if (y1 <= y < y2) or (y2 <= y < y1):
                    xs.append(x1 + (y - y1) * (x2 - x1) / (y2 - y1))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                for x in range(int(xs[i]), int(xs[i + 1]) + 1):
                    self.set(x, y, color)

    def circle(self, cx, cy, r, color):
        for y in range(int(cy - r) - 1, int(cy + r) + 2):
            for x in range(int(cx - r) - 1, int(cx + r) + 2):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                    self.set(x, y, color)

    def line(self, x1, y1, x2, y2, w, color):
        """粗線（圓形筆刷沿線段掃描）。"""
        steps = int(max(abs(x2 - x1), abs(y2 - y1)) * 2) + 1
        for i in range(steps + 1):
            t = i / steps
            self.circle(x1 + (x2 - x1) * t, y1 + (y2 - y1) * t, w / 2, color)

    def downsample(self):
        out = bytearray()
        for oy in range(SIZE):
            out += b"\x00"  # 每列開頭的 filter byte（none）
            for ox in range(SIZE):
                r = g = b = a = 0
                for dy in range(SS):
                    for dx in range(SS):
                        pr, pg, pb, pa = self.px[oy * SS + dy][ox * SS + dx]
                        r += pr * pa
                        g += pg * pa
                        b += pb * pa
                        a += pa
                if a:
                    out += bytes((r // a, g // a, b // a, a // (SS * SS)))
                else:
                    out += bytes((0, 0, 0, 0))
        return out


# ── 調色盤 ──────────────────────────────────────────────
def pal(body, dark, belly, fin, lure=(255, 230, 120, 255)):
    return dict(
        BODY=body, DARK=dark, BELLY=belly, FIN=fin,
        MOUTH=(28, 18, 24, 255), TOOTH=(245, 245, 240, 255),
        EYE=(255, 205, 60, 255), PUPIL=(25, 25, 30, 255),
        LURE=lure, CORE=(255, 250, 200, 255),
    )


PAL_SHARK_BLUE = pal((64, 110, 132, 255), (40, 78, 98, 255),
                     (205, 228, 228, 255), (88, 132, 152, 255))
PAL_SHARK_GRAY = pal((118, 128, 140, 255), (84, 94, 106, 255),
                     (212, 216, 222, 255), (140, 150, 162, 255))
PAL_ANGLER_PURPLE = pal((74, 52, 86, 255), (48, 33, 58, 255),
                        (205, 175, 150, 255), (94, 68, 104, 255))
PAL_ANGLER_BLUE = pal((52, 68, 92, 255), (38, 50, 70, 255),
                      (226, 205, 170, 255), (70, 88, 114, 255))


# ── 鯊魚建構子（朝右、流線、新月尾）──────────────────────
def draw_shark(c, p, open_mouth=True):
    # 尾鰭（新月形，畫在身體後面）
    c.poly([(34 * S, 64 * S), (8 * S, 40 * S), (16 * S, 66 * S),
            (8 * S, 96 * S), (34 * S, 78 * S)], p['DARK'])
    # 背鰭（尖）
    c.poly([(52 * S, 52 * S), (64 * S, 22 * S), (78 * S, 52 * S)], p['DARK'])
    # 身體（多邊形，右側尖吻）
    body = [(114 * S, 70 * S), (92 * S, 56 * S), (60 * S, 50 * S),
            (34 * S, 58 * S), (34 * S, 82 * S), (60 * S, 90 * S),
            (92 * S, 84 * S)]
    c.poly(body, p['BODY'])
    # 腹部（淺色下腹帶，裁剪在身體橢圓內）
    c.ellipse(70 * S, 78 * S, 36 * S, 12 * S, p['BELLY'],
              clip=(70 * S, 70 * S, 42 * S, 22 * S))
    # 胸鰭
    c.poly([(60 * S, 78 * S), (82 * S, 92 * S), (56 * S, 94 * S)], p['FIN'])
    # 眼
    c.circle(90 * S, 62 * S, 6 * S, p['EYE'])
    c.circle(91 * S, 62 * S, 2.6 * S, p['PUPIL'])
    c.circle(90.5 * S, 60.5 * S, 1.1 * S, p['TOOTH'])
    # 鰓裂
    for gx in (76, 81):
        c.line(gx * S, 64 * S, (gx - 3) * S, 76 * S, 1.5 * S, p['DARK'])
    if open_mouth:
        # 張口＋齒
        c.poly([(94 * S, 74 * S), (114 * S, 72 * S), (110 * S, 84 * S),
                (94 * S, 84 * S)], p['MOUTH'])
        for x in range(96, 112, 5):
            c.poly([(x * S, 74 * S), ((x + 4) * S, 73 * S),
                    ((x + 2) * S, 79 * S)], p['TOOTH'])
        for x in range(98, 110, 5):
            c.poly([(x * S, 84 * S), ((x + 4) * S, 83 * S),
                    ((x + 2) * S, 78 * S)], p['TOOTH'])
    else:
        # 閉口：一條微笑線
        c.line(98 * S, 78 * S, 112 * S, 76 * S, 2 * S, p['DARK'])


# ── 鱇魚建構子（朝右、圓身、垂釣燈）──────────────────────
def draw_angler(c, p, eye_big=False):
    # 尾鰭（缺口扇形）
    c.poly([(28 * S, 60 * S), (7 * S, 42 * S), (14 * S, 70 * S),
            (7 * S, 98 * S), (28 * S, 80 * S)], p['DARK'])
    # 背鰭（尖刺）
    c.poly([(40 * S, 52 * S), (49 * S, 24 * S), (58 * S, 48 * S)], p['DARK'])
    c.poly([(57 * S, 46 * S), (66 * S, 26 * S), (75 * S, 44 * S)], p['DARK'])
    # 魚身
    body = (62 * S, 70 * S, 40 * S, 27 * S)
    c.ellipse(*body, p['BODY'])
    # 腹部
    c.ellipse(64 * S, 82 * S, 30 * S, 15 * S, p['BELLY'], clip=body)
    # 胸鰭
    c.poly([(58 * S, 74 * S), (80 * S, 84 * S), (56 * S, 94 * S)], p['FIN'])
    # 口腔（右側張開的嘴）
    c.poly([(72 * S, 76 * S), (103 * S, 70 * S), (99 * S, 86 * S),
            (74 * S, 88 * S)], p['MOUTH'])
    for x in range(76, 101, 6):
        c.poly([(x * S, 74 * S), ((x + 5) * S, 73 * S),
                ((x + 2.5) * S, 80 * S)], p['TOOTH'])
    for x in range(78, 99, 6):
        c.poly([(x * S, 88 * S), ((x + 5) * S, 87 * S),
                ((x + 2.5) * S, 81 * S)], p['TOOTH'])
    # 眼＋怒眉
    er = 8 * S if eye_big else 7 * S
    c.circle(86 * S, 58 * S, er, p['EYE'])
    c.circle(87.5 * S, 58 * S, er * 0.42, p['PUPIL'])
    c.circle(86.5 * S, 56.5 * S, 1.2 * S, p['TOOTH'])
    c.line(77 * S, 48 * S, 94 * S, 53 * S, 4 * S, p['DARK'])
    # 發光器（垂釣燈）：二次貝塞爾 (70,42)→控制(86,16)→終點(101,28)
    prev = None
    for i in range(25):
        t = i / 24
        x = ((1 - t) ** 2 * 70 + 2 * (1 - t) * t * 86 + t ** 2 * 101) * S
        y = ((1 - t) ** 2 * 42 + 2 * (1 - t) * t * 16 + t ** 2 * 28) * S
        if prev:
            c.line(prev[0], prev[1], x, y, 1.6 * S, p['DARK'])
        prev = (x, y)
    c.circle(101 * S, 28 * S, 8 * S, p['LURE'])
    c.circle(101 * S, 28 * S, 4 * S, p['CORE'])


# ── PNG 輸出 ────────────────────────────────────────────
def chunk(tag, data):
    c = struct.pack(">I", len(data)) + tag + data
    return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)


def write_png(path, canvas):
    ihdr = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(canvas.downsample()), 9)
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
           + chunk(b"IDAT", idat) + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(png)
    print("wrote", path, len(png), "bytes")


def main():
    specs = [
        ("assets/sprites/boss_1.png", "shark", PAL_SHARK_BLUE, dict(open_mouth=True)),
        ("assets/sprites/boss_2.png", "angler", PAL_ANGLER_PURPLE, dict(eye_big=True)),
        ("assets/sprites/boss_3.png", "shark", PAL_SHARK_GRAY, dict(open_mouth=False)),
        ("assets/sprites/boss_4.png", "angler", PAL_ANGLER_BLUE, dict(eye_big=False)),
    ]
    for path, kind, p, opts in specs:
        c = Canvas()
        if kind == "shark":
            draw_shark(c, p, **opts)
        else:
            draw_angler(c, p, **opts)
        write_png(path, c)


if __name__ == "__main__":
    main()