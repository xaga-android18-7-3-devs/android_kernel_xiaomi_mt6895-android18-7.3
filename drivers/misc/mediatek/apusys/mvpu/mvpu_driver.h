/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

static struct apusys_device mvpu_adev;

/* apusys_core.h calls every init hook as int (*)(struct apusys_core_info *) */
struct apusys_core_info;

int mvpu_init(struct apusys_core_info *info);
void mvpu_exit(void);
