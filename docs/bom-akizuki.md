# 秋月電子通商 部品リスト

Pico BTKM Selector を秋月電子通商で揃える場合の候補である。価格・在庫・販売コードは
2026-11-30 時点の秋月オンラインのもの。発注前に在庫と寸法を確認する。
PCB は JLCPCB に発注するので、このリストには含めない。

## 部品表

| 記号 | 部品 | 仕様 | 数量 | 秋月販売コード | 備考 |
| --- | --- | --- | --- | --- | --- |
| U1 | Raspberry Pi Pico WH | SC0919、ピンヘッダー実装済み | 1 | [118086](https://akizukidenshi.com/catalog/g/g118086/) | v1 の標準 |
| U1-alt | Raspberry Pi Pico 2 WH | SC1634、RP2350 | 1 | [130399](https://akizukidenshi.com/catalog/g/g130399/) | 任意。v1 では使わない |
| J3 | Pico 用ピンソケット | 1×20、2.54 mm、高さ 8.5 mm、左右セット | 1 セット | [117585](https://akizukidenshi.com/catalog/g/g117585/) | 1 セットで 2 本。Pico の列間 17.78 mm に合う。リード長 6.1 mm は [117584](https://akizukidenshi.com/catalog/g/g117584/) |
| J1, J2 | USB-A メス | A タイプ、L 型、基板取付、スルーホール、4 ピン | 2 | [111551](https://akizukidenshi.com/catalog/g/g111551/) | フットプリントは Molex 67643 用。111551 のピン/シェル寸法を実部品で確認する。[100160](https://akizukidenshi.com/catalog/g/g100160/) も候補 |
| J4 | ピンヘッダー | 1×4、2.54 mm、ストレート | 1 | [103950](https://akizukidenshi.com/catalog/g/g103950/) | UART 用。任意実装 |
| SW1〜SW5 | タクトスイッチ | 6 mm 角、モーメンタリー、スルーホール | 5 | [109825](https://akizukidenshi.com/catalog/g/g109825/) | 4.5 mm ピッチ。基板の `SW_PUSH_6mm_H4.3mm` と高さ/キャップを確認する |
| SW6 | スライドスイッチ | 1 回路 2 接点、ON-ON、基板用 | 1 | [115707](https://akizukidenshi.com/catalog/g/g115707/) | 2.5 mm ピッチ。基板の CK OS102011MS2Q とノブ/ピンを確認する |
| LED1〜LED4 | LED | 3 mm、緑、砲弾型、スルーホール | 4 | [103461](https://akizukidenshi.com/catalog/g/g103461/) | 緑色 |
| F1, F2 | リセッタブルヒューズ | 0.5 A 保持、1 A トリップ、60 V、ラジアル | 2 | [112628](https://akizukidenshi.com/catalog/g/g112628/) | Bourns MF-R050。基板ローカルの MF-R050 フットプリントに合う |
| R1〜R4 | 抵抗 | 22 Ω、1/4 W、1% | 4 | [108516](https://akizukidenshi.com/catalog/g/g108516/) | 小型 1/4 W。リード長を確認する |
| R5〜R8 | 抵抗 | 15 kΩ、1/4 W、1% | 4 | [108552](https://akizukidenshi.com/catalog/g/g108552/) | 小型 1/4 W |
| R9〜R12 | 抵抗 | 1 kΩ、1/4 W、1% | 4 | [108535](https://akizukidenshi.com/catalog/g/g108535/) | 小型 1/4 W |
| C1〜C8 | セラミックコンデンサ | 0.1 µF、50 V、5 mm ピッチ | 8 | [131603](https://akizukidenshi.com/catalog/g/g131603/) | 本体径 6.5 mm。基板の 5 mm 径フットプリントより大きい。隣接部品との間隔を確認する |
| C9, C10 | 電解コンデンサ | 10 µF、16 V、ラジアル | 2 | [110590](https://akizukidenshi.com/catalog/g/g110590/) | 径 4 mm、1.5 mm ピッチ。基板の `CP_Radial_D5.0mm_P2.00mm` とはリードピッチが違う。フットプリント変更かリード曲げが必要 |
| C11 | 電解コンデンサ | 100 µF、16 V、ラジアル | 1 | [110271](https://akizukidenshi.com/catalog/g/g110271/) | 径 5 mm、2 mm ピッチ。基板のフットプリントに合う |
| ESD1, ESD2 | ESD 保護 | USBLC6-2SC6、SOT-23-6 | 2 | — | 秋月では USBLC6-2SC6 を確認できず。DigiKey 版の [bom-digikey.md](bom-digikey.md) を参照する。[DF2B5M5CT](https://akizukidenshi.com/catalog/g/g132048/) は 1 ライン用で、そのままの代替にはならない |
| — | M3 プラネジ | 3 mm、8 mm | 4 | [110359](https://akizukidenshi.com/catalog/g/g110359/) | 取り付け穴 3.2 mm 用 |
| — | M3 六角ナット | 3 mm | 4 | [103584](https://akizukidenshi.com/catalog/g/g103584/) | プラネジと組み合わせる |
| — | PCB | JLCPCB 2 層、85×80 mm | 5 枚 | — | JLCPCB に発注する |

## 注意

- 抵抗は 5% でも可。R1〜R4 の 22 Ω は手持ちがあれば購入不要。数量は最小で、余剰は予備としてよい。

- **Pico のソケット**: Pico の 2 列は 17.78 mm 間隔である。一般的な 2×20 ソケットは列間 2.54 mm なので使えない。秋月の 117585 は 1×20 を左右セットにした Pico 用で、これを使う。
- **USB-A コネクタ**: 111551 は A メス、L 型、基板取付、スルーホールの候補だが、基板のフットプリントは Molex 67643 用である。ピン配置、シェル足、基板からの距離を実部品で確認する。合わない場合はフットプリントを作り直す。
- **タクトスイッチ/スライドスイッチ**: 秋月の候補はピッチが近いが、高さ、ノブの向き、キャップ寸法が設計と一致するか確認する。
- **C9/C10**: 秋月の 10 µF 16 V は 4 mm 径、1.5 mm ピッチで、基板の 5 mm 径、2 mm ピッチのフットプリントにそのまま入らない。5 mm 径/2 mm ピッチの品を他店で探すか、フットプリントを変更する。
- **C1〜C8**: 131603 は 6.5 mm 径で、基板の 5 mm 径シルクより大きい。C1〜C5 は 7.2 mm 間隔なので、隣と近い。実装前に干渉を確認する。
- **ESD1/ESD2**: USBLC6-2SC6 は秋月で扱いを確認できなかった。マルツ、DigiKey、RS、Mouser などで調達する。DF2B5M5CT は 1 ライン用の TVS で、SOT-23-6 の USBLC6 とはピン/フットプリントが違う。
- 価格、在庫、販売コードは変わる。発注前に秋月の商品ページで確認する。
