# 🐟 v0.3 衝刺計劃（第三輪：玩法修正與強化）

> **本文件是本輪任務分派依據。各分支的 agent 開始工作前，必讀本文件＋`docs/feat-<你的分支>.md`。**
> 制定日期：2026-12-17｜狀態：🔨 進行中

---

## 一、背景與現況

- v0.2 已發布（`main`，tag `v0.2`）。
- `feat/game-logic` 第二輪（全屏移動、暫停、倒數警示）已 commit 並 push（`f70021b`），**尚未 merge 回 `develop`**。
- 實測發現三個問題，本輪一次處理：

| # | 問題 | 根因 |
|---|------|------|
| 1 | 部分中文缺字（暫停畫面、倒數警示） | `renderer.c` 的 codepoint 表手工維護，漏了「停／快／暫／繼」，且誤收 0x64D4「擔」（註解誤標為「暫」） |
| 2 | AI 魚群聚在視窗最上方 | 食物固定生成於 y=0；`entity_update_ai()` 無距離限制，全場魚全速追最近食物 |
| 3 | 飼料一出生就被吃 | 魚追逐速度 100 px/s ＝ 食物下沉 50 px/s 的兩倍，且食物生成在魚群頭頂 |

### ⚠️ 前置建議（組長操作）

**建議先將 `feat/game-logic` 第二輪（`f70021b`）merge 回 `develop`，各分支再 fetch 開始本輪工作。**

理由：第二輪已改過 `renderer.c`／`main.c`／`game.c`／`game.h`；若其他分支從舊 develop 分岔，之後合併時 `renderer.c`（feat/art 本輪會改 codepoint 機制）必然衝突。
若暫不合併：feat/art 動 `renderer.c` 前需先與 feat/game-logic 協調；feat/game-logic 本輪工作應基于 `f70021b` 繼續。

---

## 二、分支工作總表

| 順序 | 分支 | 本輪工作 | 主要檔案 | 依賴 |
|:---:|---|---|---|---|
| 1 | `feat/entities` | AI 感知半徑、食物下沉放慢、特殊食物欄位（基礎設施） | `src/entity.c`、`include/entity.h` | 無（地基，先做） |
| 2 | `feat/art` | 缺字方案 A（自動產生）、飄字、粒子、特殊食物配色 | `src/renderer.c`、`tools/`、`CMakeLists.txt` | 無（腳本全分支受益） |
| 3 | `feat/audio` | 倒數警示音、暫停／恢復音、Combo 升調、特殊食物音 | `src/audio.c`、`assets/audio/` | 無（可與 1、2 平行） |
| 4 | `feat/game-logic` | 食物隨機深度、Combo、特殊食物規則、關卡修飾詞、Boss 重設計 | `src/main.c`、`src/game.c`、`include/game.h` | 依賴 1 的 `entity.h` 欄位、2 的字型腳本 |
| 5 | `develop` | 只整併不直接開發：依序合併四支 → 回測 → v0.3 release | — | 1～4 全部完成 |

---

## 三、各分支任務細項

### 🧱 feat/entities（負責人：陳樂祈）

1. **AI 感知半徑**（解決群聚＋秒吃）：
   - `Entity` 新增 `float senseRadius`：一般魚隨機 200～320px，Boss 固定 420px。
   - `entity_update_ai()`：只追逐**半徑內**最近的食物；半徑外（或無食物）隨機游蕩。
   - 效果：局部爭奪取代全局蜂群，魚群自然散開。
2. **食物下沉放慢**：`entity_init()` 中食物 `vy` 50 → 35 px/s。
3. **特殊食物基礎欄位**（沿用 `isPlayer` 的「需知會負責人」precedent，在 `entity.h` 標註來源分支）：
   - `int foodType`：0＝一般、1＝金、2＝毒、3＝彩虹（預設 0）。
   - `bool attractAll`（食物用）：true 時所有 AI 忽略感知半徑追逐（彩虹飼料用）。
4. （順便）既有待辦「配合 `isPlayer`／`isBoss`／`speedMul` 調整 AI 行為」可一併處理。

**Acceptance**：獨立編譯通過；遊戲內魚群不再整群堵在頂緣、每顆食物有「沉入水中被爭搶」的過程。

### 🎨 feat/art

1. **缺字方案 A：codepoint 自動產生**（一勞永逸，全分支受益）：
   - 新增 `tools/gen_font_codepoints.py`：掃描 `src/*.c`、`include/*.h` 字串 literal 中的非 ASCII 字，自動產生 `include/font_codepoints.h`（int 陣列＋數量）。
   - `CMakeLists.txt` 加 `add_custom_command`／`add_custom_target`，每次建置自動重跑腳本。
   - `renderer.c` 的 `build_font_codepoints()` 刪除手工表（含錯誤的 0x64D4「擔」），改用產生檔。
   - 此後任何分支新增中文 UI 字串都不必手動補字。
2. **飄字**：`renderer_draw_float_text()`——文字上浮＋淡出約 1 秒，供 `+10`／`+50`／`−20`／`×N` 使用（資料由 game-logic 提供，art 只提供繪製函式）。
3. **粒子回饋**：吃食物時少量泡泡上升淡出（簡單圓形即可）。
4. **特殊食物配色**：金＝金色、毒＝暗紫、彩虹＝循環閃色（依 `foodType` 繪製）。

**Acceptance**：獨立編譯通過；暫停畫面與「快時間到！」無缺字；刻意在原始碼加一個新中文字，不手動補表也能正確顯示。

### 🔊 feat/audio

1. **倒數警示音**：最後 10 秒開頭 sting 一次（可選：每秒 tick）。
2. **暫停／恢復音效**：切換暫停時播放。
3. **Combo 升調**：吃食物音效 `SetSoundPitch` 隨 Combo 倍數 1.0 → 1.5。
4. **特殊食物音**：金＝清脆鈴聲、毒＝低嗚（素材可自製合成，沿用 `tools/gen_audio.c` 模式）。

（既有待辦「音效池化、BGM 依狀態音量」不強制排入本輪，有餘力再做。）

**Acceptance**：獨立編譯通過；新音效正常播放、靜音／音量鍵仍正常。

### 🎮 feat/game-logic

1. **食物生成深度**（配合 entities 的 AI 修正）：y 隨機 [0, 450]（3/4 畫面高），x 維持隨機；生成間隔維持 1.5s。
2. **Combo 系統**：2.0s 內連續吃到 → 倍數累加，上限 ×5；得分＝10×倍數；僅玩家計分；HUD 顯示當前倍數與剩餘時間（呼叫 art 的飄字）。
3. **特殊食物規則**（使用 entities 的 `foodType`／`attractAll`）：
   - 金（8%）：+50×倍數。
   - 毒（10%）：玩家吃到 −20 分＋1.2s 減速；AI 不吃毒餌（或照吃，實作時二選一並註明）。
   - 彩虹（4%）：`attractAll=true`，全場瘋搶。
4. **關卡修飾詞**：第 3 關起每關一個，循環三種——海流漂移（所有魚 vx 疊加正弦）、食物高速下沉（×1.8）、對手加速（`speedMul` +30%）。刻意不做「黑暗視野」，避免跨分支耦合。
5. **Boss 重設計**：`speedMul` 0.7（比對手慢）、體型 ×2（AABB 大＝吃食物範圍大）、仍不計分；Boss 關卡關卡數不變。
6. 新中文 UI 字串（Combo、修飾詞名稱、特殊食物提示）——字形由 feat/art 的自動產生腳本保證（靠合併順序）。

**Acceptance**：獨立編譯通過；食物不再全生成於頂緣；Combo 與特殊食物可玩；Boss 明顯變慢變大。

### 🌿 develop（整合，不直接開發）

1. 依序合併：`entities → art → audio → game-logic`（理由見下節）。
2. 衝突熱點預期：`CMakeLists.txt`、`include/entity.h`、`src/renderer.c`。
3. 合併後完整回測：選魚 → 玩關卡 → 暫停 → 倒數 → GAME_OVER → 最高分存檔。
4. 回測通過後依 Release 規則：`develop → main`（`--no-ff`）＋ annotated tag `v0.3`，更新 `PROJECT_STATUS.md` 版本紀錄。

---

## 四、合併順序與理由

`entities → art → audio → game-logic`

1. **entities 先**：AI 行為與 `entity.h` 欄位是地基，game-logic 的特殊食物／Boss 規則要用。
2. **art 次之**：codepoint 自動產生腳本影響所有分支的中文顯示；game-logic 的新 UI 字串靠它保證字形。
3. **audio 再次**：獨立性高，但 Combo 升調、特殊食物音需要 game-logic 的呼叫點，早合併可讓 game-logic 開發時直接接。
4. **game-logic 最後**：依賴最多，放最後合併衝突最少。

---

## 五、參數預設值（可調，實作時以本表為準）

| 參數 | 預設值 |
|---|---|
| AI 感知半徑 | 200～320px（每魚隨機）、Boss 420px |
| 食物下沉速度 | 35 px/s |
| 食物生成深度 | y ∈ [0, 450] |
| 食物生成間隔 | 1.5s（不變） |
| Combo 視窗／上限 | 2.0s／×5 |
| 特殊食物機率 | 金 8%／毒 10%／彩虹 4% |
| 毒餌效果 | −20 分＋1.2s 減速 |
| Boss | speedMul 0.7、體型 ×2 |
| 修飾詞循環 | 海流漂移 → 高速下沉 → 對手加速 |

---

## 六、Agent 注意事項（必讀）

1. **Git 操作一律由組長／使用者執行**：`checkout`／`commit`／`push`／`merge`／`tag` 皆然；agent 只修改檔案（見 `AGENT.md` 開發規則 5、6）。
2. **開工前確認分支**：`git branch --show-current` 必須是你負責的 `feat/xxx`；不在對的分支就先請組長切換。
3. **只改自己分支範圍內的檔案**：例如 feat/entities 不要動 `renderer.c`；跨分支需求用「需知會負責人」註解標記（沿用 `isPlayer` 的 precedent）。
4. **每支分支必須獨立可編譯、可執行**：`cmake -B build && cmake --build build && ./build/fish_game`；不得依賴其他分支尚未合併的變更。
5. **完成後更新 `PROJECT_STATUS.md` 自己那段**（勾選項目＋摘要），這是發版檢查條件。
6. **程式註解與 UI 文字一律繁體中文**。
7. 參數以本文件「五、參數預設值」為準；要調整先與組長確認，不要各自硬編碼不同數值。