# ブロック崩し基板 (BlockBreaker)

34 × 54 mm の両面基板です。表面にOLEDとゴムボタン用の接点、裏面に部品と電池があります。
裏面の部品はJLCPCBの実装サービスで取り付けてもらう前提です。

| ファイル | 内容 |
|---|---|
| `gen_board.py` | 基板データを生成するスクリプト (部品配置・自動配線・GNDベタ) |
| `export_jlcpcb.py` | JLCPCB発注用のファイルを出力するスクリプト |
| `render_png.py` | 配線確認用の簡易画像を出力するスクリプト |
| `BlockBreaker.kicad_pcb` / `.kicad_pro` | KiCad 10 の基板データ (KiCadで確認し、変更は生成元に反映します) |
| `jlcpcb/BlockBreaker_gerber.zip` | 基板製造用データ (Gerber + ドリル) |
| `jlcpcb/BlockBreaker_bom.csv` | 部品表 (実装サービス用) |
| `jlcpcb/BlockBreaker_cpl.csv` | 部品の座標 (実装サービス用) |
| `render_top.png` / `render_bottom.png` | 完成イメージ |
| `../case/` | 3Dプリント用のケースとゴムボタン (説明は `../case/README.md`) |

基板を修正したときは、`pcb/` で次の順に実行し直します。KiCad 10 の Python と NumPy、フットプリントライブラリが必要です。標準の場所と違う場合は `KICAD10_FOOTPRINT_DIR` にライブラリのディレクトリ、`KICAD_CLI` に実行ファイルを指定してください。

`gen_board.py` は登録済みの `.kicad_pro` を使い、配線後に GND ベタを張り直して DRC を実行します。`export_jlcpcb.py` は実装指定と LCSC 番号を照合し、出力前にも DRC を実行します。検査に失敗したら原因を直し、出力済みの古いデータを発注しないでください。

```
"C:\Program Files\KiCad\10.0\bin\python.exe" gen_board.py
"C:\Program Files\KiCad\10.0\bin\python.exe" export_jlcpcb.py
```

## 回路 (接続表)

| PIC16F18326 (SOIC-14) | 機能 | 接続先 |
|---|---|---|
| 1 VDD | 電源 | 電池+、C1 (0.1µF) |
| 2 RA5 | SOUND | R4 (330Ω) → Q1ベース |
| 4 RA3 | MCLR | R1 (10kΩ) でVDDへ、ICSP 1番 |
| 5 RC5 | LBTN | 左ボタン接点、C4 (0.1µF) |
| 8 RC2 | SDA | OLED SDA、R3 (4.7kΩ) でVDDへ |
| 9 RC1 | SCL | OLED SCL、R2 (4.7kΩ) でVDDへ |
| 10 RC0 | RBTN | 右ボタン接点、C5 (0.1µF) |
| 12 RA1 | PGC | ICSP 5番 |
| 13 RA0 | PGD | ICSP 4番 |
| 14 VSS | GND | |

- ブザー: VDD → R5 (33Ω) → ブザー → Q1コレクタ、Q1エミッタ → GND。ブザーと並列に保護用ダイオードD1
  (R5は、CR2032から大きな電流が流れて電圧が下がりマイコンがリセットされるのを防ぐため)
- OLED: 上から GND / VCC / SCL / SDA (ピンが画面の右側に来る向き)
- ICSP: 1 MCLR / 2 VDD / 3 GND / 4 PGD / 5 PGC (PICkitの並び。6番は未接続)
- 電源のパスコン: C1, C2 (0.1µF)、C3, C6 (4.7µF)

ピンの割り当ては試作と同じなので、ソフトの変更は不要です。

## 部品

### JLCPCBが実装する部品 (裏面)

| 部品番号 | 部品 | LCSC | 区分 |
|---|---|---|---|
| U1 | PIC16F18326-I/SL (SOIC-14) | C640974 | Extended |
| BT1 | 電池ホルダー Keystone 3034 (CR2032用) | C5213768 | Extended |
| BZ1 | 電磁ブザー MLT-8530 (8.5mm角、他励式) | C94599 | Extended |
| Q1 | MMBT3904 (2SC1815の代わり) | C20526 | Basic |
| D1 | 1N4148W | C81598 | Basic |
| R1 | 10kΩ 0603 | C25804 | Basic |
| R2, R3 | 4.7kΩ 0603 | C23162 | Basic |
| R4 | 330Ω 0603 | C23138 | Basic |
| R5 | 33Ω 0603 | C23140 | Basic |
| C1, C2, C4, C5 | 0.1µF 0603 | C14663 | Basic |
| C3, C6 | 4.7µF 0603 | C19666 | Basic |

Extended部品は1種類につき約$3の追加料金がかかります (3種類で約$9)。

### 自分で用意する部品

- OLEDモジュール (0.96インチ、4ピンI2C、SSD1306、GND-VCC-SCL-SDA の並び) … 基板の表からピンヘッダで取り付け
- 導電ゴムパッド 直径5mm × 2 (3DプリントしたTPUのボタンの裏に貼る) … 検索語: 「リモコン 修理 導電ゴム」「carbon pill」
- M2 × 10mm なべタッピングネジ × 4 (ケース用)
- M2 × 4mm なべタッピングネジ × 1 (電池フタ用。6mm は長すぎて基板裏の C5 に届く)
- CR2032 電池
- (書き込み用) 6ピンのピンヘッダ、またはPICkitのケーブルを押し当てて書き込む

## JLCPCBでの注文手順

1. https://jlcpcb.com でアカウントを作成してログイン
2. 「Order Now」で `jlcpcb/BlockBreaker_gerber.zip` をアップロード (サイズ 34 × 54 mm、2層は自動で認識されます)
3. 基板の設定
   - Layers: 2 / PCB Qty: 5 / PCB Thickness: 1.6mm / PCB Color: お好み
   - **Surface Finish: ENIG** (ゴムボタンの接点を金メッキにするため。必ず選ぶ)
   - その他は初期値のまま
4. 「PCB Assembly」をONにする
   - PCBA Type: **Economic**
   - Assembly Side: **Bottom Side** (部品は裏面のみ)
   - PCBA Qty: 2 (最低数。5枚全部に付けてもらうことも可能)
5. 次の画面で `BlockBreaker_bom.csv` と `BlockBreaker_cpl.csv` をアップロード
6. 部品が全て見つかったことを確認し、**部品の向きのプレビューを必ず確認**
   - 裏面実装はKiCadとJLCPCBで回転角の基準が違うことがあります。特に U1 (PICの1番ピンの印)、Q1、D1 (カソードの帯)、BZ1 の向きを、プレビューの赤い点 (1番ピン) と基板のシルクで照らし合わせ、ずれていればその画面で回転を直せます
7. 注文

費用の目安 (時期によって変わります): 基板5枚 (ENIG) + 2枚の実装で およそ $30〜45 + 送料

## 組み立て

1. OLEDモジュールを基板の**表**に、ピンが右側に来る向きで取り付ける (ピン: 上から GND / VCC / SCL / SDA)
2. ICSP端子にはケースと干渉するピンヘッダを固定せず、書き込み時だけ押し当てる
3. `../case/` のケースとボタンシートを3Dプリントし、`../case/README.md` の手順で組み立てる
4. 電池は裏ケースの電池フタ (ネジ1本) を開けて、裏面のホルダーに基板の上端側から差し込む

## 注意事項

- **PICkitで書き込むときは電池を外す** (PICkitの電源と電池がぶつかるのを防ぐため)
- ブザー (MLT-8530) のパッド形状は、同じ8.5mm角4端子の CUI CMT-8504 の形状を流用しています。発注前にJLCPCBのプレビューでパッドとの位置関係を確認してください
- OLEDモジュールの外形は 27.5 × 27.8 mm と想定しています。ケースを設計するときは、実物を測って合わせてください (基板データの F.Fab 層に想定外形があります)
- ネジ穴は M2 用 (φ2.2 mm) が四隅にあります
- ブザーは試作の電子ブザー (発振回路内蔵) と違い、マイコンが出す周波数で鳴ります。一番よく鳴る周波数は約2.7kHzなので、音が小さい場合は `config.h` の `SOUND_PERIOD_NORMAL` を `SOUND_PERIOD(2700UL)` (約2.7kHz) に変えると大きくなります
