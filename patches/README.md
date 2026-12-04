# Applied patches / build state

This repository is the OpenWrt build tree for OPPO CKB01 (SoftBank Air Terminal 5).
The patches below are applied by `build.sh` at build time; the **release assets
(`stable-boot`) are the built, patched state**.

| Item | Applied by | Target / effect |
|---|---|---|
| `patches/0995-mhi.patch` | `build.sh` copies it to `openwrt/target/linux/qualcommax/patches-6.18/` | MHI host `pci_generic` channel/event tables for Foxconn SDX55 (QMI 14/15, IPCR 20/21, IP_SW0 46/47, IP_HW0 100/101), event rings 3/4/5, timeout 60s |
| `package/ckb01-heartbeat/` | copied into the OpenWrt tree | QRTR heartbeat daemon (`ckb01-hb`, `ckb01-qrtr`), nftables + fixed LAN IP `192.168.1.20` |
| `package/luci-app-sbair5-modem/Makefile` | copied into the OpenWrt tree | LuCI app package definition (app sources from `luci-app-sbair5-modem`) |
| `tools/apply_usbroot.py` | run by `build.sh` | USB-root/ext4 rootfs and initramfs wiring |
| `config.seed` | used as `.config` | target `qualcommax/ipq807x`, initramfs + rootfs.tar.gz, required packages |

Release assets for `stable-boot`:
- `uImage-initramfs.itb` — RAM boot image (currently running configuration)
- `uImage-usbroot.itb` — USB-root image
- `rootfs.tar.gz` — root filesystem tarball
- `sysupgrade.bin` — sysupgrade image
- `mhi_pci_generic.ko` — patched MHI host module
- `ckb01-qrtr` — QRTR heartbeat helper

LuCI app sources and modem-access tools: https://github.com/yuchi0531/luci-app-sbair5-modem
