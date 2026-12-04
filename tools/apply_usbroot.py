#!/usr/bin/env python3
"""Configure built-in USB/xHCI/ext4 and root=PARTUUID=5ba75001-02 for CKB01 usbroot.

Idempotent. Usage: python3 apply_usbroot.py <openwrt-tree>
"""
import os
import re
import sys

TREE = os.path.abspath(sys.argv[1])
KCFG = os.path.join(TREE, "target/linux/qualcommax/config-6.18")
DTS = os.path.join(TREE, "target/linux/qualcommax/dts/ipq8072-ckb01.dts")

BUILTIN_SYMBOLS = [
    "CONFIG_USB_XHCI_HCD",
    "CONFIG_USB_XHCI_PLATFORM",
    "CONFIG_USB_DWC3",
    "CONFIG_USB_DWC3_QCOM",
    "CONFIG_USB_STORAGE",
    "CONFIG_EXT4_FS",
    "CONFIG_JBD2",
    "CONFIG_FS_MBCACHE",
    "CONFIG_CRYPTO_CRC32C",
]

BOOTARGS_APPEND = 'bootargs-append = " root=PARTUUID=5ba75001-02 rootfstype=ext4 rootwait rw";'


def patch_kconfig(path: str) -> None:
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()

    for sym in BUILTIN_SYMBOLS:
        target_line = f"{sym}=y"
        pat = re.compile(rf"^(?:#\s*)?{re.escape(sym)}(?:=.*|\s+is not set)$")
        replaced = False
        new_lines = []
        for line in lines:
            if pat.match(line):
                if not replaced:
                    new_lines.append(target_line)
                    replaced = True
            else:
                new_lines.append(line)
        if not replaced:
            new_lines.append(target_line)
        lines = new_lines

    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print(f"[usbroot] updated {path}")


def patch_dts(path: str) -> None:
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()

    if "bootargs-append" in text:
        new_text = re.sub(
            r"bootargs-append\s*=\s*\"[^\"]*\";",
            BOOTARGS_APPEND,
            text,
            count=1,
        )
    else:
        marker = '\tchosen {\n\t\tstdout-path = "serial0:115200n8";\n\t};'
        replacement = (
            '\tchosen {\n'
            '\t\tstdout-path = "serial0:115200n8";\n'
            f'\t\t{BOOTARGS_APPEND}\n'
            '\t};'
        )
        if marker not in text:
            raise RuntimeError(f"Could not find expected chosen node in {path}")
        new_text = text.replace(marker, replacement, 1)

    with open(path, "w", encoding="utf-8") as f:
        f.write(new_text)
    print(f"[usbroot] updated {path}")


def main() -> int:
    patch_kconfig(KCFG)
    patch_dts(DTS)
    return 0


if __name__ == "__main__":
    sys.exit(main())
