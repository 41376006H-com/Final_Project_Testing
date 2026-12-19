/*
 * entity.h - 物件系統（魚、食物等）
 * 分支：feat/entities
 *
 * 純 C 資料結構，不依賴 raylib，
 * 繪圖由 renderer 層負責（見 renderer.h）。
 */
#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>
#include <stddef.h>

/* 魚 AI 參數 */
#define ENTITY_FISH_CHASE_SPEED   100.0f  /* 追逐食物時的速度（像素/秒） */
#define ENTITY_FISH_WANDER_SPEED   70.0f  /* 隨機游動的速度（像素/秒）（v0.3.1：50→70，游得更遠） */
#define ENTITY_FISH_WANDER_DIR_MIN  2.0f  /* 游蕩換向最短時間間隔（秒）（v0.3.1：原固定 1~2 秒） */
#define ENTITY_FISH_WANDER_DIR_MAX  4.0f  /* 游蕩換向最長時間間隔（秒） */
#define ENTITY_FISH_REACT_TIME      0.4f  /* AI 鎖定新目標後的反應遲疑（秒）（v0.3.2：
                                           * 遲疑期間視同沒看見，給玩家反應窗口） */

/* 飼料水平擺動（feat/entities v0.3.1：飼料下沉時水平漂移，
 * 正弦擺動、淨位移為零不會飄出視窗，提高 AI 攔截難度） */
#define ENTITY_FOOD_SWAY_AMP    15.0f  /* 水平擺動位移幅度（像素） */
#define ENTITY_FOOD_SWAY_OMEGA   1.5f  /* 擺動角速度（rad/s，週期約 4.2 秒） */

/* AI 感知半徑（feat/entities v0.3：只追半徑內的食物，
 * 以局部爭奪取代全局蜂群，解決魚群聚頂緣、飼料秒吃） */
#define ENTITY_AI_SENSE_MIN  200.0f  /* 一般魚隨機感知半徑下限（像素） */
#define ENTITY_AI_SENSE_MAX  320.0f  /* 一般魚隨機感知半徑上限（像素） */
#define ENTITY_BOSS_SENSE    420.0f  /* Boss 魚固定感知半徑（像素） */
#define ENTITY_AI_MIN_DEPTH   80.0f  /* 下沉深度門檻（像素）（v0.3.3：AI 看不見
                                      * 中心 y 小於此值的新鮮飼料——頂緣變成
                                      * 禁止搶食區，打破「飼料生頂緣→魚聚頂緣」
                                      * 的自我增強循環；一般魚與 Boss 一致） */

/* 玩家魚參數（feat/game-logic：滑鼠／觸控板操控） */
#define ENTITY_PLAYER_FISH_SPEED  140.0f  /* 玩家魚最大速度（像素/秒） */
#define ENTITY_PLAYER_ACCEL        6.0f   /* 玩家魚加速平滑係數（越大越跟手） */

/* 障礙物系統（feat/entities v0.4：岩石／海草／氣泡柱。
 * 參數經組長確認，見 docs/SPRINT_v0.4.md 第五節） */
#define ENTITY_OBSTACLE_SLOW_FACTOR    0.4f  /* 撞擊後減速倍率（×0.4） */
#define ENTITY_OBSTACLE_SLOW_TIME      0.8f  /* 減速持續時間（秒） */
#define ENTITY_OBSTACLE_BOUNCE_FACTOR  0.5f  /* 撞擊反彈速度反向係數（×0.5） */
#define ENTITY_OBSTACLE_COUNT_BASE     3     /* 每關障礙物基礎數量（+關卡數） */
#define ENTITY_OBSTACLE_COUNT_MAX      10    /* 障礙物數量上限 */
#define ENTITY_OBSTACLE_AVOID_MARGIN   24.0f /* AI 閃避觸發的額外邊距（像素） */
#define ENTITY_OBSTACLE_SPAWN_MARGIN   20.0f /* 障礙物距視窗邊緣的最小距離（像素） */
#define ENTITY_OBSTACLE_GAP            12.0f /* 生成時障礙物彼此間的最小間距（像素，防視覺重疊） */

/* 物件池容量
 * v0.4 容量檢查：魚（約 4）＋食物（畫面內數量有限、沉底即回收）
 * ＋障礙物（≤10）≪ 128，足夠 */
#define ENTITY_POOL_CAPACITY  128

/* 物件類型 */
typedef enum {
    ENTITY_FISH,      /* 魚 */
    ENTITY_FOOD,      /* 食物 */
    ENTITY_OBSTACLE,  /* 障礙物（v0.4：岩石／海草／氣泡柱，子類型見 obstacleType） */
} EntityType;

/* 通用物件結構 */
typedef struct Entity {
    EntityType type;   /* 物件類型 */
    float x, y;        /* 位置（左上角） */
    float vx, vy;      /* 速度（像素/秒） */
    float width;       /* 寬度 */
    float height;      /* 高度 */
    bool active;       /* 是否存活（false = 可被回收） */
    float aiTimer;     /* AI 計時器：隨機游動換向倒數（僅魚使用） */

    /* --- feat/game-logic 新增（2026-12，需知會物件系統負責人） --- */
    bool  isPlayer;    /* 玩家操控的魚：跳過 AI，由滑鼠控制，吃到食物才計分 */
    bool  isBoss;      /* Boss 魚：體型大、速度快，吃到食物不計分 */
    int   skinId;      /* 魚外觀 ID（0~4 對應五種 selectable 貼圖；-1 = 隨機） */
    float speedMul;    /* AI 追逐速度倍率（Boss／高關卡用；1.0 = 原速） */

    /* --- 渲染朝向（feat/art 新增，2026-12，需知會使用端） --- */
    int   facing;      /* 魚頭朝向：-1＝朝左、1＝朝右、0＝未設定（渲染退回 vx 符號）。
                        * 由 game-logic 依滑鼠／AI 方向設定；本輪只鋪欄位＋渲染讀取，
                        * 設定邏輯由 feat/game-logic 實作 */
    int   facingY;     /* 魚頭垂直朝向：-1＝朝上、1＝朝下、0＝未設定（嘴巴偵測用）。
                        * 由 game-logic 依游動／游標方向設定，讓嘴巴指向實際游動方向，
                        * 解決「AI 斜向追逐時嘴巴水平卻吃到斜向食物」與
                        * 「玩家斜向游時嘴巴水平卻吃不到」 */
    float slowTimer;   /* 毒餌減速剩餘秒數（僅玩家魚有效；>0 時速度 ×0.5，
                        * 由 game-logic 的 update_player_fish() 倒數與套用） */

    /* --- feat/entities 新增（2026-12，需知會使用端） --- */
    float senseRadius;  /* AI 感知半徑（像素）：只追此距離內的食物。
                         * 一般魚初始化時隨機 200～320；isBoss 的魚由 AI 端
                         * 改用 ENTITY_BOSS_SENSE（420），init 不特別處理 */
    int   foodType;     /* 食物種類：0＝一般、1＝金、2＝毒、3＝彩虹
                         *（僅 ENTITY_FOOD 有效，預設 0；效果屬 game-logic，
                         * 本輪只鋪欄位：計分／迴避由 game.c／main.c 實作） */
    bool  attractAll;   /* true＝所有 AI 忽略感知半徑追逐此食物
                         *（彩虹飼料用，預設 false） */
    float reactTimer;   /* AI 反應遲疑倒數（秒）：鎖定新目標後 ENTITY_FISH_REACT_TIME
                         * 秒內視同沒看見，歸零才全速追逐；失去目標時重置
                         *（僅 ENTITY_FISH 有效，其他類型不使用） */
    int   obstacleType;     /* 障礙物子類型：0＝岩石、1＝海草、2＝氣泡柱
                             *（僅 ENTITY_OBSTACLE 有效，預設 0；來源分支：feat/entities，
                             * 尺寸岩石 60×60／海草 40×100／氣泡柱 30×80，
                             * 單一來源見 entity.c 的 entity_obstacle_size()） */
    float obstacleSlowTimer; /* 障礙物撞擊減速剩餘秒數：>0 時魚位移 ×0.4。
                              * 與毒餌 slowTimer（×0.5、由 game-logic 套用）獨立，
                              * 避免兩種減速效果重疊時互相干擾；
                              * 倒數與套用由 entity_update() 負責（玩家與 AI 魚皆適用） */
} Entity;

/* 初始化物件（設定類型、位置、尺寸、初始速度） */
void entity_init(Entity *e, EntityType type, float x, float y);

/* 依 dt（秒）更新位置（食物另加水平正弦擺動，見 entity.c） */
void entity_update(Entity *e, float dt);

/*
 * 魚的 AI 更新（僅對 ENTITY_FISH 生效，其他類型直接返回）。
 * 行為（v0.3：局部爭奪取代全局蜂群）：
 *   - isPlayer 的魚直接返回（玩家魚由滑鼠控制，防衛性判斷）
 *   - 場上有 attractAll 食物（彩虹飼料）→ 所有 AI 忽略感知半徑，追最近的一顆
 *   - 否則追逐「自己感知半徑內」最近的一顆食物
 *     （一般魚 200～320px、Boss 魚 420px）
 *   - 中心 y ＜ ENTITY_AI_MIN_DEPTH（80px）的新鮮飼料一律看不見
 *     （v0.3.3：頂緣禁止搶食區，等飼料沉入水中段才開始被追）
 *   - 鎖定新目標後先遲疑 ENTITY_FISH_REACT_TIME（0.4 秒）才全速追逐
 *     （v0.3.2：打散魚群反應時間，給玩家反應窗口）
 *   - 半徑內沒有食物 → 隨機游動（random wander），每 2~4 秒換一個方向
 *   - v0.4：追逐與游蕩時都會「看到」障礙物並疊加閃避向量繞行
 *     （見 entity_ai_avoid_obstacles()），不會撞死在原地
 * 只修改速度（vx/vy），位置積分仍由 entity_update() 負責。
 *
 * all / count：整個物件陣列（用於搜尋食物）
 * dt：本影格秒數
 */
void entity_update_ai(Entity *e, const Entity *all, size_t count, float dt);

/*
 * 障礙物碰撞反應（v0.4；game-logic 每影格於 entity_update() 後呼叫）。
 *   - 只檢查「魚×障礙物」：食物穿過障礙物（避免死局）
 *   - 重疊時沿最小穿透軸推出（不穿牆、不卡死）
 *   - 速度朝障礙物分量反向 × ENTITY_OBSTACLE_BOUNCE_FACTOR（反彈），
 *     並啟動 obstacleSlowTimer（0.8 秒 ×0.4 減速，由 entity_update 套用）
 * e：要檢查的魚（玩家與 AI 皆適用）；all／count：整個物件陣列。
 */
void entity_obstacle_response(Entity *e, const Entity *all, size_t count);

/*
 * 物件池（object pool）
 *
 * 目的：避免「線性掃描 active 旗標找空位」與「頻繁配置記憶體」。
 * 做法：預先配置固定大小的 Entity 陣列，用一個「可用索引堆疊」
 *       記錄哪些槽是空的。spawn 直接彈出一個空槽（O(1)），
 *       free 把索引推回堆疊（O(1)），完全不需掃描。
 */
typedef struct EntityPool {
    Entity items[ENTITY_POOL_CAPACITY];  /* 固定大小的物件儲存區 */
    int  freeStack[ENTITY_POOL_CAPACITY]; /* 可用槽索引堆疊 */
    int  freeTop;                        /* 堆疊頂（= 目前空槽數量） */
} EntityPool;

/* 初始化物件池：所有槽列為可用 */
void entity_pool_init(EntityPool *pool);

/*
 * 從池中取用一個槽並初始化為 active 物件。
 * 回傳該物件指標；若池已滿（無空槽）則回傳 NULL。
 */
Entity *entity_pool_spawn(EntityPool *pool, EntityType type, float x, float y);

/*
 * 回收指定索引的物件：標記 active=false 並把索引推回可用堆疊。
 * index 必須是先前 spawn 取得的合法索引。
 */
void entity_pool_free(EntityPool *pool, int index);

/*
 * 每關開始時生成障礙物（v0.4；呼叫點：game-logic 於關卡開始時）。
 *   - 數量＝min(ENTITY_OBSTACLE_COUNT_BASE＋level, ENTITY_OBSTACLE_COUNT_MAX)
 *   - 子類型隨機（岩石／海草／氣泡柱）；海草錨定海底附近，
 *     其餘隨機置於水域內（頂界 ≥ ENTITY_AI_MIN_DEPTH，保留頂緣餵食區）
 *   - 位置彼此間距 ≥ ENTITY_OBSTACLE_GAP、避開池中既有魚，
 *     距視窗邊緣 ≥ ENTITY_OBSTACLE_SPAWN_MARGIN
 *   - 障礙物靜止（vx＝vy＝0），不隨時間增生
 * 回傳實際生成的障礙物數量（池滿或找不到有效位置時可能少於預期）。
 */
int entity_spawn_obstacles(EntityPool *pool, int level, int screenW, int screenH);

#endif /* ENTITY_H */
