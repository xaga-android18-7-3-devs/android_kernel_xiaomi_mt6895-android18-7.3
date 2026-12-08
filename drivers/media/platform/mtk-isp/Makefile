# SPDX-License-Identifier: GPL-2.0
# kconfig >= 6.9 writes string values to auto.conf without quotes,
# so normalise before comparing against the vendor product names.
PRODUCT_NAME := $(subst ",,$(CONFIG_BUILD_PRODUCT_NAME))

obj-m += mtk-hcp/
obj-m += imgsys/
obj-y += camsys/
obj-m += mtk-ipesys-me/

subdir-ccflags-y += -D__XIAOMI_CAMERA__
ifeq ($(PRODUCT_NAME),yuechu)
subdir-ccflags-y += -DYUECHU_CAM
endif
ifeq ($(PRODUCT_NAME),aristotle)
subdir-ccflags-y += -DARISTOTLE_CAM
endif
