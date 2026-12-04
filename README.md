# sbair5-openwrt — OPPO CKB01 (SoftBank Air Terminal 5) OpenWrt build

SoftBank Air Terminal 5（OPPO CKB01 / IPQ8072A + Foxconn SDX55）向けの OpenWrt ビルド一式。
USB メモリからの initramfs RAM 起動で、本体フラッシュには書き込まない。

## 現状（2026-12-04 / 実機検証済み）

- **USB initramfs RAM 起動: 安定稼働**（AP 連続稼働 12 時間以上、heartbeat `ok` 継続）
- **モデム（SDX55）アクセス: 動作**（MHI/QRTR で列挙、`/dev/wwan0qmi0` 等を経由した QMI / AT / EFS diag / vendor UIM が利用可能）
- **強制リブート問題: 解消**（`patches/0995-mhi.patch` の MHI チャネル/イベントリング修正 + QRTR heartbeat）
- **自動起動: 有効**（U-Boot env の `bootcmd` を `bootipq_usb` に設定済みのため、USB メモリを挿して電源投入すると自動で initramfs をロード。UART 操作は不要。`bootcmd` が純正の `bootipq` のままだと、USB を挿しても純正ファームウェアが起動する）
- **未達**: 5G/4G データパス、SIM ロック解除（SIM は PERSO / CODE_REQUIRED）
- 検証済み起動イメージ: Release `stable-boot` の `uImage-initramfs.itb`（SHA256 `8f40095f469b80e5c631b46997325e6a0da0ad7479e137138c3b8ea74ff09c9e`、現行稼働イメージと一致）

## 自動起動（現在の実機設定）

USB メモリを挿しただけでは自動起動しません。U-Boot 環境の `bootcmd` が `bootipq_usb` に設定されている場合に限り、電源投入から 2 秒の `bootdelay` 後に、U-Boot が `uImage-initramfs.itb` を USB からロードして起動します（UART 不要）。`bootcmd` が純正の `bootipq` のままだと、USB を挿していても純正ファームウェアが起動します。

実体は U-Boot 環境 `0:APPSBLENV`（SPI NOR / `mtd6`, 64KB）に保存された以下です。

| 変数 | 値 | 意味 |
|---|---|---|
| `bootcmd` | `bootipq_usb` | USB から起動する U-Boot 内蔵コマンド |
| `bootdelay` | `2` | 起動待ち秒数 |
| `bootfile` | `uImage-initramfs.itb` | ロードするファイル名 |
| `fileaddr` | `44000000` | ロード先アドレス |

`bootipq_usb`（APPSBL 内蔵）は実質的に次を実行します:

```
usb start
fatload usb 0:0 0x44000000 uImage-initramfs.itb
bootm 0x44000000
```

### 自動起動を設定する（U-Boot プロンプトで）

```
setenv bootdelay 2
setenv bootfile uImage-initramfs.itb
setenv fileaddr 44000000
setenv bootcmd bootipq_usb
saveenv
```

### 設定前のバックアップ（推奨）

OpenWrt 上で env パーティションを丸ごと控えます（読み取りのみ）:

```
dd if=/dev/mtd6 of=/mnt/p1/appsblenv.bin bs=65536 count=1
```

または U-Boot で `printenv` の内容を控えます。

### USB を抜いた場合（純正には自動で戻らない）

`bootcmd=bootipq_usb` の間、U-Boot は USB からのロードだけを試みます。

- `bootipq_usb` は失敗時に USB の電源を切り、`reset` を実行します（フラッシュ起動 `bootipq` へのフォールバックはありません）。
- そのため USB を抜いて電源を入れ直しても純正ファームウェアは起動せず、しばらく再試行したあとリセットを繰り返します。
- フラッシュ本体（rootfs / ファームウェア）は未変更のため、純正は残っています。U-Boot プロンプトで以下を実行すると起動できます。
- USB を挿したままでも、`bootcmd=bootipq` なら純正が起動します。

```
run bootipq
setenv bootcmd bootipq
saveenv
```

### 元に戻す（純正のフラッシュ起動へ）

U-Boot プロンプトで `bootcmd` だけを戻します（MAC 等の他の env は保持）:

```
setenv bootcmd bootipq
saveenv
```

`env default -a` は **MAC (`ethaddr`) 等も消える**ため使わないでください。

> 注意: `saveenv` は SPI NOR の `0:APPSBLENV` を書き換えます（rootfs/ファームウェア本体は変更しません）。
> 自動起動を有効にした場合、電源を切っても自動起動設定は残ります。純正に戻すには上記で `bootcmd` を戻してください。

## 構成（2リポジトリ）

- 本リポジトリ: OpenWrt ビルド（`build.sh` / `config.seed` / `patches/` / `ckb01-heartbeat` / `tools/`）
- LuCI アプリ: https://github.com/yuchi0531/luci-app-sbair5-modem
- ビルドはアプリを**兄弟ディレクトリ** `../luci-app-sbair5-modem` に clone し、アプリ側 `./build.sh` で `out/sbair5-modem` を生成後、本リポジトリの `./build.sh` を実行
- 適用パッチの一覧は [`patches/README.md`](patches/README.md)

## ビルド

```sh
git clone https://github.com/yuchi0531/luci-app-sbair5-modem.git
(cd luci-app-sbair5-modem && ./build.sh)
git clone https://github.com/yuchi0531/sbair5-openwrt.git
cd sbair5-openwrt && ./build.sh
```

GitHub Actions の workflow は `ci/build-workflow.yml` に退避しています（push には `workflow` OAuth scope が必要）。
有効化手順は [`ci/README.md`](ci/README.md)。

## インストール（RAM ブート）

rootfs / ファームウェア本体は変更しません。ただし自動起動を有効化した場合、U-Boot 環境（`0:APPSBLENV`）が保存され、電源を切っても自動起動設定は残ります（解除方法は「自動起動」節）。

### 必要なもの

- FAT32 フォーマットの USB メモリ
- UART コンソール接続（115200 8N1 / 3.3V TTL）

### UART 接続

- 本体底面・SIM スロット横の micro-USB 形状ポート（USB デバイスとしては認識しない / 中身は UART）
- 配線（**赤 VBUS は接続しない**）:
  - 黒 GND → GND
  - 白 D−（本体 TX）→ 相手 RX
  - 緑 D+（本体 RX）← 相手 TX

### 起動手順（自動起動が無効/失敗時のみ）

「自動起動」節のとおり `bootcmd=bootipq_usb` を設定済みなら、USB 挿入＋電源投入だけで起動します。以下は UART で手動起動する場合です。

1. USB メモリのルートに `uImage-initramfs.itb` を置く（ファイル名は正確に）
2. UART を接続し 115200 8N1 でターミナルを開く
3. 電源投入直後から `@` を連打して U-Boot を止める（`IPQ807x#` が表示されたら停止）
4. U-Boot プロンプトで、USB からイメージをロードする:

```
usb start
fatload usb 0:1 0x44000000 uImage-initramfs.itb
bootm 0x44000000
```

5. `- generating board file -` の後 Enter で root シェル（パスワードなし）に進む。

## Release assets（`stable-boot`）

- `uImage-initramfs.itb` — RAM 起動イメージ（現行稼働と同一 SHA256）
- `uImage-usbroot.itb` — USB-root イメージ
- `rootfs.tar.gz` — rootfs tarball
- `sysupgrade.bin` — sysupgrade イメージ
- `mhi_pci_generic.ko` — パッチ適用 MHI ホストモジュール
- `ckb01-qrtr` — QRTR heartbeat 補助

## 追加変更（派生元に対する変更）

- 派生元: https://github.com/Chibiaoiro/openwrt-ckb01 (MIT)
- MHI リング/IRQ 修正、QRTR heartbeat、固定 LAN IP `192.168.1.20`、USB rootfs ツール、LuCI アプリ package 定義
- モデムアクセス用ツール源码: https://github.com/yuchi0531/luci-app-sbair5-modem/tree/main/tools

## クレジット

- [musashino-build/openwrt](https://github.com/musashino-build/openwrt)（`devadd/ckb01`）— 機種サポート本体
- [dangofactory](https://dangofactory.net) — Wi-Fi 有効化・ハートビート対策などの解析/実装
- [oldcat618/ckb01](https://github.com/oldcat618/ckb01) — 純正ダンプ・BDF
- [Chibiaoiro/openwrt-ckb01](https://github.com/Chibiaoiro/openwrt-ckb01) — 本リポジトリの派生元

## ライセンス

OpenWrt 由来部分は GPL-2.0、本リポジトリのスクリプト類は MIT。
