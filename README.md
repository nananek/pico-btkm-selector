# Pico BTKM Selector

有線の USB キーボードとマウスを、4 台の Bluetooth ホストと 1 台の USB ホストの間で切り替えるガジェットです。Raspberry Pi Pico WH をソケットで載せる自作基板と、そのファームウェアで構成します。

> 状態: ファームウェアと基板設計を実装済み。実機検証前です。

## 特長

- 下流 USB-A ポートを 2 つ持ち、キーボードとマウスをそれぞれ接続する。USB-A は基板の奥の辺に 2 個並べ、Pico WH を隔てて手前に操作ボタンを置く。
- PIO による USB ホストを使う。RP2040 のネイティブ USB は上流ホスト向けの HID デバイスとして使う。
- BLE HID (HOGP) で 4 台のホストを記憶し、ボタンで切り替える。
- キーボードは NKRO (256 bit) に対応する。USB パススルーでは BIOS/UEFI 用に 6KRO の boot protocol も使える。
- スライドスイッチで「1 台ずつ接続」と「同時接続」を選べる。同時接続では切り替えが速くなる。
- 左端のボタン (シルクでは USB) で、下流のキーボードとマウスを上流 USB ホストへパススルーする。
- デバイスボタンの 5 秒長押しで、そのスロットのペアリング情報を消して再ペアリングする。
- デバイスボタンごとに LED を 1 つ置く。点灯するのはアクティブなスロットだけ。点灯は接続済み、等間隔の点滅は接続中、2 回点滅の繰り返しはペアリング中を表す。
- 基板はスルーホール部品だけで組む。Pico WH は基板中央の 1×20 ピンソケット 2 本に載せる。
- 基板は 85 mm × 80 mm の長方形で、JLCPCB に発注する 2 層基板を使う。ユニバーサル基板は使わない。PCB のみ発注し、部品は手はんだする。
- 下流 USB の VBUS はリセッタブルヒューズで保護する。ヒューズはボタン操作時に手が触れない位置に置く。

## 構成

| パス | 内容 |
| --- | --- |
| [`docs/design.md`](docs/design.md) | 要件、アーキテクチャ、ハードウェア、ファームウェア、テスト計画 |
| [`docs/decisions.md`](docs/decisions.md) | 設計判断と却下した案 |
| [`docs/bom.md`](docs/bom.md) | 部品の候補（マルツ中心） |
| [`docs/bom-akizuki.md`](docs/bom-akizuki.md) | 部品の候補（秋月電子通商） |
| [`docs/bom-digikey.md`](docs/bom-digikey.md) | 部品の候補（DigiKey、MPN ベース） |
| [`docs/zenaim-hid.md`](docs/zenaim-hid.md) | ZENAIM KEYBOARD の HID 調査 |
| [`docs/open-questions.md`](docs/open-questions.md) | 決定事項と残りの検討 |
| [`firmware/`](firmware/README.md) | C11 のファームウェアとホスト側の単体テスト |
| [`hardware/pico_btkm_selector/`](hardware/pico_btkm_selector/README.md) | KiCad の回路図、PCB、Gerber、配線スクリプト |
| [`THIRD_PARTY.md`](THIRD_PARTY.md) | 依存ライブラリのライセンス |

## 基板

85 mm × 80 mm、2 層、基本スルーホールの基板です。ESD 保護の USBLC6-2SC6 だけ SOT-23-6 の SMD です。USB-A は基板の奥辺にツライチで置き、Pico WH は中央の 1×20 ソケット 2 本に載せます。右辺はアンテナ keep-out です。左端のボタンは USB パススルー、残りは BLE1〜BLE4 です。ボタン用のコンデンサ C1〜C5 は Pico ソケットの下に置き、ボタンの手前を空けています。シルクには全部品の基準記号 (R1、C1、SW1 など) と、極性・向きがある部品の +、A/K、ピン 1 を印刷しています。裏面にはリポジトリの QR コードがあります。

![基板の上面](hardware/pico_btkm_selector/render-top.png)

![基板の下面](hardware/pico_btkm_selector/render-bottom.png)

USB-A の開口方向は KiCad 公式 3D モデルの STEP で確認しています。

![USB-A の向き](hardware/pico_btkm_selector/render-usb-orientation.png)

## 使い方 (予定)

1. Pico WH を基板のソケットに載せる。
2. 上流 USB をホストにつなぐ。給電もこのケーブルから行う。
3. 下流の USB-A にキーボードとマウスをつなぐ。
4. スライドスイッチで「1 台ずつ接続」と「同時接続」を選ぶ。スイッチは基板の奥側にある。
5. 左端のボタンで USB パススルー、1〜4 のボタンで BLE ホストを選ぶ。
6. 新しいホストとペアリングするときは、そのスロットのボタンを 5 秒長押しする。
7. UART のログを見るときは、奥側の 4 ピン穴 (GND、TX、RX、3V3) に USB-UART アダプタをつなぐ。

## 制約

- Bluetooth は BLE HID のみです。Bluetooth Classic は使いません。BIOS/UEFI は USB パススルーを使います。
- 下流ポートは USB ハブではありません。キーボード用とマウス用の 2 ポートを独立して使います。
- キーボードは NKRO (256 bit) に対応します。下流のキーボードが NKRO レポートを出している場合だけ有効で、6KRO モードでは 6 キーまでになります。
- 上流 USB は Pico WH の micro-B コネクタです。USB-C ではありません。
- 電源は USB バスパワーのみです。バッテリーは載せません。ZENAIM は最大 500 mA を宣言しているため、上流は USB 3.0 の 900 mA ポートかセルフパワーのハブを推奨します。
- ケースは設計しません。LED は基板上で直接見える位置に置きます。
- 部品はマルツオンラインで揃うものを優先します。在庫切れの場合は同等品で代替します。
- 基板は 85 mm × 80 mm の長方形で、JLCPCB の 2 層基板です。部品実装は行わず、PCB のみを発注します。
- v1 の MCU は Pico WH (RP2040) です。基板は Pico 2 WH (RP2350) も同じソケットに載りますが、v1 では Pico WH を使います。

## ライセンス

このリポジトリのコードと基板設計ファイルは MIT ライセンスです。依存ライブラリはそれぞれのライセンスに従います。詳細は [`LICENSE`](LICENSE) と [`THIRD_PARTY.md`](THIRD_PARTY.md) を参照してください。
