#!/usr/bin/env python3
"""
gen_font_codepoints.py - 自動產生字型 codepoint 清單
分支：feat/art（v0.3）

掃描 src/*.c 與 include/*.h 中所有非 ASCII 字元，
加上 ASCII 32~126，產生 include/font_codepoints.h。

用法：python3 tools/gen_font_codepoints.py
（由 CMake add_custom_command 自動呼叫，不需要手動執行）
"""

import os
import sys
import glob

# 專案根目錄（此腳本位於 tools/ 下）
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# 掃描範圍
SCAN_PATTERNS = [
    os.path.join(ROOT, "src", "*.c"),
    os.path.join(ROOT, "include", "*.h"),
]

# 輸出檔
OUTPUT = os.path.join(ROOT, "include", "font_codepoints.h")

# 排除的檔案（自動產生的檔不需要掃描自己）
EXCLUDE = {"font_codepoints.h"}


def collect_codepoints():
    """掃描所有原始碼檔，收集非 ASCII 字元 + ASCII 32~126。"""
    cps = set()

    # ASCII 32~126（可列印 ASCII）
    for c in range(32, 127):
        cps.add(c)

    # 掃描原始碼檔
    files = []
    for pattern in SCAN_PATTERNS:
        files.extend(glob.glob(pattern))

    for fpath in sorted(files):
        fname = os.path.basename(fpath)
        if fname in EXCLUDE:
            continue
        try:
            with open(fpath, "r", encoding="utf-8") as f:
                content = f.read()
        except (IOError, UnicodeDecodeError) as e:
            print(f"警告：無法讀取 {fpath}: {e}", file=sys.stderr)
            continue

        for ch in content:
            code = ord(ch)
            if code > 127:
                cps.add(code)

    return sorted(cps)


def generate_header(codepoints):
    """產生 font_codepoints.h 內容。"""
    lines = []
    lines.append("/*")
    lines.append(" * font_codepoints.h - 自動產生，勿手動編輯")
    lines.append(" * 由 tools/gen_font_codepoints.py 於每次建置時重新產生")
    lines.append(" * 包含 ASCII 32~126 + 原始碼中所有非 ASCII 字元")
    lines.append(" */")
    lines.append("#ifndef FONT_CODEPOINTS_H")
    lines.append("#define FONT_CODEPOINTS_H")
    lines.append("")
    lines.append(f"#define FONT_CODEPOINT_COUNT {len(codepoints)}")
    lines.append("")
    lines.append("static const int font_codepoints[] = {")

    # 每行 16 個
    for i in range(0, len(codepoints), 16):
        chunk = codepoints[i:i + 16]
        hex_vals = ", ".join(f"0x{c:04X}" for c in chunk)
        lines.append(f"    {hex_vals},")

    lines.append("};")
    lines.append("")
    lines.append("#endif /* FONT_CODEPOINTS_H */")
    lines.append("")

    return "\n".join(lines)


def main():
    codepoints = collect_codepoints()
    content = generate_header(codepoints)

    with open(OUTPUT, "w", encoding="utf-8") as f:
        f.write(content)

    print(f"font_codepoints.h 已產生：{len(codepoints)} 個 codepoint")


if __name__ == "__main__":
    main()