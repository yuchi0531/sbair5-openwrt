include $(TOPDIR)/rules.mk

PKG_NAME:=luci-app-sbair5-modem
PKG_VERSION:=1.0.0
PKG_RELEASE:=1
PKG_LICENSE:=MIT

include $(INCLUDE_DIR)/package.mk

STRIP:=:
RSTRIP:=:

define Package/luci-app-sbair5-modem
  SECTION:=luci
  CATEGORY:=LuCI
  SUBMENU:=3. Applications
  TITLE:=OPPO CKB01 (SoftBank Air 5) QMI/QRTR modem & eSIM LuCI app
  DEPENDS:=+luci-base +rpcd
endef

define Package/luci-app-sbair5-modem/description
  QMI/QRTR modem monitor, SIM/APN/SMS manager, and eSIM LPA interface
  for OPPO CKB01 (SoftBank Air Terminal 5 / IPQ8072A + SDX55).
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
endef

define Build/Compile
	:
endef

define Package/luci-app-sbair5-modem/install
	$(INSTALL_DIR) \
		$(1)/usr/sbin \
		$(1)/usr/libexec/rpcd \
		$(1)/usr/share/rpcd/acl.d \
		$(1)/usr/share/luci/menu.d \
		$(1)/www/luci-static/resources/tools \
		$(1)/www/luci-static/resources/view/sbair5 \
		$(1)/lib/upgrade/keep.d \
		$(1)/usr/share/doc/luci-app-sbair5-modem
	$(INSTALL_BIN) ./files/usr/sbin/sbair5-modem $(1)/usr/sbin/sbair5-modem
	$(INSTALL_BIN) ./files/usr/libexec/rpcd/sbair5 $(1)/usr/libexec/rpcd/sbair5
	$(INSTALL_DATA) ./files/usr/share/rpcd/acl.d/luci-app-sbair5-modem.json \
		$(1)/usr/share/rpcd/acl.d/luci-app-sbair5-modem.json
	$(INSTALL_DATA) ./files/usr/share/luci/menu.d/luci-app-sbair5-modem.json \
		$(1)/usr/share/luci/menu.d/luci-app-sbair5-modem.json
	$(INSTALL_DATA) ./files/www/luci-static/resources/tools/sbair5.js \
		$(1)/www/luci-static/resources/tools/sbair5.js
	$(INSTALL_DATA) ./files/www/luci-static/resources/view/sbair5/*.js \
		$(1)/www/luci-static/resources/view/sbair5/
	$(INSTALL_DATA) ./files/lib/upgrade/keep.d/luci-app-sbair5-modem \
		$(1)/lib/upgrade/keep.d/luci-app-sbair5-modem
	$(INSTALL_DATA) ./files/usr/share/doc/luci-app-sbair5-modem/LICENSE \
		$(1)/usr/share/doc/luci-app-sbair5-modem/LICENSE
	$(INSTALL_DATA) ./files/usr/share/doc/luci-app-sbair5-modem/NOTICE.md \
		$(1)/usr/share/doc/luci-app-sbair5-modem/NOTICE.md
	$(INSTALL_DATA) ./files/usr/share/doc/luci-app-sbair5-modem/euicc-go.LICENSE \
		$(1)/usr/share/doc/luci-app-sbair5-modem/euicc-go.LICENSE
endef

$(eval $(call BuildPackage,luci-app-sbair5-modem))
