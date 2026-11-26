#
# Copyright (C) 2019 MediaTek Inc.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#

# driver code for MDP

ccflags-y += -I$(srctree)/drivers/misc/mediatek/smi/ \
             -I$(srctree)/drivers/misc/mediatek/mmdvfs/ \
             -I$(srctree)/drivers/misc/mediatek/mtk-interconnect/ \
             -I$(srctree)/drivers/misc/mediatek/include/ \
             -I$(srctree)/drivers/misc/mediatek/mmp/ \
             -I$(srctree)/drivers/iommu \
             -I$(srctree)/drivers/misc/mediatek/iommu/

ccflags-y += -I$(srctree)/drivers/misc/mediatek/cmdq/mailbox/

ifeq ($(strip $(CONFIG_MTK_PQ_COLOR_MODE)),"MDP")
ccflags-y += -DCMDQ_MDP_COLOR
endif

# Enable MET
ccflags-y += -DMET_USER_EVENT_SUPPORT

# Enable AEE
ccflags-y += -DCMDQ_AEE_READY

# iommu callback support
ifeq ($(strip $(CONFIG_MTK_IOMMU)),y)
#ccflags-y += -DMDP_IOMMU_DEBUG
endif

# dump mdp command
#ccflags-y += -DMDP_COMMAND_SIMULATE

# secure path
ifeq ($(or $(strip $(CONFIG_TRUSTONIC_TEE_SUPPORT)), $(strip $(CONFIG_MICROTRUST_TEE_SUPPORT))),y)
ifeq ($(or $(strip $(CONFIG_MTK_SEC_VIDEO_PATH_SUPPORT)), $(strip $(CONFIG_MTK_CAM_SECURITY_SUPPORT))),y)
ccflags-y += -DCMDQ_SECURE_PATH_SUPPORT
endif	# end of CONFIG_MTK_SEC_VIDEO_PATH_SUPPORT or CONFIG_MTK_CAM_SECURITY_SUPPORT
endif	# end of CONFIG_TRUSTONIC_TEE_SUPPORT or CONFIG_MICROTRUST_TEE_SUPPORT

# secure path
# use CONFIG_MTK_CMDQ_MBOX_EXT support
# secure path
ifeq ($(or $(strip $(CONFIG_TRUSTONIC_TEE_SUPPORT)), $(strip $(CONFIG_MICROTRUST_TEE_SUPPORT)), \
	$(strip $(CONFIG_MTK_ENABLE_GENIEZONE))),y)
ifeq ($(or $(strip $(CONFIG_MTK_SEC_VIDEO_PATH_SUPPORT)), $(strip $(CONFIG_MTK_CAM_SECURITY_SUPPORT))),y)
ccflags-y += -DCMDQ_SECURE_PATH_SUPPORT
endif	# end of CONFIG_MTK_SEC_VIDEO_PATH_SUPPORT or CONFIG_MTK_CAM_SECURITY_SUPPORT
endif	# end of CONFIG_TRUSTONIC_TEE_SUPPORT or CONFIG_MICROTRUST_TEE_SUPPORT

# platform dependent definition
ifneq ($(strip $(CONFIG_MTK_GMO_RAM_OPTIMIZE)),y)
ccflags-y += -DCMDQ_LARGE_MAX_FIRSTERROR_BUFFER
endif

# driver module
obj-$(CONFIG_MTK_MDP) += cmdq_helper_inf.o
obj-$(CONFIG_MTK_MDP_MT6873) += mdp_drv_mt6873.o
obj-$(CONFIG_MTK_MDP_MT6853) += mdp_drv_mt6853.o

# The variants without a Kconfig symbol are selected by platform; this tree
# carries sources for several SoCs, and picking every one whose .c exists both
# builds modules for unrelated SoCs and, because they share mdp_drv.o, asks
# kbuild for a nested composite object, which it cannot build (nested -objs
# lists are only expanded for objects that appear in obj-y/obj-m).
ifneq ($(filter $(MTK_PLATFORM),mt6893),)
obj-$(CONFIG_MTK_MDP) += mdp_drv_mt6893.o
endif
ifneq ($(filter $(MTK_PLATFORM),mt6983),)
obj-$(CONFIG_MTK_MDP) += mdp_drv_mt6983.o
endif
ifneq ($(filter $(MTK_PLATFORM),mt6879),)
obj-$(CONFIG_MTK_MDP) += mdp_drv_mt6879.o
endif
ifneq ($(filter $(MTK_PLATFORM),mt6895),)
obj-$(CONFIG_MTK_MDP) += mdp_drv_mt6895.o
endif

# mdp_drv.o is a plain variable holding the shared objects, not a target: see
# above, kbuild would have to link it before it can link any variant.
mdp_drv-objs := mdp_driver.o \
	mdp_ioctl_ex.o \
	mdp_common.o \
	cmdq_record.o \
	cmdq_virtual.o \
	cmdq_device.o \
	mdp_event_common.o \
	cmdq_subsys_common.o \
	cmdq_helper_ext.o \
	cmdq_mmp.o \
	mdp_fence.o

mdp_drv_mt6873-objs := $(mdp_drv-objs) mdp_mt6873.o
mdp_drv_mt6853-objs := $(mdp_drv-objs) mdp_mt6853.o
mdp_drv_mt6893-objs := $(mdp_drv-objs) mdp_mt6893.o
mdp_drv_mt6983-objs := $(mdp_drv-objs) mdp_mt6983.o
mdp_drv_mt6879-objs := $(mdp_drv-objs) mdp_mt6879.o
mdp_drv_mt6895-objs := $(mdp_drv-objs) mdp_mt6895.o

#obj-y += cmdq_prof.o
#obj-y += cmdq_test.o

#ifeq ($(strip $(CONFIG_MMPROFILE)),y)
#obj-y += cmdq_mmp.o
#endif

