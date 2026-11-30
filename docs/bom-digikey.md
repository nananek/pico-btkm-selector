# DigiKey 部品リスト

Pico BTKM Selector を DigiKey で揃える場合の BOM である。メーカー型番 (MPN) と数量を
`bom-digikey.csv` にまとめた。DigiKey の BOM ツールにアップロードすると、在庫、価格、
DigiKey の部品番号が解決される。

DigiKey の商品ページは自動取得を拒否するため、このリストでは在庫と価格を固定していない。
発注前に DigiKey の BOM ツールで確認する。PCB は JLCPCB に発注するので含めていない。

## BOM

| 記号 | 部品 | メーカー型番 | 数量 | 備考 |
| --- | --- | --- | --- | --- |
| U1 | Raspberry Pi Pico WH | `SC0919` | 1 | DigiKey の在庫を確認。なければ秋月 118086 |
| J3 | 1×20 ピンソケット | `PPTC201LFBN-RC` | 2 | Pico の列間 17.78 mm 用。2 本使う |
| J1, J2 | USB-A メス | `67643-3911` | 2 | Molex 67643。DigiKey 在庫が薄い場合は同等の 4 ピン右アングルを選ぶ |
| J4 | 1×4 ピンヘッダー | `PEC04SAAN` | 1 | UART 用。任意実装 |
| SW1〜SW5 | タクトスイッチ | `SKHHAJA010` | 5 | Alps 6 mm、ステム 4.3 mm |
| SW6 | スライドスイッチ | `OS102011MS2Q` | 1 | C&K SPDT |
| LED1〜LED4 | 3 mm 緑 LED | `L-7104GD` | 4 | Kingbright |
| F1, F2 | リセッタブルヒューズ | `MF-R050` | 2 | Bourns 0.5 A |
| R1〜R4 | 22 Ω 1/4 W 5% | `CF14JT22R0` | 4 | 22 kΩ と間違えない |
| R5〜R8 | 15 kΩ 1/8 W 5% | `CF18JT15K0` | 4 | 5% 可。3.3 V 用なので 1/8 W で十分 |
| R9〜R12 | 1 kΩ 1/4 W 5% | `CF14JT1K00` | 4 | 5% 可 |
| C1〜C8 | 0.1 µF 50 V | `K104K15X7RF5TH5V` | 8 | 5 mm ピッチ、5 mm 径相当 |
| C9, C10 | 10 µF 16 V | `EKMG160ELL100ME11D` | 2 | 5 mm 径、2 mm ピッチを確認 |
| C11 | 100 µF 16 V | `EKMG160ELL101ME11D` | 1 | 5 mm 径、2 mm ピッチを確認 |
| ESD1, ESD2 | USBLC6-2SC6 | `USBLC6-2SC6` | 2 | ST、SOT-23-6 |

## 数量と抵抗の許容

- 数量は基板 1 枚分の最小数である。10 本入や 4 個入りを買って余剰を予備にしてもよい。
- 抵抗は 5% で可。USB の 22 Ω 直列、15 kΩ プルダウン、1 kΩ LED 抵抗は、5% でも実用上問題ない。
- R1〜R4 は 22 Ω。22 kΩ と間違えない。

## 注意

- `SC0919` は Pico WH の型番。DigiKey の在庫がなければ秋月 118086 などで調達する。
- `67643-3911` は Molex の USB-A 右アングル。DigiKey の在庫が薄い場合は、4 ピン、右アングル、スルーホールの同等品を選び、フットプリントと寸法を確認する。
- `PPTC201LFBN-RC` は 1×20 の 2.54 mm ピンソケット。Pico の 2 列は 17.78 mm 間隔なので、2×20 ソケットは使わない。
- `SKHHAJA010` と `OS102011MS2Q` は設計のフットプリント候補。高さ、ノブ、ピッチを実部品で確認する。
- `EKMG160ELL100ME11D` と `EKMG160ELL101ME11D` は、基板の `CP_Radial_D5.0mm_P2.00mm` に合う径/ピッチか確認する。合わない場合はフットプリントを変更する。
- `USBLC6-2SC6` は SOT-23-6。ESD1/ESD2 のローカルフットプリントは手はんだ用のパッド長にしている。
- M3 ねじ、ナット、PCB はこの BOM に含めていない。M3 は DigiKey の汎用品、PCB は JLCPCB を使う。
- 価格と在庫は変動する。`bom-digikey.csv` を DigiKey の BOM ツールに読み込ませて確認する。
