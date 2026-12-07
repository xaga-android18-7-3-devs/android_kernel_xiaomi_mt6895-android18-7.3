/* SPDX-License-Identifier: GPL-2.0 */
/*
 * MediaTek IOMMU helpers used by in-tree power/DMA clients.
 */
#ifndef __SOC_MEDIATEK_MTK_IOMMU_H__
#define __SOC_MEDIATEK_MTK_IOMMU_H__

#include <linux/types.h>

struct device;

/**
 * mtk_iommu_hw_reinit - (re)programme an IOMMU instance
 * @iommu_dev: the IOMMU platform device, e.g. 19010000.iommu
 *
 * The IOMMU core may attach a client, and thereby run the one-shot hardware
 * initialisation, while the client's power domain is still off - every
 * register write is then dropped.  A power driver whose domain gates an IOMMU
 * register file calls this once power is actually up, before the client starts
 * DMA, so the block gets a valid page table base and interrupt setup.
 *
 * Returns 0 on success, negative errno otherwise.
 */
int mtk_iommu_hw_reinit(struct device *iommu_dev);

#endif /* __SOC_MEDIATEK_MTK_IOMMU_H__ */
