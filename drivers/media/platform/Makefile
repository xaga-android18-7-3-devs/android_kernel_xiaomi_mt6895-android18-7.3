# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the video capture/playback device drivers.
#

# Place here, alphabetically sorted by directory
# (e. g. LC_ALL=C sort Makefile)
# kconfig >= 6.9 writes string values to auto.conf without quotes,
# so normalise before comparing against the vendor product names.
PRODUCT_NAME := $(subst ",,$(CONFIG_BUILD_PRODUCT_NAME))

obj-y += allegro-dvt/
obj-y += amd/
obj-y += amlogic/
obj-y += amphion/
obj-y += arm/
obj-y += aspeed/
obj-y += atmel/
obj-y += broadcom/
obj-y += cadence/
obj-y += chips-media/
obj-y += dreamchip/
obj-y += imagination/
obj-y += intel/
obj-y += marvell/
obj-y += mediatek/
obj-y += microchip/
obj-y += nuvoton/
obj-y += nvidia/
obj-y += nxp/
obj-y += qcom/
obj-y += raspberrypi/
obj-y += renesas/
obj-y += rockchip/
obj-y += samsung/
obj-y += st/
obj-y += sunxi/
obj-y += synopsys/
obj-y += ti/
obj-y += verisilicon/
obj-y += via/
obj-y += xilinx/

# Please place here only ancillary drivers that aren't SoC-specific
# Please keep it alphabetically sorted by Kconfig name
# (e. g. LC_ALL=C sort Makefile)
obj-$(CONFIG_VIDEO_MEM2MEM_DEINTERLACE)	+= m2m-deinterlace.o
obj-$(CONFIG_VIDEO_MUX)			+= video-mux.o

# XAGA-STALE obj-$(CONFIG_VIDEO_S3C_CAMIF)		+= s3c-camif/
# XAGA-STALE obj-$(CONFIG_VIDEO_SAMSUNG_EXYNOS4_IS)	+= exynos4-is/
# XAGA-STALE obj-$(CONFIG_VIDEO_SAMSUNG_S5P_JPEG)	+= s5p-jpeg/
# XAGA-STALE obj-$(CONFIG_VIDEO_SAMSUNG_S5P_MFC)	+= s5p-mfc/

# XAGA-STALE obj-$(CONFIG_VIDEO_SAMSUNG_S5P_G2D)	+= s5p-g2d/
# XAGA-STALE obj-$(CONFIG_VIDEO_SAMSUNG_EXYNOS_GSC)	+= exynos-gsc/

# XAGA-STALE obj-$(CONFIG_VIDEO_STI_BDISP)		+= sti/bdisp/
# XAGA-STALE obj-$(CONFIG_VIDEO_STI_HVA)		+= sti/hva/
# XAGA-STALE obj-$(CONFIG_DVB_C8SECTPFE)		+= sti/c8sectpfe/

# XAGA-STALE obj-$(CONFIG_VIDEO_STI_DELTA)		+= sti/delta/

# XAGA-STALE obj-y					+= stm32/

# XAGA-STALE obj-y					+= davinci/

# XAGA-STALE obj-$(CONFIG_VIDEO_SH_VOU)		+= sh_vou.o

# XAGA-STALE obj-$(CONFIG_VIDEO_RCAR_DRIF)		+= rcar_drif.o
# XAGA-STALE obj-$(CONFIG_VIDEO_RENESAS_CEU)		+= renesas-ceu.o
# XAGA-STALE obj-$(CONFIG_VIDEO_RENESAS_FCP)		+= rcar-fcp.o
# XAGA-STALE obj-$(CONFIG_VIDEO_RENESAS_FDP1)	+= rcar_fdp1.o
# XAGA-STALE obj-$(CONFIG_VIDEO_RENESAS_JPU)		+= rcar_jpu.o
# XAGA-STALE obj-$(CONFIG_VIDEO_RENESAS_VSP1)	+= vsp1/

obj-$(CONFIG_VIDEO_ROCKCHIP_RGA)	+= rockchip/rga/

# XAGA-STALE obj-y	+= omap/

# XAGA-STALE obj-$(CONFIG_VIDEO_AM437X_VPFE)		+= am437x/

obj-$(CONFIG_VIDEO_XILINX)		+= xilinx/

# XAGA-STALE obj-$(CONFIG_VIDEO_RCAR_VIN)		+= rcar-vin/

obj-$(CONFIG_VIDEO_ATMEL_ISC)		+= atmel/
obj-$(CONFIG_VIDEO_ATMEL_ISI)		+= atmel/

# XAGA-STALE obj-$(CONFIG_VIDEO_STM32_DCMI)		+= stm32/

# XAGA-STALE obj-$(CONFIG_VIDEO_MEDIATEK_VPU)	+= mtk-vpu/

obj-$(CONFIG_VIDEO_MEDIATEK_VCODEC)	+= mtk-vcodec/

obj-$(CONFIG_VB2_MEDIATEK_DMA_CONTIG)	+= mtk-videobuf/

obj-$(CONFIG_VIDEO_MEDIATEK_VCU)	+= mtk-vcu/

# XAGA-STALE obj-$(CONFIG_VIDEO_MEDIATEK_MDP)	+= mtk-mdp/

# XAGA-STALE obj-$(CONFIG_VIDEO_MEDIATEK_JPEG)	+= mtk-jpeg/

obj-$(CONFIG_VIDEO_QCOM_CAMSS)		+= qcom/camss/

obj-$(CONFIG_VIDEO_QCOM_VENUS)		+= qcom/venus/

obj-y					+= sunxi/

obj-y					+= mtk-isp/

obj-$(CONFIG_MTK_CAMERA_FD_ISP7)	+= mtk-aie/

subdir-ccflags-y += -D__XIAOMI_CAMERA__
ifeq ($(PRODUCT_NAME),daumier)
subdir-ccflags-y += -DDAUMIER_CAM
endif
