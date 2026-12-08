# SPDX-License-Identifier: GPL-2.0
#
# Copyright (C) 2018 MediaTek Inc.
#
# Ported from the rubens 6.12 mt6895-camera overlay (working reference).
# Same module name and object list; build glue adapted to this in-tree
# 7.3 kbuild (flat object list instead of nested composite objects).
#
export MTK_IMGSYS_VER := $(subst ",,$(CONFIG_MTK_IMGSYS_VER))
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/mtk-hcp
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/imgsys
ccflags-y += -I$(srctree)/drivers/misc/mediatek/cmdq/mailbox/
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/imgsys/platforms/
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/imgsys/platforms/isp71
ccflags-y += -I$(srctree)/drivers/media/platform/mtk-isp/mtk-ipesys-me/
ccflags-y += -I$(srctree)/drivers/misc/mediatek/mtk-interconnect/
ccflags-y += -I$(srctree)/drivers/iommu
ccflags-y += -I$(srctree)/drivers/misc/mediatek/iommu
ccflags-y += -I$(srctree)/include/soc/mediatek

subdir-ccflags-y += -DWPE_TF_DUMP_71_1

mtk_imgsys_v4l2-y := \
	mtk_imgsys-v4l2.o \
	mtk_imgsys-dev.o \
	mtk_imgsys-of.o \
	mtk_imgsys-sys.o \
	mtk_imgsys-worker.o \
	mtk_imgsys-cmdq.o \
	mtk_imgsys-trace.o \
	platforms/isp71/mtk_imgsys-debug.o \
	platforms/isp71/modules/mtk_imgsys-dip.o \
	platforms/isp71/modules/mtk_imgsys-traw.o \
	platforms/isp71/modules/mtk_imgsys-pqdip.o \
	platforms/isp71/modules/mtk_imgsys-wpe.o \
	platforms/isp71/modules/mtk_imgsys-adl.o

obj-${CONFIG_VIDEO_MTK_ISP_IMGSYS} += mtk_imgsys_v4l2.o
