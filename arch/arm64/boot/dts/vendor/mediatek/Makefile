# SPDX-License-Identifier: GPL-2.0
DTC_INCLUDE += $(srctree)/arch/arm64/boot/dts/vendor

# MTK vendor devicetrees: the base DTB needs __symbols__ (and the overlays need
# external-reference fixups) because the bootloader applies the dtbo at runtime.
DTC_FLAGS += -@

dtb-$(CONFIG_ARCH_MEDIATEK) += \
	mt6853.dtb \
	mt6873.dtb \
	mt6895.dtb \
	mt6983.dtb

# Linux 7.3 expects overlays as .dtso and builds them through dtb-y; the MTK
# vendor overlays are plain .dts, see scripts/Makefile.dtbs for the extra rule.
dtb-$(CONFIG_TARGET_PRODUCT_XAGA) += xaga.dtbo
dtb-$(CONFIG_TARGET_PRODUCT_PLATO) += plato.dtbo
dtb-$(CONFIG_TARGET_PRODUCT_ARISTOTLE) += aristotle.dtbo
