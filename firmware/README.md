# ファームウェア

Pico WH で動かす C11 のファームウェアである。設計は [`../docs/design.md`](../docs/design.md) を参照する。

## モジュール

| モジュール | 内容 |
| --- | --- |
| `buttons` | 10 ms のデバウンス、短押し、5 秒の長押し |
| `leds` | 接続済み、接続中、ペアリング中の点灯パターン |
| `hid_parser` | HID レポートディスクリプタの解析と正規化 |
| `hid_router` | キーボード、マウス、コンシューマーの統合と解放 |
| `settings` | 2 セクタ交互書き込み、CRC、電源断からの復旧 |
| `mode` | ターゲット切り替え、長押し、スライドスイッチ |
| `board` | ピン、UART、LED、ボタン、フラッシュ領域 |
| `usb_host` | Pico-PIO-USB と TinyUSB ホスト。下流 2 ポート |
| `usb_device` | 上流向けの複合 HID デバイス。6KRO と NKRO |
| `ble_hid` | BTstack の HIDS、4 スロット、SEQ/MULTI |
| `main` | 1 ms タイマー、ボタン、LED、スライド、ウォッチドッグ |

## 単体テスト

ホストの C コンパイラだけで動く。Pico SDK は不要である。

```sh
make -C firmware test
```

`firmware/build/unit_tests` が実行され、検査数と失敗数が表示される。失敗があれば終了コードは 0 以外になる。

## Pico 向けビルド

Pico SDK 2.3.1 と Pico-PIO-USB 0.7.3 を用意する。

```sh
cmake -S firmware -B build-pico -G Ninja \
  -DPICO_BOARD=pico_w \
  -DPICO_SDK_PATH=/path/to/pico-sdk \
  -DPICO_PIO_USB_PATH=/path/to/Pico-PIO-USB
cmake --build build-pico
```

`picotool` を入れていない環境では `-DPICO_NO_PICOTOOL=1` を追加する。この場合は `.elf`、`.bin`、`.hex` だけができ、`.uf2` はできない。書き込みには `picotool` か `openocd` を使う。

## 実装の前提

- キーボードは NKRO (256 bit) を標準とし、6KRO は USB の boot protocol 用に生成する。
- ZENAIM のように 6KRO の配列と NKRO のビットマップが同じレポートにある場合は、ビットマップを優先する。
- マウスの移動量はレポートを送るまで累積する。ボタンの解放だけでもレポートを送る。
- 設定は 4,096 バイトのセクタ 2 つを交互に使い、シーケンス番号の大きい方を有効とする。BTstack のペアリング情報は、その手前の 2 セクタを使う。
- モードの切り替えは、現在のターゲットへの解放、SEQ での切断、新しいターゲットへの接続という順にアクションを返す。
- BLE の再接続は whitelist を使った undirected advertising で行う。directed advertising は実機で再接続時間を測ってから追加する。
- 上流 USB は複合 HID デバイスとして常に enumerate する。キーボードは boot protocol では 8 バイトの 6KRO、report protocol ではレポート ID 2 の 33 バイト NKRO を送る。

## 実機で確認すること

- Pico-PIO-USB の 2 ポートと TinyUSB ホスト、デバイスの同時動作。
- ZENAIM の 27 バイトレポートと 152 bit ビットマップの読み取り。
- BLE の 4 スロット同時接続と、MULTI での切り替え。
- ペアリング、再接続、5 秒長押しでの再ペアリング。
- 上流ホストが boot protocol を選んだときの 6KRO。
- フラッシュの設定保存と、PASS + 4 の全消去。
