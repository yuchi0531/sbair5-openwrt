# sbair5-openwrt — OPPO CKB01 (SoftBank Air Terminal 5) OpenWrt build

IPQ8072A + Foxconn SDX55。USB メモリからの initramfs RAM 起動で、本体フラッシュへは書き込まない。

## 現状（2026-12-04 / 実機検証済み）

- USB initramfs RAM 起動: 安定稼働（12 時間以上、heartbeat `ok` 継続）
- モデム（SDX55）アクセス: 動作（MHI/QRTR、`/dev/wwan0qmi0` 経由で QMI / AT / EFS diag / vendor UIM）
- 強制リブート問題: 解消（`patches/0995-mhi.patch` + QRTR heartbeat）
- 自動起動: `bootcmd=bootipq_usb` を設定した場合のみ有効（USB を挿しただけでは起動しない）
- **未達**: SIM ロック解除（SIM は PERSO / CODE_REQUIRED）。このため現状の SIM では 5G/4G データ通信は確立しない（rmnet データ用インターフェースは未生成。`mhi_swip0` は heartbeat 専用）
- データパス（MHI IP_HW0 / rmnet）の構成自体は実装済み。SIM ロック解除後に通信の検証が必要
- 検証済みイメージ: Release `stable-boot` の `uImage-initramfs.itb`（SHA256 `8f40095f469b80e5c631b46997325e6a0da0ad7479e137138c3b8ea74ff09c9e`）

## 準備（共通）

- USB メモリ: FAT32、ルートに `uImage-initramfs.itb` を正確なファイル名で置く
- UART: 本体底面・SIM スロット横の micro-USB 形状ポート（USB デバイスとしては認識しない / 中身は UART）
- 配線（赤 VBUS は接続しない）: 黒 GND→GND、白 D−（本体 TX）→相手 RX、緑 D+（本体 RX）←相手 TX
- ターミナル: 115200 8N1 / 3.3V TTL
- U-Boot 停止: 電源投入直後から `@` を連打し、`IPQ807x#` が出たら停止

## 1. 純正から OpenWrt を起動する（手動・一時的）

手順（準備済み前提）:

1. USB メモリを本体に挿す
2. UART を接続し 115200 8N1 でターミナルを開く
3. 電源投入直後から `@` を連打して U-Boot を止める（`IPQ807x#`）
4. U-Boot プロンプトで以下を実行:

```
usb start
fatload usb 0:1 0x44000000 uImage-initramfs.itb
bootm 0x44000000
```

（失敗する場合は `fatload usb 0:0 ...` も試す）

5. `- generating board file -` の後 Enter → root シェル（パスワードなし）
6. 動作確認: `http://192.168.1.20`（LuCI）、`ssh root@192.168.1.20`。固定 LAN IP は `192.168.1.20`

Note: この方法は一時的。`bootcmd` を変更していないので、電源を切れば純正に戻る。本体フラッシュは未変更。

## 2. USB からの自動起動を設定する（恒久）

前提: U-Boot 環境 `0:APPSBLENV`（SPI NOR / `mtd6`, 64KB）を書き換える。rootfs / ファームウェア本体は変更しない。

1. 設定前バックアップ（推奨）: OpenWrt 起動中に `dd if=/dev/mtd6 of=/mnt/p1/appsblenv.bin bs=65536 count=1`、または U-Boot で `printenv` を控える
2. U-Boot を止める（`@` 連打 → `IPQ807x#`）
3. 以下を実行:

```
setenv bootdelay 2
setenv bootfile uImage-initramfs.itb
setenv fileaddr 44000000
setenv bootcmd bootipq_usb
saveenv
```

4. 電源を切り、USB を挿したまま再投入 → 2 秒後に自動で initramfs をロード

仕組み: `bootcmd=bootipq_usb` は実質 `usb start` → `fatload usb 0:0 0x44000000 uImage-initramfs.itb` → `bootm 0x44000000`

注意:

- USB を抜いた状態では起動せず、しばらく再試行したあと `reset` を繰り返す（フラッシュ起動へのフォールバックはない）
- USB を挿しただけでは起動しない。`bootcmd` が純正の `bootipq` のままだと純正が起動する

## 3. 純正ファームウェアに戻す

1. U-Boot を止める（`@` 連打 → `IPQ807x#`）
2. 一度だけ純正を起動: `run bootipq`
3. 恒久的に戻す:

```
setenv bootcmd bootipq
saveenv
```

4. `env default -a` は **MAC (`ethaddr`) 等も消える**ため使わない

Note: `saveenv` は SPI NOR の `0:APPSBLENV` のみ書き換える。rootfs / ファームウェア本体は未変更。USB を挿したままでも `bootcmd=bootipq` なら純正が起動する。

## ビルド

- LuCI アプリを兄弟ディレクトリ `../luci-app-sbair5-modem` に clone し、アプリ側 `./build.sh` で `out/sbair5-modem` を生成後、本リポジトリの `./build.sh` を実行

```
git clone https://github.com/yuchi0531/luci-app-sbair5-modem.git
(cd luci-app-sbair5-modem && ./build.sh)
git clone https://github.com/yuchi0531/sbair5-openwrt.git
cd sbair5-openwrt && ./build.sh
```

- 出力: `out/uImage-initramfs.itb`, `out/uImage-usbroot.itb`, `out/rootfs.tar.gz`, `out/sysupgrade.bin`
- 適用パッチ一覧: [`patches/README.md`](patches/README.md)
- GitHub Actions は `ci/build-workflow.yml` に退避（`workflow` OAuth scope が必要）。有効化は [`ci/README.md`](ci/README.md)

## リポジトリ構成

- 本リポジトリ: OpenWrt ビルド（`build.sh` / `config.seed` / `patches/` / `ckb01-heartbeat` / `tools/`）
- LuCI アプリ: https://github.com/yuchi0531/luci-app-sbair5-modem （`tools/` にモデムアクセス用ツール源码も同梱）

## Release assets（`stable-boot`）

- `uImage-initramfs.itb` — RAM 起動イメージ（現行稼働と同一 SHA256）
- `uImage-usbroot.itb` — USB-root イメージ
- `rootfs.tar.gz` — rootfs tarball
- `sysupgrade.bin` — sysupgrade イメージ
- `mhi_pci_generic.ko` — パッチ適用 MHI ホストモジュール
- `ckb01-qrtr` — QRTR heartbeat 補助

## 追加変更（派生元に対する変更）

- 派生元: https://github.com/Chibiaoiro/openwrt-ckb01 (MIT)
- 追加: MHI リング/IRQ 修正、QRTR heartbeat、固定 LAN IP `192.168.1.20`、USB rootfs ツール、LuCI アプリ package 定義
- モデムアクセス用ツール源码: https://github.com/yuchi0531/luci-app-sbair5-modem/tree/main/tools

## クレジット

- [musashino-build/openwrt](https://github.com/musashino-build/openwrt)（`devadd/ckb01`）— 機種サポート本体
- [dangofactory](https://dangofactory.net) — Wi-Fi 有効化・ハートビート対策などの解析/実装
- [oldcat618/ckb01](https://github.com/oldcat618/ckb01) — 純正ダンプ・BDF
- [Chibiaoiro/openwrt-ckb01](https://github.com/Chibiaoiro/openwrt-ckb01) — 本リポジトリの派生元

## ライセンス

OpenWrt 由来部分は GPL-2.0、本リポジトリのスクリプト類は MIT。
