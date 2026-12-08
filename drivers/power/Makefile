# SPDX-License-Identifier: GPL-2.0-only
# kconfig >= 6.9 writes string values to auto.conf without quotes,
# so normalise before comparing against the vendor product names.
PRODUCT_NAME := $(subst ",,$(CONFIG_BUILD_PRODUCT_NAME))

obj-$(CONFIG_POWER_RESET)	+= reset/
obj-$(CONFIG_POWER_SEQUENCING)	+= sequencing/
obj-$(CONFIG_POWER_SUPPLY)	+= supply/
ifeq ($(PRODUCT_NAME),plato)
obj-y += xm_charge/
endif
