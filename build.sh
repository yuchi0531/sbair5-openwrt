#!/usr/bin/env bash
# Build an OpenWrt initramfs image for OPPO CKB01 (SoftBank Air Terminal 5).
#
# Sources:
#   - OpenWrt tree: https://github.com/musashino-build/openwrt (devadd/ckb01)
#   - Wi-Fi BDF:    https://github.com/oldcat618/ckb01 (ckb01-ipq8074.7z)
#   - Wi-Fi enablement / heartbeat: https://dangofactory.net (linux/ckb01.git)
set -euo pipefail
umask 022
export FORCE_UNSAFE_CONFIGURE=1

SELF_DIR=$(cd "$(dirname "$0")" && pwd)
cd "$SELF_DIR"
PIN=41de77d1a07edf6e62cec1418aaac201734e07f9
JOBS="${JOBS:-$(nproc)}"

# 1. OpenWrt tree
if [ ! -d openwrt/.git ]; then
  git clone -b devadd/ckb01 https://github.com/musashino-build/openwrt.git openwrt
fi
git -C openwrt fetch origin devadd/ckb01
git -C openwrt checkout -q "$PIN"

# 2. board-2.bin from the stock BDF files
mkdir -p work out
if [ ! -f work/board-oppo_ckb01.ipq8074 ]; then
  curl -fsSL -o work/ckb01-ipq8074.7z \
    https://raw.githubusercontent.com/oldcat618/ckb01/main/ckb01-ipq8074.7z
  rm -rf work/bdf
  7z x -owork/bdf work/ckb01-ipq8074.7z >/dev/null
  python3 tools/mkboard.py work/bdf/ckb01-ipq8074/files work/board-oppo_ckb01.ipq8074
fi

# 3. MHI patch, heartbeat & sbair5-modem packages, Wi-Fi enablement, feeds
cp patches/0995-mhi.patch openwrt/target/linux/qualcommax/patches-6.18/
rm -rf openwrt/package/ckb01-heartbeat openwrt/package/luci-app-sbair5-modem
cp -r package/ckb01-heartbeat openwrt/package/

# luci-app の場所は 2 通りを許容する:
#   monorepo 配置 : <repo>/luci-app-sbair5-modem        (このスクリプトの ../)
#   旧ローカル配置: <project>/luci-app-sbair5-modem     (このスクリプトの ../../)
LUCI_APP=""
for cand in "$SELF_DIR/../luci-app-sbair5-modem" "$SELF_DIR/../../luci-app-sbair5-modem"; do
  if [ -d "$cand" ]; then
    LUCI_APP=$(cd "$cand" && pwd)
    break
  fi
done
if [ -n "$LUCI_APP" ] && [ -x "$LUCI_APP/sync-openwrt-pkg.sh" ] && [ -f "$LUCI_APP/out/sbair5-modem" ]; then
  "$LUCI_APP/sync-openwrt-pkg.sh" "$SELF_DIR/package/luci-app-sbair5-modem/files"
fi
if [ -d package/luci-app-sbair5-modem ]; then
  cp -r package/luci-app-sbair5-modem openwrt/package/
fi
python3 tools/apply_wifi.py openwrt work/board-oppo_ckb01.ipq8074
python3 tools/apply_usbroot.py openwrt

# 3.5 Feeds (required for LuCI / uhttpd / rpcd)
if [ ! -d openwrt/feeds/luci ] || [ "${UPDATE_FEEDS:-0}" = "1" ]; then
  (cd openwrt && ./scripts/feeds update -a)
fi
(cd openwrt && ./scripts/feeds install -a)

# 4. Configure and build
cp config.seed openwrt/.config
make -C openwrt defconfig
make -C openwrt download -j"$JOBS"
make -C openwrt -j"$JOBS"

cp openwrt/bin/targets/qualcommax/ipq807x/*oppo_ckb01*initramfs*uImage.itb out/uImage-initramfs.itb
cp openwrt/build_dir/target-aarch64_cortex-a53_musl/linux-qualcommax_ipq807x/oppo_ckb01-uImage.itb out/uImage-usbroot.itb
cp openwrt/bin/targets/qualcommax/ipq807x/*oppo_ckb01-rootfs.tar.gz out/rootfs.tar.gz
cp openwrt/bin/targets/qualcommax/ipq807x/*oppo_ckb01*squashfs-sysupgrade.bin out/sysupgrade.bin || true
ls -la out/
