# PICTest4 — BlockBreaker (ブロック崩しゲーム機)

PIC16F18326 と 0.96インチ OLED (SSD1306) で動く、CR2032 電池1個の手のひらサイズのブロック崩しゲーム機です。
ソフト (ファームウェア)・電子基板・ケースの3つのプロジェクトをこのリポジトリでまとめて管理します。

| 項目 | 内容 |
|---|---|
| マイコン | Microchip PIC16F18326-I/SL (SOIC-14、内蔵発振 32MHz) |
| 表示 | 0.96インチ OLED 128×64 (SSD1306, I2C)。90度回して縦長 64×128 で使用 |
| 入力 | 左右2つのゴムボタン (基板の櫛形接点 + 導電ゴムパッド) |
| 音 | 電磁ブザー MLT-8530 (トランジスタ駆動、PWM) |
| 電源 | CR2032 (3V)。無操作30秒でスリープ、ボタンで復帰 |
| 基板 | 34 × 54 mm 両面、JLCPCB で製造・裏面実装 |
| ケース | 3Dプリント (PLA/PETG + ボタンシートは TPU) |

## 操作と異常時の動作

左右どちらかで起動し、タイトル表示から約1秒後にどちらかを押すと開始します。プレイ中の同時押しではパドルは動きません。結果画面では左で再挑戦、右または同時押しでタイトルに戻ります。無操作の判定は全画面共通で、400フレーム（約30秒に描画時間を加えた時間）です。スリープから復帰するとタイトルに戻ります。

OLED の通信異常や表示データの不正を検出した場合、再送せずに音とマイコンの動作を止めます。直前の表示が残る場合があります。配線や電源を確認してから電源を入れ直してください。

## フォルダ構成

```
PICTest4/
├── README.md            … このファイル (全体の概要)
├── .gitignore           … 3プロジェクト共通の除外設定
├── docs/
│   ├── BOM.md           … 必要な部品の一覧 (全プロジェクト分)
│   ├── ORDERING.md      … 発注手順書 (基板・部品・3Dプリント)
│   └── PCB_REVIEW.md    … 基板設計のチェック結果と注意点
├── firmware/            … PICのプログラム (MPLAB X プロジェクト "Test4")
├── tests/               … ホスト用の回帰テストと PIC の代替入出力
├── pcb/                 … 電子基板 (KiCad 10 + 生成スクリプト、JLCPCB発注データ)
└── case/                … ケースとボタンシート (OpenSCAD + 印刷用STL)
```

### firmware/ — PICマイコンのソースコード

| ファイル | 内容 |
|---|---|
| `main.c` | 初期化、メインループ (更新後に75ms待機)、スリープ制御 |
| `game.c/.h` | 状態管理 (スリープ → タイトル → ゲーム → ゲームオーバー)、効果音 |
| `screen_title.c` / `screen_game.c` / `screen_gameover.c` | 画面ごとの処理 |
| `oled_driver.c/.h` | SSD1306 ドライバ (I2C、画面回転、5×7フォント) |
| `config.h` | クロック・画面サイズ・タイミング・音の定数 |
| `mcc_generated_files/` | MCC が生成したドライバ (**手で編集しない**。変更は MCC から行う) |
| `Test4.mc3` | MCC の設定ファイル |
| `nbproject/`, `Makefile` | MPLAB X のプロジェクト設定 |
| `memo.txt` | 設計メモとコーディングルール |

- 開発環境: MPLAB X IDE v6.25 / XC8 v3.10 / MCC (Melody)
- 書き込み: PICkit 4/5 等 (ICSP、低電圧書き込み LVP 有効)
- ビルド: MPLAB X で `firmware` フォルダをプロジェクトとして開き、Build。出力は `firmware/dist/default/production/firmware.production.hex`

### pcb/ — 電子基板

基板データは **`gen_board.py` から自動生成** しています (部品配置・自動配線・GNDベタ)。回路図ファイル (.kicad_sch) はなく、接続は `gen_board.py` と `pcb/README.md` の接続表が正です。

| ファイル | 内容 |
|---|---|
| `gen_board.py` | 基板データ生成 (KiCad 付属の Python で実行) |
| `export_jlcpcb.py` | JLCPCB 発注用ファイル (Gerber zip / BOM / CPL) の出力 |
| `render_png.py` | 確認用画像の出力 |
| `BlockBreaker.kicad_pcb` / `.kicad_pro` | KiCad 10 の基板データ |
| `jlcpcb/` | 発注用データ (`BlockBreaker_gerber.zip`, `_bom.csv`, `_cpl.csv`) |
| `render_top.png` / `render_bottom.png` | 完成イメージ |

詳細 (回路の接続表、再生成コマンド) は [pcb/README.md](pcb/README.md) を参照。

### case/ — 3Dモデル (ケース)

| ファイル | 材料 | 内容 |
|---|---|---|
| `case.scad` | | 元データ (OpenSCAD)。先頭の寸法を変えて作り直せる |
| `BlockBreaker_front.stl` | PLA/PETG | 表ケース (OLED窓・ボタン穴・ICSPスリット) |
| `BlockBreaker_back.stl` | PLA/PETG | 裏ケース (ネジ穴・ブザー音穴・電池フタ開口) |
| `BlockBreaker_door.stl` | PLA/PETG | 電池フタ |
| `BlockBreaker_spacer.stl` | PLA/PETG | スペーサー枠 |
| `BlockBreaker_keypad.stl` | TPU 95A | ボタンシート |

詳細 (印刷設定、組み立て、寸法調整) は [case/README.md](case/README.md) を参照。

## 回路の概要

```
           CR2032 (BT1) ── VDD ─┬─ C1/C2 0.1µF, C3/C6 4.7µF ── GND
                                │
   ┌────────────── PIC16F18326 (U1) ──────────────┐
   │ RC1/SCL, RC2/SDA ──(R2,R3 4.7k pull-up)── OLED (J1: GND/VCC/SCL/SDA)
   │ RC5/LBTN ── 左ボタン接点 (SW1) + C4 0.1µF  (内部プルアップ)
   │ RC0/RBTN ── 右ボタン接点 (SW2) + C5 0.1µF  (内部プルアップ)
   │ RA5/SOUND(PWM6) ── R4 330Ω ── Q1 MMBT3904 ── ブザー BZ1 (R5 33Ω, D1 1N4148W)
   │ RA3/MCLR, RA0/PGD, RA1/PGC ── ICSP (J2)    (MCLR は R1 10k で VDD へ)
   └───────────────────────────────────────────────┘
```

## 製作の流れ

1. **部品をそろえる** … [docs/BOM.md](docs/BOM.md)
2. **発注する** (JLCPCB に基板+実装、OLED などは個別購入、ケースは3Dプリント) … [docs/ORDERING.md](docs/ORDERING.md)
3. **組み立てる** … OLED をはんだ付け → ケースに収める ([pcb/README.md](pcb/README.md) / [case/README.md](case/README.md))
4. **書き込む** … 電池を外し、PICkit を ICSP 端子に当てて `firmware.production.hex` を書き込む

基板の設計チェック結果と、発注前に確認すべき点は [docs/PCB_REVIEW.md](docs/PCB_REVIEW.md) にまとめています。

## 回帰テスト

リポジトリ直下で実行します。通常の検査はコミット済みの基板、部品一覧、発注データ、STL を読みます。基板と印刷データの生成は行いません。

- `make -C tests` で C99 コンパイラを使い、画面遷移・スリープ・全初期位置からのクリア・OLED 異常時の停止を検査します。入出力はホストで模擬します。実機用 HEX は別途 XC8 でビルドしてください。
- KiCad 10 の Python で `PYTHONPATH=pcb python3 tests/test_production.py -v` を実行します。Windows のコマンドプロンプトでは先に `set PYTHONPATH=pcb` を実行し、[基板の手順](pcb/README.md) に記載の Python を使います。

## Git で管理しないもの

`.gitignore` で次のものを除外しています。どれも再生成できるか、PCごとの設定です。

- ファームウェアのビルド成果物 (`build/`, `dist/`, `*.p1` など)、MPLAB X の個人設定 (`nbproject/private/`, `Makefile-local-*.mk`)、ログ
- KiCad のバックアップ・ロック・個人表示設定 (`*-backups/`, `*.lck`, `*.kicad_prl`, `fp-info-cache`)
- `pcb/jlcpcb/gerber/` (同じ内容が `BlockBreaker_gerber.zip` に入っているため zip のみ管理)
- スライサーの出力 (`*.gcode` など)、OS/エディタのファイル (`.vscode/`, `Thumbs.db` など)

発注用データ (`pcb/jlcpcb/*.zip, *.csv`) と印刷用 STL は、ツールがなくてもすぐ使えるよう管理対象にしています。
