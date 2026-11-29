/* SPDX-License-Identifier: GPL-2.0-only */
/*
 *  MTK SPI bus driver definitions
 *
 * Copyright (c) 2015 MediaTek Inc.
 * Author: Leilk Liu <leilk.liu@mediatek.com>
 */

#ifndef ____LINUX_PLATFORM_DATA_SPI_MTK_H
#define ____LINUX_PLATFORM_DATA_SPI_MTK_H

struct spi_device;

/* Board specific platform_data */
struct mtk_chip_config {
	u32 sample_sel;

	u32 cs_setuptime;
	u32 cs_holdtime;
	u32 cs_idletime;
	u32 tick_delay;
};

/* XIAOMI ADD: controller clock gating for clients outside a transfer */
void mt_spi_enable_master_clk(struct spi_device *spidev);
void mt_spi_disable_master_clk(struct spi_device *spidev);
#endif
