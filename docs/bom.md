# 部品表

秋月電子通商で揃える場合の候補は [bom-akizuki.md](bom-akizuki.md)、DigiKey で揃える場合の BOM は [bom-digikey.md](bom-digikey.md) にまとめた。

設計レビュー前の候補である。在庫、価格、パッケージの寸法は確認していない。マルツオンラインで揃う部品を優先し、在庫切れの場合は同等品で代替する。型番は候補であり、発注前にデータシートでピン配列と寸法を確認する。

## 主要部品

| 記号 | 部品 | 仕様 | 数量 | 購入先候補 | 備考 |
| --- | --- | --- | --- | --- | --- |
| U1 | Raspberry Pi Pico WH | SC0919、RP2040、ピンヘッダー実装済み | 1 | [RASPBERRYPI-PICO-WH](https://www.marutsu.co.jp/pc/i/2737056/) | マルツコード M0273-7056。技適 008-220422。v1 の標準 |
| U1-alt | Raspberry Pi Pico 2 WH | SC1634、RP2350、ピンヘッダー実装済み | 1 | [RPI-SC1634](https://www.marutsu.co.jp/pc/i/3656658/) | 同じ 1×20 ソケット 2 本。技適 020-240399。v1 では使わない |
| J1, J2 | USB-A メス | USB 2.0、4 ピン、右アングル、スルーホール | 2 | [Molex 67643-3911](https://www.marutsu.co.jp/pc/i/2567364/) | 4 ピンであることを発注前に確認する |
| J3 | ピンソケット | 1×20、2.54 mm、高さ 8.5 mm | 2 | [秋月 117585](https://akizukidenshi.com/catalog/g/g117585/) | Pico の列間は 17.78 mm。2×20 の 1 個組は使わない。秋月 117585 は 1 セット (左右 2 本) |
| J4 | ピンヘッダー | 1×4、2.54 mm、ストレート | 1 | [2130S1*4GSE](https://www.marutsu.co.jp/pc/i/60528/) | UART 用。任意実装 |
| SW1〜SW5 | タクトスイッチ | 6 mm 角、ステム高さ 4.3 mm、スルーホール | 5 | [Alps SKHHAJA010](https://www.marutsu.co.jp/pc/i/1572300/) | 押し心地と高さを確認する |
| SW6 | スライドスイッチ | SPDT、ON-ON、基板用、スルーホール | 1 | [SS-12SDP2](https://www.marutsu.co.jp/pc/i/14846/) | SEQ/MULTI の切り替え |
| LED1〜LED4 | LED | 3 mm、緑、砲弾型、スルーホール | 4 | [Kingbright L-7104GD](https://www.marutsu.co.jp/pc/i/2708202/) | 順方向電圧 2.5 V、25 mcd |
| F1, F2 | リセッタブルヒューズ | 0.5 A 保持、1 A 動作、60 V、ラジアル | 2 | [Bourns MF-R050](https://www.marutsu.co.jp/pc/i/2575695/) | 高さ 13.7 mm。ZENAIM の 500 mA を連続で引く場合は 0.75 A 保持品を検討する |
| ESD1, ESD2 | ESD 保護 | USBLC6-2SC6、SOT-23-6、5 V | 2 | [ST USBLC6-2SC6](https://www.st.com/resource/en/datasheet/usblc6-2.pdf) | D+/D- と VBUS をクランプ。SOT-23-6 だけ SMD |
| R1〜R4 | 抵抗 | 22 Ω、1%、1/4 W、リード | 4 | [KOA MF1/4CC22R0F](https://www.marutsu.co.jp/pc/i/1285/) | USB の直列抵抗 |
| R5〜R8 | 抵抗 | 15 kΩ、1%、1/4 W、リード | 4 | [KOA MFS1/4CC1502F](https://www.marutsu.co.jp/pc/i/13428/) | USB のプルダウン |
| R9〜R12 | 抵抗 | 1 kΩ、1%、1/4 W、リード | 4 | [GB-MFR-1/4W-1001*100](https://www.marutsu.co.jp/pc/i/605441/) | 100 本入 |
| C1〜C8 | セラミックコンデンサ | 100 nF (0.1 µF)、50 V、リード | 8 | [K104K15X7RF5TH5V](https://www.marutsu.co.jp/pc/i/2574233/) | ボタン 5 つ、スライド 1 つ、下流ポート 2 つ |
| C9, C10 | 電解コンデンサ | 10 µF、16 V、ラジアル | 2 | [EKMG160ELL100ME11D](https://www.marutsu.co.jp/pc/i/1661168/) | 下流ポートのバルク |
| C11 | 電解コンデンサ | 100 µF、16 V、ラジアル、5 mm 径、2 mm ピッチ | 1 | [秋月 110271](https://akizukidenshi.com/catalog/g/g110271/) | 上流 VBUS のバルク。DigiKey 版は ECA-1CHG101I（6.3 mm 径）を使い、リードを曲げる |
| — | 基板 | JLCPCB 2 層、1.6 mm、FR-4、HASL、緑レジスト、白シルク、85×80 mm 長方形 | 5 枚 | [JLCPCB](https://jlcpcb.com/) | PCB のみ。PCBA なし。最小ロット 5 枚 |
| — | M3 ねじ、ナット | 長さ 8 mm 程度 | 4 組 | マルツの汎用品 | 基板の固定用 |

抵抗は 1% を候補にしているが、5% でも可。数量は最小で、余剰は予備としてよい。

KMG の 100 µF 16 V は生産終了のため、C11 は 5 mm 径、2 mm ピッチの秋月 110271 を候補にした。DigiKey 版は ECA-1CHG101I（6.3 mm 径、2.5 mm ピッチ）を使い、C11 のリードを曲げて実装する。

J3 の Pico ソケットは、Pico の 2 列が 17.78 mm 間隔なので、1×20 の 2.54 mm ピンソケットを 2 本使う。一般的な 2×20 ソケットは列間が 2.54 mm で、この基板には入らない。

基板のフットプリントは KiCad 9 の標準ライブラリと基板ローカルの `footprints/` を使っている。Pico WH は `PicoBTKM:RaspberryPi_Pico_Common_THT`（標準フットプリントの courtyard をピン列だけに変更）、USB-A は `Connector_USB:USB_A_Molex_67643_Horizontal`、SW6 は `Button_Switch_THT:SW_Slide_SPDT_Straight_CK_OS102011MS2Q` を使う。F1/F2 は BOM の MF-R050 に合わせた 5.1 mm インラインの `PicoBTKM:Fuse_Bourns_MF-R050` を基板ローカルに置いている。ESD1/ESD2 は `PicoBTKM:SOT-23-6_Handsoldering` を使う。標準の SOT-23-6 よりパッドを長くし、courtyard を詰めたローカルコピーである。KiCad 標準の `Fuse_Bourns_MF-RHT050` はリードが 1.2 mm ずれるため使わない。リセッタブルヒューズは無極性である。候補の MF-R050 と SS-12SDP2 を載せる前に、本体寸法とノブの向きを実部品で確認する。

## 調達の方針

主要部品はマルツオンラインの品番を候補にしている。基板は JLCPCB に PCB のみを発注し、部品は手はんだする。ESD1/ESD2 の SOT-23-6 だけは SMD なので、ペーストとこて、またはドラッグはんだで実装する。マルツの商品ページは在庫切れや販売終了があるため、発注前に在庫を確認する。Pico WH は秋月電子通商の 118086 でもよい。Pico 2 WH は同じソケットに載るが、v1 では使わない。USB-A コネクタは種類が多いため、4 ピンの USB 2.0 メス、右アングル、スルーホールであることを最初に確認する。

抵抗とセラミックコンデンサもマルツのリード品を候補にしている。22 Ω と 15 kΩ は 1 本単位の 1% 品、1 kΩ は 100 本入を使う。100 nF と 0.1 µF は同じ値なので、C1〜C8 は 1 種類でまとめている。15 kΩ のプルダウンは USB の仕様上 ±5% で足りる。1% を候補にしているが、5% のカーボン抵抗でも可。

## 基板の発注 (JLCPCB)

基板は JLCPCB に PCB のみを発注する。PCBA は使わない。

| 項目 | 設定 |
| --- | --- |
| 層数 | 2 層 |
| 外形 | 85 mm × 80 mm |
| 板厚 | 1.6 mm |
| 材質 | FR-4 |
| 表面処理 | HASL（鉛フリー） |
| 銅箔 | 1 oz |
| ソルダレジスト | 緑 |
| シルク | 白 |
| 数量 | 5 枚（最小ロット） |
| 組立 | なし（PCB only） |

設計ルールは最小線幅・間隔 0.2 mm、最小穴径 0.3 mm、アニュラリング 0.3 mm、ソルダマスク 0.1 mm、シルク線幅 0.15 mm 以上を目安にする。Gerber とドリルファイルを出力し、JLCPCB の注文画面で外形、穴、レジスト、シルクをプレビューする。アンテナ keep-out は銅箔と部品の両方に適用する。

## 電源と電流の見積もり

| 負荷 | 電流の目安 |
| --- | --- |
| Pico WH (BLE 動作) | 50〜100 mA |
| ZENAIM KEYBOARD | 最大 500 mA（公称） |
| USB マウス | 50〜100 mA |
| LED 4 つ | 約 6 mA |
| 合計 | 最大 700 mA 程度 |

ZENAIM は MaxPower 500 mA を宣言している。上流の USB ポートは USB 3.0 の 900 mA 以上か、セルフパワーのハブを推奨する。USB 2.0 の 500 mA ポートでは、Pico WH と ZENAIM だけで上限に達する可能性がある。下流ポートのヒューズは 0.5 A 保持を候補にしているが、ZENAIM の実測電流が 500 mA に近い場合は 0.75 A 保持品に上げる。

## 発注前の確認事項

- USB-A 67643-3911 が 4 ピンの USB 2.0 メス、右アングル、スルーホールであること。
- Pico WH (SC0919) を使うか、Pico 2 WH (SC1634) を使うか。v1 は Pico WH を標準とする。
- USB-A コネクタのシールド足がスロット形状を要求するか。JLCPCB のスロット対応と追加費用を確認する。
- タクトスイッチ SKHHAJA010 のステム高さ 4.3 mm と、LED の頭がボタンより少し高くなること。
- スライドスイッチ SS-12SDP2 の外形、ノブの向き、基板の奥側への配置。
- ヒューズ MF-R050 の高さ 13.7 mm。リードを曲げて低くできるか、手前の操作領域から離せるか。
- ZENAIM の実測電流と、0.5 A か 0.75 A のヒューズ定格。
- ピンソケット 21602X20GSE の高さと、Pico WH の micro-B コネクタが基板の端から出るか。
- 電解コンデンサの径と高さが、手前の操作領域に干渉しないこと。
- JLCPCB の最小穴径、最小クリアランス、スロット対応。
- UART の 4 ピン穴の順番 (GND、TX、RX、3V3) と、USB-UART アダプタの 3.3 V 対応。
