# SPDX-License-Identifier: GPL-2.0

# kconfig >= 6.9 writes string values to auto.conf without quotes,
# so normalise before comparing against the vendor product names.
PRODUCT_NAME := $(subst ",,$(CONFIG_BUILD_PRODUCT_NAME))

ccflags-y += -I$(srctree)/drivers/misc/mediatek/typec/tcpc/inc

ifeq ($(PRODUCT_NAME),plato)
obj-$(CONFIG_EXTCON_MTK_USB) += extcon-mtk-usb-new.o
else
obj-$(CONFIG_EXTCON_MTK_USB) += extcon-mtk-usb.o
endif
