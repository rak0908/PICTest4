# 発注手順書 (BlockBreaker)

必要な部品の一覧は [BOM.md](BOM.md)、発注前の確認点は [PCB_REVIEW.md](PCB_REVIEW.md) を参照してください。

## 全体の流れ

| 手順 | 内容 | 目安の期間 |
|---|---|---|
| 0 | 発注前の準備 (データの確認) | — |
| 1 | JLCPCB に基板 + 部品実装を注文 | 製造 5〜7日 + 配送 1週間前後 |
| 2 | OLED・導電ゴムなどを購入 | 国内通販 数日 / AliExpress 2〜3週間 |
| 3 | ケースを3Dプリント | 数時間 |
| 4 | 届いたら検品・組み立て・書き込み | — |

手順1〜3は並行して進められます。海外通販の部品は届くまで時間がかかるので、先に注文しておくと待ち時間が減ります。

## 0. 発注前の準備

1. 基板を直した場合は、データを作り直す (直していなければ不要)

   ```bash
   cd pcb
   "C:\Program Files\KiCad\10.0\bin\python.exe" gen_board.py
   "C:\Program Files\KiCad\10.0\bin\kicad-cli.exe" pcb drc --refill-zones --save-board BlockBreaker.kicad_pcb
   "C:\Program Files\KiCad\10.0\bin\python.exe" export_jlcpcb.py
   ```

2. DRC の結果が「違反 0件・未配線 0件」であることを確認
3. 次の3ファイルがそろっていることを確認
   - `pcb/jlcpcb/BlockBreaker_gerber.zip` (基板の製造データ)
   - `pcb/jlcpcb/BlockBreaker_bom.csv` (部品表)
   - `pcb/jlcpcb/BlockBreaker_cpl.csv` (部品の座標)

## 1. JLCPCB への注文 (基板 + 部品実装)

### 1-1. 基板の注文
1. https://jlcpcb.com にログイン (アカウントがなければ作成)
2. 「Order Now」→「Add gerber file」で `BlockBreaker_gerber.zip` をアップロード
3. 自動で読み取られた値を確認: **2層 / 34 × 54 mm**
4. 設定 (書いていない項目は初期値のまま)

   | 項目 | 設定 | 理由 |
   |---|---|---|
   | Base Material | FR-4 | |
   | Layers | 2 | |
   | PCB Qty | 5 (最小) | |
   | PCB Thickness | 1.6 mm | ケースの寸法が 1.6mm 前提 |
   | PCB Color | お好み (緑が最安・最速) | |
   | **Surface Finish** | **ENIG** | ゴムボタンの接点と電池の − 接点を金メッキにするため。**必ず選ぶ** |
   | Mark on PCB (注文番号) | **Specify a location** | シルクの `JLCJLCJLCJLC` の位置 (OLED の下) に印刷させる |

### 1-2. 部品実装 (PCB Assembly)
1. 「PCB Assembly」を ON
2. 設定

   | 項目 | 設定 |
   |---|---|
   | PCBA Type | **Economic** |
   | Assembly Side | **Bottom Side** (部品はすべて裏面) |
   | PCBA Qty | 2 (最小。5枚すべてに実装も可) |
   | Tooling holes | Added by JLCPCB |
   | Confirm Parts Placement | ON (配置の確認を依頼する。少額の追加料金) |

3. 「NEXT」で基板のプレビューを確認し、次の画面で `BlockBreaker_bom.csv` と `BlockBreaker_cpl.csv` をアップロード

### 1-3. 部品の確認
1. BOM 画面で、**16部品すべてが見つかり、在庫があること** を確認
   - 在庫切れの部品があれば、同じ値・同じパッケージの代替品 (Basic を優先) を検索して選び直す
   - 電池ホルダー (C5213768)、PIC (C640974)、ブザー (C94599) は Extended 部品。代わりが少ないので在庫を特に確認する
2. 部品配置のプレビューで **向きを必ず確認** (裏面実装は回転がずれることがある)

   | 部品 | 確認方法 |
   |---|---|
   | U1 (PIC) | 部品の1番ピン (赤い点) が、シルクの1番ピンの印に合っているか |
   | D1 | カソード (帯) が R5 / BZ1 の + 側 (BZP) にあるか |
   | Q1 | 3本の足がパッドに乗っているか |
   | BZ1 | 端子がパッドに乗り、+ 端子が BZP 側にあるか ([PCB_REVIEW.md](PCB_REVIEW.md) 1項) |
   | BT1 | 開口部が基板の上端側 (部品のない側) を向いているか |

   ずれている部品は、その画面で回転させて直せます。
3. 「Save to cart」でカートに入れる

### 1-4. 支払い・発送
1. 配送方法を選ぶ (OCS / DHL など。速さと送料で選ぶ)
2. 支払いを済ませる
3. 「Confirm Parts Placement」を ON にした場合、JLCPCB のエンジニアから配置確認のメールが届くので、内容を確認して承認する

費用の目安 (時期・為替で変わります): 基板5枚 (ENIG) + 2枚の実装 で **約 $30〜45 + 送料**

## 2. 自分で用意する部品の購入

[BOM.md](BOM.md) の「B. 自分で購入する部品」を購入します。

- **OLED は購入前に必ず商品写真でピン順を確認** (GND-VCC-SCL-SDA の順のもの)。予備に2個買っておくと安心
- 導電ゴムパッドは直径5mm を選び、届いたら直径と厚さを測る (`case.scad` の `PILL_D` / `PILL_T` に反映)
- 電池フタのネジは M2×4mm (または ×5mm) を用意

## 3. ケースの3Dプリント

1. 導電ゴムパッドと OLED の寸法を測り、必要なら `case/case.scad` の先頭の数値を直して STL を出力し直す
2. [case/README.md](../case/README.md) の設定で5つの部品を印刷する (ボタンシートだけ TPU)
3. 自分でプリンタを持っていない場合は、JLCPCB の3Dプリントサービス (JLC3DP) や DMM.make などの印刷サービスに STL を注文する

## 4. 届いたら (検品・組み立て・書き込み)

1. **検品**: 基板の部品の付き忘れ・向き (U1, D1) を目で確認。テスターで VDD-GND 間がショートしていないことを確認
2. **OLED の取り付け**: 基板の表に、ピンが右側に来る向きで取り付けてはんだ付けし、上に出たピンを短く切る
3. **書き込み**: 電池を外した状態で PICkit を ICSP 端子 (1番 = MCLR。四角いパッドの側、シルクの「1:MCLR」) に当て、`firmware.production.hex` を書き込む
   (MPLAB X でビルドするか、MPLAB IPE で hex を書き込む。PICkit から 3.0〜3.3V を供給する設定にする)
4. **動作確認**: 電池を入れてボタンを押し、タイトル画面と音を確認
5. **ケースの組み立て**: [case/README.md](../case/README.md) の手順で組み立てる

## 注文時のチェックリスト

- [ ] DRC 違反 0件 (基板を直した場合)
- [ ] Surface Finish = **ENIG**
- [ ] Mark on PCB = Specify a location
- [ ] PCB Assembly = ON、Assembly Side = **Bottom Side**
- [ ] BOM の 16部品すべてに在庫あり
- [ ] U1・D1・Q1・BZ1・BT1 の向きをプレビューで確認
- [ ] OLED のピン順が GND-VCC-SCL-SDA
- [ ] 電池フタのネジは M2×4mm (または ×5mm)
