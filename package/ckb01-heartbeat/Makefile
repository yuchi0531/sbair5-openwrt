include $(TOPDIR)/rules.mk

PKG_NAME:=ckb01-heartbeat
PKG_RELEASE:=5

include $(INCLUDE_DIR)/package.mk

define Package/ckb01-heartbeat
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=OPPO CKB01 SDX55 SysDaemon heartbeat
  DEPENDS:=@TARGET_qualcommax
endef

define Package/ckb01-heartbeat/description
 Emulates the stock firmware's SysDaemon heartbeat on MHI IP_SW0 so that
 the SDX55 modem does not reset the AP after a few seconds.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		-o $(PKG_BUILD_DIR)/ckb01-hb $(PKG_BUILD_DIR)/ckb01-hb.c
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) \
		-o $(PKG_BUILD_DIR)/ckb01-qrtr $(PKG_BUILD_DIR)/ckb01-qrtr.c
endef

define Package/ckb01-heartbeat/install
	$(INSTALL_DIR) $(1)/usr/sbin $(1)/etc/init.d $(1)/etc/uci-defaults $(1)/usr/share/nftables.d/chain-pre/input
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/ckb01-hb $(1)/usr/sbin/ckb01-hb
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/ckb01-qrtr $(1)/usr/sbin/ckb01-qrtr
	$(INSTALL_BIN) ./files/ckb01-hb.init $(1)/etc/init.d/ckb01-hb
	$(INSTALL_BIN) ./files/99-ckb01-lan-ip $(1)/etc/uci-defaults/99-ckb01-lan-ip
	$(INSTALL_DATA) ./files/99-ckb01-hb.nft $(1)/usr/share/nftables.d/chain-pre/input/99-ckb01-hb.nft
endef

$(eval $(call BuildPackage,ckb01-heartbeat))
