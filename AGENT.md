# 🐟 2D 餵魚遊戲

2D 餵魚遊戲：玩家控制魚吃下從上方沉下的食物，在時間限制內取得高分。

## 技術規格

- **核心語言**：C（C11）— 物件、遊戲邏輯、物理、繪圖、音效底層
- **繪圖／音效函式庫**：Raylib（透過 CMake FetchContent 自動下載，不需手動安裝）
- **建置系統**：CMake（≥ 3.15）
- **輔助工具**：`tools/` 目錄可放非 C 的輔助腳本（Python 等）

## 快速開始

```bash
cmake -B build
cmake --build build
./build/fish_game        # macOS
# 或執行後到 build/ 找 fish_game
```

## 組員初設定（clone 後必做）

1. **跑一次 `cmake -B build`**：CMake 會自動下載 Raylib 到 `build/_deps/`，**不需手動安裝任何函式庫**。
2. **VSCode 安裝 C/C++ extension**（Microsoft 的 `cpptools`）：本專案已附 `.vscode/c_cpp_properties.json`，裝了 extension 後 `#include "raylib.h"` 才不會標紅。
3. 注意：`build/` 被 gitignore，**每台電腦都要自己跑一次 cmake**，設定檔才有東西可指。
4. 紅色波浪線只是編輯器提示問題，**不影響編譯**；以 `cmake --build build` 結果為準。


## 專案結構

```
├── CMakeLists.txt      # 建置設定（含 Raylib 自動下載）
├── include/            # C 標頭檔（各模組介面）
├── src/                # C 原始碼
├── assets/             # 美術、音效、字型素材
│   ├── sprites/        # 圖片（PNG）
│   ├── audio/          # 音效（WAV/OGG）
│   └── fonts/          # 字型
├── tools/              # 輔助腳本（非 C）
└── PROJECT_STATUS.md   # 分支進度追蹤（每次發版必更新）
```

## 分支策略

| 分支 | 負責內容 |
|------|----------|
| `main` | 穩定主線，只接受 release merge |
| `develop` | 整合分支，所有功能彙整於此 |
| `feat/entities` | 物件系統：Entity、魚、食物、碰撞、物件池 |
| `feat/game-logic` | 遊戲邏輯：狀態機、計分、計時、主迴圈 |
| `feat/art` | 美術：renderer 層、sprite、動畫、背景 |
| `feat/audio` | 音效：audio 層、音效檔載入與播放 |

## 開發規則

1. **底層必須用 C**：遊戲核心（物件、邏輯、物理）一律 C11，可透過 FFI 或其他語言做輔助工具。
2. **模組間透過標頭檔介面溝通**：`game.c` 不直接呼叫 raylib，一律透過 `renderer.h` / `audio.h`。
3. **每次發版更新 `PROJECT_STATUS.md`**：寫下本次新增項目與接下來要做的事。
4. **分支作業流程**：
   - 從 `develop` 開出自己的功能分支
   - 完成後 merge 回 `develop`（或開 PR）
   - `main` 只在 release 時從 `develop` merge
5. **Git 操作一律由使用者執行**：AI／agent 只負責修改檔案，**不得執行** `git commit`、`git push`、`git merge`。所有版本控制操作由使用者親自完成。
6. **叫 AI／agent 寫 code 前，先切換到對的分支**：commit 永遠落在「當前 checkout 的分支」，agent 不會自動幫你選。標準流程：
   ```bash
   git checkout feat/xxx   # ① 使用者先切換到自己負責的分支
   # ② 再請 agent 寫 code（只改檔案）
   # ③ 使用者檢查 git status / git diff 後親自 commit
   ```
   在 prompt 註明分支（例如「這是 feat/art 的任務」）更保險。

## Release 規則（main / develop）

1. `main` **只接受**來自 `develop` 的 release merge，**禁止直接 commit 到 main**。
2. merge 回 main 時一定要打 tag：`git tag -a v0.1 -m "第一個穩定版"`。
3. merge 前確認：編譯通過 + 遊戲能玩 + `PROJECT_STATUS.md` 已更新。
4. 使用 `git merge --no-ff develop` 保留合併節點，方便在 git graph 看出 Release。

### Release 操作範例

```bash
git checkout main
git merge --no-ff develop -m "release: v0.1"
git tag -a v0.1 -m "第一個穩定版"
```

