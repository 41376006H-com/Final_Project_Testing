# 音效素材授權

| 檔案 | 來源 | 授權 |
|------|------|------|
| `eat.wav` | 真實錄製「Eating potato chips #2」（BigSoundBank，ID 1432，作者 Joseph SARDIN），裁剪自原音 ~8.0 秒處的大口脆咬 | CC0 1.0（公有領域），https://creativecommons.org/publicdomain/zero/1.0/ |
| `splash.wav` | 本專案合成（`tools/gen_audio.c`） | 自製素材，無第三方授權 |
| `bgm.wav` | 本專案合成（`tools/gen_audio.c`） | 自製素材，無第三方授權 |

## 重新產生合成音效

```
gcc -O2 tools/gen_audio.c -o build/gen_audio.exe -lm
build\gen_audio.exe assets\audio

gcc -O2 tools/gen_bubble.c -o build/gen_bubble.exe -lm
build\gen_bubble.exe assets\audio\candidates
```

## 備註

- `eat.wav` 為**真實錄製**的咬薯片脆音，取代先前合成音效。原始素材：
  BigSoundBank「[Eating potato chips #2](https://bigsoundbank.com/eating-potato-chips-2-s1432.html)」
  （48kHz/24-bit，CC0 1.0）。以 `tools/trim_wav.c` 裁剪原音 ~8.0 秒處的大口脆咬、
  轉為 16-bit、峰值正規化並加淡入淡出。
- `assets/audio/candidates/` 保留吃食物音效的試聽候選：
  - `eat_real_a/b/c.wav`：真實咬薯片裁剪候選（最終採用 `eat_real_c`）。
  - `bubble_1`~`bubble_4`、`crunch_1`~`crunch_4`：先前合成版本（已棄用）。
- 曾使用 Kenney「[Interface Sounds](https://kenney.nl/assets/interface-sounds)」
  的 `pluck_001.ogg`（CC0 1.0）作為吃食物音效，後依需求移除。
