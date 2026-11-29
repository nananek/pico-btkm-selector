# サードパーティのライセンス

このリポジトリのコードと基板設計ファイルは MIT ライセンスです。詳細は [`LICENSE`](LICENSE) を参照してください。依存ライブラリはそれぞれのライセンスに従います。

| 依存 | ライセンス | 備考 |
| --- | --- | --- |
| Raspberry Pi Pico SDK | BSD-3-Clause | Pico WH / Pico 2 WH の SDK |
| BTstack | BlueKitchen GmbH のライセンス | Pico SDK に同梱。Pico W / WH 向けの追加ライセンスが `LICENSE.RP` に含まれる |
| TinyUSB | MIT | Pico SDK に同梱 |
| Pico-PIO-USB | MIT | ビルド時に取得する |
| KiCad の公式ライブラリ | KiCad のライブラリライセンス | 基板設計で参照する。設計ファイル自体は MIT |

BTstack は非商用向けのライセンスと、Pico W / WH 向けの追加ライセンスで提供されています。BTstack を含むバイナリを配布する場合は、BTstack の条件を確認してください。このリポジトリの MIT ライセンスは、BTstack などサードパーティのコードには適用されません。
