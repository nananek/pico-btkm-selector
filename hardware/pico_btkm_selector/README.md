# Pico BTKM Selector 基板

Pico WH をソケットに載せ、下流 USB-A 2 ポートと BLE 4 スロットを切り替える
85 mm × 80 mm の 2 層基板である。設計の全体は
[`../../docs/design.md`](../../docs/design.md) を参照する。

## 状態

- 回路図、PCB、配線、GND ベタ、アンテナ keep-out を実装済み。
- ERC は 0 error、DRC は 0 violation / 0 unconnected、schematic parity は 0。
- `make check` は全部品の基準記号と向きマークの検査も行う。
- 実機での動作確認はまだない。発注前に部品の実寸とコネクタの向きを確認する。
- JLCPCB 用の Gerber とドリルを `gerbers/` と
  `pico_btkm_selector-gerbers.zip` に出力済み。

![基板の上面](render-top.png)

![基板の下面](render-bottom.png)

![USB-A の開口方向](render-usb-orientation.png)

## ファイル

| パス | 内容 |
| --- | --- |
| `pico_btkm_selector.kicad_sch` | 回路図。ラベル接続のフラット回路図 |
| `pico_btkm_selector.kicad_pcb` | 配線済み PCB |
| `pico_btkm_selector-schematic.pdf` | 回路図 PDF |
| `pico_btkm_selector-pcb.pdf` | PCB の PDF |
| `render-top.png` / `render-bottom.png` | 3D レンダー |
| `render-usb-orientation.png` | KiCad 公式 3D モデルの STEP で USB-A の開口方向を確認したレンダー |
| `pico_btkm_selector-1to1-a4.pdf` | 部品を実物で置いて確認するための A4・1:1 プリント |
| `gerbers/` | JLCPCB に渡す Gerber とドリル |
| `pico_btkm_selector-gerbers.zip` | 上記の ZIP。BOM や CPL は入れない |
| `qr_repo.json` | 裏面 QR の行列。URL とモジュール寸法 |
| `qr-preview.png` / `qr-preview-back.png` | QR の読み取り確認用プレビュー |
| `requirements.txt` / `requirements-qr.txt` | 回路図生成と QR 生成の依存バージョン |
| `footprints/` / `fp-lib-table` | 基板ローカルのフットプリント。F1/F2 の MF-R050 と Pico の courtyard 変更 |
| `scripts/` | 回路図・PCB・配線・QR の生成スクリプト |
| `Makefile` | 再生成と検証の入り口 |

## シルクと QR

- 全部品の基準記号 (J1、R1、C1、SW1、LED1 など) を部品の近くに印刷する。
- 手前のボタンは、左端を **USB**（上流 USB ホストへのパススルー）、残りを **BLE1〜BLE4** と表示する。
- ボタン用の C1〜C5 は Pico ソケットの下に置く。ボタンと基板の手前辺の間には部品を置かず、指で押す面を空ける。
- 基板左側に、Pico WH ソケット、抵抗、コンデンサ、ヒューズの値と、向きの注意をまとめた小さな表を置く。
- 向き・極性がある部品はシルクで明示する。
  - 電解コンデンサ C9〜C11: `+` マーク
  - LED1〜4: カソード側に `K`、アノード側に `A`。基板の左側がカソード。
  - J3 Pico WH: ピン 1 に `1`、micro-USB 側に `mUSB`
  - J4 UART: ピン 1 に `1`（四角パッド）
  - SW6: ピン 1 は四角パッド
  - USB-A J1/J2: 開口を基板の奥辺 (上辺) に向ける
- F1/F2 のリセッタブルヒューズは無極性で、向きはない。BOM の MF-R050 に
  合わせて 5.1 mm インラインのフットプリントを使う。
- 裏面にはリポジトリの QR コードを置く。読み取ると
  `https://github.com/nananek/pico-btkm-selector` が開く。
- QR は B.SilkS の白シルクで、暗いモジュールを緑のソルダレジストのまま残す。
  quiet zone は 4 モジュール分を確保している。
- `make render` の下面画像を OpenCV で読み取り、URL が復元できることを確認している。
- QR の位置と行列は `qr_repo.json` に固定している。URL を変えるときは
  `make qr` を実行してから `make pcb` をやり直す。`make qr-check` が
  quiet zone、モジュール寸法、基板内配置、URL を検査する。

## 基板の仕様

| 項目 | 値 |
| --- | --- |
| 外形 | 85 mm × 80 mm、左辺にケーブル逃げの切り欠き |
| 層数 | 2 層、1.6 mm、FR-4、HASL（鉛フリー） |
| 部品 | 基本スルーホール。ESD1/ESD2 の USBLC6-2SC6 だけ SOT-23-6。Pico は 1×20 ソケット 2 本 |
| 取り付け穴 | M3、3.2 mm、四隅 |
| 配線 | 信号 0.2 mm、電源 0.5 mm、クリアランス 0.2 mm |
| ビア | 0.6 mm / ドリル 0.3 mm。必要箇所だけ |
| GND | F.Cu / B.Cu のベタ。アンテナ keep-out、切り欠き、QR の下を避ける |
| アンテナ | 右辺 15 mm を銅箔禁止。Pico のフットプリント内 keep-out も併用 |

## 再生成

KiCad 9 の Docker イメージを使う。`scripts/kicad.sh` はリポジトリを
`/work` にマウントし、`hardware/pico_btkm_selector` を作業ディレクトリにする。

```sh
cd hardware/pico_btkm_selector

# 配置だけ確認する（配線しない）
make placement

# PCB を生成して配線する
make route

# ERC、DRC、schematic parity、基板の不変条件
make check

# Gerber とドリル、ZIP（ZIP 内容も検証する）
make gerbers

# QR を URL から作り直す場合（qrcode / OpenCV が必要）
make qr

# 3D レンダー
make render

# 部品確認用の A4・1:1 プリント
make print-layout
```

回路図を `design.py` から作り直す場合だけ、`kicad-sch-api` を使う。

```sh
KICAD_SYMBOL_DIR=/usr/share/kicad/symbols make sch
```

`make sch` は `requirements.txt` の `kicad-sch-api` を `.venv` に入れる。
`make qr` は `requirements-qr.txt` の `qrcode`、`opencv-python-headless`、`numpy` を
`.venv-qr` に入れる。
回路図は生成済みのものをリポジトリに置いているため、通常の PCB 再生成には
`kicad-sch-api` は不要である。

## 配線スクリプト

`scripts/route_pcb.py` は 0.25 mm グリッドの A* ルーターである。

- 電源ネットを先に 0.5 mm で引き、信号を 0.2 mm で引く。
- GND は配線せず、F.Cu と B.Cu のベタで接続する。B.Cu の QR の下はシルク背景を揃えるため銅箔を置かない。
- アンテナ keep-out、基板外形、取り付け穴、Pico のアンテナ keep-out を
  障害物として扱う。
- ビアは層を変えるときだけ置く。
- 配線後は `ZONE_FILLER` でベタを更新する。

配置を変えたら `make route` からやり直す。`make placement` は
courtyard の重なり、基板外、基板サイズ、USB-A の向きとツライチ、
アンテナ keep-out、ヒューズ位置、電源配線幅を見る。

## 部品とフットプリントの注意

- Pico WH は `footprints/PicoBTKM.pretty/RaspberryPi_Pico_Common_THT.kicad_mod` を使う。
  標準フットプリントの courtyard をピン列の 2 本に変更し、Pico の下へ
  背の低いコンデンサを置けるようにしている。ピン番号、USB ケーブル逃げ、
  アンテナ keep-out は標準と同じ。
- USB-A は `Connector_USB:USB_A_Molex_67643_Horizontal` を使う。
  このフットプリントは開口がローカル +Y 側にある。J1/J2 は 180 度回転し、
  開口を基板の奥辺 (y=0) に向け、F.Fab の前面が基板端とツライチになる
  位置に置く。KiCad 公式 3D モデルライブラリの Molex 67643 STEP モデルで開口方向を確認済みで、
  `make placement` が J1/J2 の角度 180 度と前面の y=0 を検査する。
  発注前に Molex 67643-3911 が 4 ピン、右アングル、スルーホールであることを
  確認する。
- F1/F2 は `footprints/PicoBTKM.pretty/Fuse_Bourns_MF-R050.kicad_mod` を使う。
  BOM の Bourns MF-R050 は 5.1 mm インラインのリードなので、KiCad 標準の
  `Fuse_Bourns_MF-RHT050`（リードが 1.2 mm ずれる）は使わない。
  リセッタブルヒューズは無極性で、向きはない。本体寸法は実部品で確認する。
- SW6 は `Button_Switch_THT:SW_Slide_SPDT_Straight_CK_OS102011MS2Q` を
  置いている。BOM の候補は SS-12SDP2 である。ノブの向きと取り付け穴を
  実部品で確認する。
- ESD1/ESD2 は `Power_Protection:USBLC6-2SC6` と
  `PicoBTKM:SOT-23-6_Handsoldering` を使う。標準よりパッドを長くした
  手はんだ用フットプリントで、courtyard はコネクタと干渉しないよう詰めている。
  D+/D- と VBUS をコネクタ側でクランプする。J1/J2 の直下に置き、
  SOT-23-6 だけ SMD で、残りは THT。
- タクトスイッチは `SW_PUSH_6mm_H4.3mm`、LED は `LED_D3.0mm` を使う。
- 電解コンデンサは 5 mm 径、2 mm リードピッチの `CP_Radial_D5.0mm_P2.00mm`。
- セラミックコンデンサは 5 mm リードピッチの `C_Disc_D5.0mm_W2.5mm_P5.00mm`。
  ボタン用の C1〜C5 は Pico ソケット下の中央 (y=46 mm) に並べる。
- 抵抗は 1/4 W の `R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal`。

## 実物大プリント

`pico_btkm_selector-1to1-a4.pdf` は A4 横、1:1 の部品確認用プリントである。

- 印刷時は「用紙に合わせる」「ページに合わせて縮小」をオフにし、100%（実際のサイズ）で印刷する。
- 用紙の下にある 50 mm の目盛りを定規で測り、50 mm あることを確認する。
- 基板外形は 85 mm × 80 mm。プリントの上に部品を置き、リードピッチ、本体寸法、向きを確認する。
- J1/J2 の USB-A は開口を上辺へ、J3 のピン 1 は左下、LED の K は左、C9〜C11 の + はマーク側。
- `make print-layout` で作り直せる。一時ボードを `.tmp` に作るだけで、リポジトリの PCB は変更しない。

## 発注

JLCPCB には PCB のみを発注する。PCBA は使わない。

- 2 層、85 mm × 80 mm、1.6 mm、FR-4、HASL（鉛フリー）、緑レジスト、白シルク
- 最小線幅・間隔 0.2 mm、最小穴 0.3 mm
- `pico_btkm_selector-gerbers.zip` をアップロードする
- 外形、ドリル、レジスト、シルクを注文画面でプレビューする
- アンテナ keep-out に銅箔がないことを確認する

## 既知の制約

- USB D+/D- は Pico のピン配置の都合で長めに配線している。22 Ω の直列抵抗を
  入れてあるが、実機で安定性を確認する。
- BLE の 4 台同時接続は CYW43439 の制限を含めて実機で確認する。
- フットプリントは KiCad 標準の候補であり、実部品のリードピッチ、極性、
  コネクタの向きは発注前に確認する。
- USB-A のデータ線 ESD は `USBLC6-2SC6` を ESD1/ESD2 の 2 個だけ SOT-23-6 で載せる。
  低容量の THT アレイが事実上ないための例外で、残りの部品はスルーホールのまま。
  2 個ならペーストとこて、またはドラッグはんだで手実装できる。
