# m5-shogi

M5Stack Core2 で将棋駒（NFC タグ内蔵）を読み取り、透過 OLED で解析演出を出してからメイン LCD にモンスターカードを表示するプロトタイプ。

## ハードウェア

| 部品         | 型番                  | I2C アドレス                   |
| ------------ | --------------------- | ------------------------------ |
| メイン       | M5Stack Core2         | -                              |
| NFC リーダー | Unit RFID2 (WS1850S)  | `0x28`                         |
| 透過 OLED    | Unit Glass2 (SSD1309) | `0x3C`（基板改造で `0x3D` 可） |

**配線:** Core2 の Port A → Glass2 → RFID2（Grove デイジーチェーン）

Glass2 ドライバは公式 [M5GFX](https://github.com/m5stack/M5GFX) の `M5UnitGLASS2` を使用。

## 開発環境

```bash
./m5.sh upload
./m5.sh monitor
```

## アーキテクチャ

Phase 1 ファームウェア（単体召喚）の全体像。コンボ系 (`Combo*.h` 等) は将来用で現ファームからは未参照。

### ハード構成

Port A の I2C バスを Glass2 と RFID2 で**共有**する。OLED 描画後は `releaseBus()` でバスを RFID に返す。

```mermaid
flowchart LR
  subgraph Core2["M5Stack Core2"]
    CPU["ESP32"]
    LCD["メイン LCD\n320×240"]
    SPK["スピーカー"]
    SD["SD カード\n/cards/*"]
    TOUCH["タッチ"]
  end

  subgraph PortA["Port A (Grove I2C)\nSDA=32 / SCL=33"]
    GLASS["Unit Glass2\nSSD1309 @ 0x3C\n128×64 透過 OLED"]
    RFID["Unit RFID2\nWS1850S @ 0x28"]
  end

  TAG["将棋駒\n(NFC タグ)"]

  CPU --> LCD
  CPU --> SPK
  CPU --> SD
  CPU --> TOUCH
  CPU -->|"I2C 100kHz\n(演出時 400kHz)"| GLASS
  CPU -->|"I2C 100kHz"| RFID
  GLASS --- RFID
  TAG -.->|"置く / 離す"| RFID
```

### ソフトウェア構成

```mermaid
flowchart TB
  MAIN["main.cpp\nNFC ポーリング / UI 遷移 / I2C 切替"]

  subgraph game["game/"]
    REG["TagImageRegistry\nUID → アセット"]
    PATH["AssetPaths\n3桁 ID 解決"]
    PROMO["PromotedMode\n成り ON/OFF"]
    FUTURE["Combo* / PieceRegistry\n[将来]"]
  end

  subgraph io["入出力"]
    NFC["nfc/NfcReader"]
    GLASS["glass/GlassDisplay\n召喚演出"]
    WAV["audio/WavPlayer"]
  end

  subgraph ui["ui/"]
    IDLE["IdleScreen\n待機アニメ"]
    CARD["SdCardScreen\nカード画像"]
    DBG["DebugScreen"]
    SET["SettingsScreen"]
  end

  subgraph support["基盤"]
    VOL["settings/VolumeSettings"]
    DIAG["diag/I2cScanner\nSerialLog"]
  end

  MAIN --> NFC
  MAIN --> GLASS
  MAIN --> WAV
  MAIN --> ui
  MAIN --> game
  MAIN --> VOL
  MAIN --> DIAG
  REG --> PATH
  WAV --> VOL
  CARD --> REG
  CARD --> PATH
  GLASS --> REG
```

### 実行フロー（通常召喚 #01〜09）

```mermaid
sequenceDiagram
  actor User as プレイヤー
  participant NFC as NfcReader
  participant Main as main.cpp
  participant Reg as TagImageRegistry
  participant WAV as WavPlayer
  participant OLED as GlassDisplay
  participant LCD as SdCardScreen
  participant SD as SD カード

  User->>NFC: 駒を置く
  loop 150ms ごと
    Main->>NFC: poll()
  end
  NFC-->>Main: UID
  Main->>Reg: lookupTagImage(UID)
  Reg-->>Main: TagImageEntry

  Main->>WAV: react.wav
  Main->>OLED: showSummonEffect()
  Note over OLED: 収束→スキャン→フラッシュ→バースト
  Main->>OLED: releaseBus()

  Main->>Reg: resolveEntryAssetPath (成り時 1xx)
  Main->>LCD: showCard()
  LCD->>SD: drawJpgFile / drawPngFile

  Main->>WAV: summon.wav (タッチでスキップ可)

  User->>NFC: 駒を離す (5秒)
  Main->>Main: clearSummon()
  Main->>LCD: IdleScreen (待機)
```

### 実行フロー（NULL 駒 #10 — 成りトグル）

```mermaid
sequenceDiagram
  actor User as プレイヤー
  participant NFC as NfcReader
  participant Main as main.cpp
  participant Promo as PromotedMode
  participant OLED as GlassDisplay
  participant LCD as SdCardScreen

  User->>NFC: NULL 駒を置く
  NFC-->>Main: UID (045440...)
  Note over Main: 初回検出のみ反応<br/>(置きっぱなし debounce)

  Main->>Promo: togglePromotedMode()
  Main->>OLED: showPromotedToggle()
  Note over OLED: NULL TOGGLE → NARI ON/OFF<br/>→ 待機表示
  Main->>LCD: showCard(NULL entry)

  User->>NFC: NULL 駒を離す
  Main->>Main: enterWaitingState()
  Main->>LCD: IdleScreen
```

### UI 状態遷移

```mermaid
stateDiagram-v2
  [*] --> Waiting: setup() 完了

  Waiting --> Card: 登録済みタグ検出
  Waiting --> Tag: 未登録タグ検出
  Waiting --> Debug: タップ (Attract)
  Debug --> Waiting: タップ (戻る)
  Debug --> Settings: SET ボタン

  Card --> Waiting: タグ離脱 5秒
  Tag --> Waiting: タグ離脱 5秒

  Waiting --> Card: NULL 駒トグル\n(M5 にトグルカード表示)
  Card --> Waiting: NULL 駒離脱

  Settings --> Waiting: BACK

  state Waiting {
    [*] --> Attract
    Attract --> Debug: タップ
    Debug --> Attract: タップ
  }
```

### I2C バス切替

Glass2 と RFID2 は同じ Wire バスを使うため、NFC ポーリング前に OLED のバスを解放する。

```mermaid
flowchart TD
  A["pollNfc() 開始"] --> B{oledReady?}
  B -->|Yes| C["glassDisplay.releaseBus()"]
  B -->|No| D["setupPortABus()"]
  C --> D
  D --> E["nfcReader.poll()"]
  E --> F{OLED 描画が必要?}
  F -->|Yes| G["GlassDisplay 描画\n(演出時 400kHz)"]
  G --> H["restoreRfidBus()\nreleaseBus + initRfid"]
  F -->|No| I["次のループへ"]
  H --> I
```

## ゲームルール（設計）

### 駒の種類

| 駒                                 | 役割                               |
| ---------------------------------- | ---------------------------------- |
| 王・飛・角・金・銀・桂・香・歩     | 通常駒（スロットに入る／召喚素材） |
| **NULL駒**（文字なし・透過レジン） | **SLOT キュークリア専用**          |

NULL駒は将棋の駒ではなく付属の「消す駒」。中の NFC コイルが見えるデザイン。

### 操作（ボタンなし）

```
置く   … リーダー上に駒を乗せる
離す   … その駒をスロットにロック
```

### SLOT キュー

```
桂 置く・離す → [桂| | ]
角 置く・離す → [桂|角| ]
銀 置く・離す → [桂|角|銀] → 即 自動トライ（SSS 等を判定）
```

| スロット数 | 自動トライ時のランク                       |
| ---------- | ------------------------------------------ |
| 1 枚       | B まで                                     |
| 2 枚       | A まで                                     |
| 3 枚       | S / SS / SSS（コンボ表で判定、不発時は S） |

### 確定・取消

| 操作                       | 結果                                     |
| -------------------------- | ---------------------------------------- |
| 3/3 満タン                 | **即自動トライ**（王将・確定ボタン不要） |
| 1〜2/3 で離して **2 秒空** | その枚数で自動トライ                     |
| **NULL駒を置く**           | SLOT クリア（召喚なし）                  |
| **15 秒放置**              | 放棄クリア                               |
| 召喚完了                   | SLOT クリア                              |
| 3 連不発後に次の駒         | キューぐるぐる（FIFO）→ 再トライ         |

### NULL駒の使い方

キューが溜まった状態で別の駒を単体召喚したいとき:

```
[桂|角| ] のまま → 飛車だけ A で出せない
NULL駒を置く   → CLEAR
飛 置く・離す  → [飛| | ] → 2秒 → A
```

### コンボ一覧（順番あり）

召喚名は駒と無関係。中二病くさいモンスター名をランダムに割り当て（コンボ順序だけが意味を持つ）。

#### B ×8（1駒・全種）

| 駒  | 召喚名 |
| --- | ------ |
| 王  | 虚戒王 |
| 飛  | 紅蓮斧 |
| 角  | 氷棘魔 |
| 金  | 鋼翼竜 |
| 銀  | 月蝕獣 |
| 桂  | 疾風牙 |
| 香  | 穿滅槍 |
| 歩  | 黙示獣 |

#### A ×8（2駒・先頭駒ごとに1種）

| 連続    | 召喚名     |
| ------- | ---------- |
| 王 → 飛 | 双極天使   |
| 飛 → 角 | 煉獄契約者 |
| 角 → 銀 | 深淵縛     |
| 銀 → 金 | 銀河喰     |
| 金 → 桂 | 黎明番人   |
| 桂 → 香 | 黒翼継承   |
| 香 → 歩 | 終焉宣告   |
| 歩 → 金 | 覇邪継承   |

2駒で表にない組み合わせ → B「混沌の落とし子」（ぐるぐる対象外）

#### S / SS / SSS ×9（3駒）

| ランク  | 連続         | 召喚名         |
| ------- | ------------ | -------------- |
| **SSS** | 桂 → 角 → 銀 | 終末覇神ゼロス |
| SS      | 王 → 飛 → 角 | 覇王邪竜       |
| SS      | 金 → 銀 → 桂 | 彗恒星獣       |
| SS      | 飛 → 香 → 歩 | 深紅独裁者     |
| S       | 角 → 飛 → 歩 | 影喰い         |
| S       | 香 → 桂 → 歩 | 虐殺化身       |
| S       | 金 → 歩 → 桂 | 断罪使徒       |
| S       | 王 → 金 → 銀 | 神罰の徒       |
| S       | 飛 → 銀 → 歩 | 蹂躙巨神       |

3駒で表にない組み合わせ → S「暴走虚像」＋次の駒でキューぐるぐる

### 同時 3 駒について

Unit RFID2 1 個構成では **同時 3 駒の安定認識は非推奨**。連続で置く・離す方式を採用。

## 現在のファームウェア

**フェーズ1（実装中）:** 10キャラ単体召喚のみ。タグを1枚かざすと **100%** そのキャラを召喚（画像 + react + 召喚SE + OLED演出）。

コンボ（3駒連続・ランク判定）は **未実装**。`src/game/Combo*.h` は将来用の骨格。

### 召喚フロー

```
待機（アトラクト） → タグ検出
  → react.wav（短い反応音）
  → Glass2 OLED 演出
  → Core2 LCD にカード画像
  → summon.wav（タップでスキップ可）
```

未登録タグは TAG OK 画面（UID表示）のみ。シリアルにも UID が出る。

### タグ登録（10キャラ）

キャラ定義は **`src/game/characters.inc`** を編集する（1行 = 1キャラ）。

```cpp
CHAR(3, "ROOK FALCON", "ルークファルコン", "DRAGON ROOK", "龍",
     0x04, 0x54, 0x47, 0x82, 0x7E, 0x24, 0x91, false, true)
```

- `slot`（例 `3` = NFC #03）から SD ファイル ID は自動生成
- PNG/WAV を差し替えるときは **SD 上のファイルだけ** 入れ替えれば OK（コード変更不要）
- NFC 番号・UID・表示名を変えるときだけ `characters.inc` を編集

### SD カード（`/cards/`）

ファイル名は **3 桁 ID** = `モード × 100 + NFC番号(01〜10)`:

| 百の位 | モード | 例 (NFC #03) |
| ------ | ------ | ------------ |
| 0      | NORMAL | `003.png`    |
| 1      | NARI   | `103.png`    |
| 2      | (将来) かわいい系等 | `203.png` |
| 7〜9   | (将来) コンボ用 (予約) | — |

| ファイル              | 用途                               |
| --------------------- | ---------------------------------- |
| `{id}.react.wav`      | 検出直後の短いSE（0.2〜0.5秒推奨） |
| `{id}.jpg` または `.png` | 召喚カード画像                  |
| `{id}.wav`            | 長い召喚SE                         |

**成りモード（NULL駒でトグル ON）:** ID の百の位が `1`（1xx）。

- **成りあり駒**（#01〜09）: `1xx.*` のみ使用。**無ければ 0xx にはフォールバックしない**（エラー表示）

例（飛 #03）:

```
003.png
103.png
003.react.wav
103.react.wav
003.wav
103.wav
```

#01〜09 は成り ON 時 `1xx.*` 必須（王・玉・金のネタ成りも同様）。

共通: `/cards/react.wav`（個別 react が無いときのフォールバック）

**WAV 形式:** 44100 Hz / 16-bit PCM（mono または stereo）

```bash
ffmpeg -i input.wav -vn -ac 1 -ar 44100 -acodec pcm_s16le output.wav
```

### 旧: 駒種プレフィックス登録

`PieceRegistry.h` / `MonsterDatabase.h` の UID 先頭1バイト方式はコンボ実装向け。**現ファームは未使用。**

## プロジェクト構成

```
src/game/
├── TagImageRegistry.h  # 10キャラ単体召喚（UID → 画像/SE）
├── AssetPaths.h        # 3桁 ID (0xx/1xx) パス解決
├── PromotedMode.h      # 成りトグル状態
├── PieceRegistry.h     # [将来] 駒種
├── ComboBuffer.h       # [将来] 3スロット FIFO
├── ComboTable.h        # [将来] コンボ表
├── ComboSession.h      # [将来] 置く/離す
├── MonsterDatabase.h   # [将来] ステータス表示
└── SummonFlow.h
```

## 駒ID（収集中 / 10枠）

| #   | 名前         | UID                    | SD ID (NORMAL / NARI) | 駒               |
| --- | ------------ | ---------------------- | --------------------- | ---------------- |
| 01  | KING RABBIT  | `04:54:3E:82:7E:24:91` | `001` / `101`         | 王               |
| 02  | JEWEL RABBIT | `04:54:3F:82:7E:24:91` | `002` / `102`         | 玉               |
| 03  | ROOK FALCON  | `04:54:47:82:7E:24:91` | `003` / `103`         | 飛               |
| 04  | BISHOP OWL   | `04:54:46:82:7E:24:91` | `004` / `104`         | 角               |
| 05  | GOLD LION    | `04:54:45:82:7E:24:91` | `005` / `105`         | 金               |
| 06  | SILVER FOX   | `04:54:44:82:7E:24:91` | `006` / `106`         | 銀               |
| 07  | KNIGHT STAG  | `04:54:43:82:7E:24:91` | `007` / `107`         | 桂               |
| 08  | LANCE WOLF   | `04:54:42:82:7E:24:91` | `008` / `108`         | 香               |
| 09  | PAWN MOUSE   | `04:54:41:82:7E:24:91` | `009` / `109`         | 歩               |
| 10  | PROMOTE MODE | `04:54:40:82:7E:24:91` | `010` / `110`         | NULL(成りトグル) |

| #   | 名前         | UID                    | SD ID (NARI) | 駒（成り）       |
| --- | ------------ | ---------------------- | ------------ | ---------------- |
| 01  | FAKE TANUKI  | `04:54:3E:82:7E:24:91` | `101`        | 王 (ネタ)        |
| 02  | ERROR KAPPA  | `04:54:3F:82:7E:24:91` | `102`        | 玉 (ネタ)        |
| 03  | DRAGON ROOK  | `04:54:47:82:7E:24:91` | `103`        | 龍               |
| 04  | ARCANE HORSE | `04:54:46:82:7E:24:91` | `104`        | 馬               |
| 05  | GOLD SLIME   | `04:54:45:82:7E:24:91` | `105`        | 金（ネタ）       |
| 06  | GILDED FOX   | `04:54:44:82:7E:24:91` | `106`        | 成銀             |
| 07  | GILDED STAG  | `04:54:43:82:7E:24:91` | `107`        | 成桂             |
| 08  | GILDED WOLF  | `04:54:42:82:7E:24:91` | `108`        | 成香             |
| 09  | GOLDEN MOUSE | `04:54:41:82:7E:24:91` | `109`        | と金             |
| 10  | PROMOTE MODE | `04:54:40:82:7E:24:91` | `110`        | NULL(成りトグル) |

登録済み: `src/game/TagImageRegistry.h`（10 UID）。NULL (#10) で成りトグル、`PromotedMode.h` + Glass OLED に `NARI ON` / `NORMAL` 表示。
