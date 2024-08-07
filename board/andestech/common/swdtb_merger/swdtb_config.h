/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Configure header file for the swdtb merger for Andes dtb
 *
 * Copyright (C) 2024 Andes Technology Corporation
 */
#ifndef __SWDTB_CONFIG_H_
#define __SWDTB_CONFIG_H_

#define ANDES_SWDTB_MERGER_CHECK	1
/* Due to the HPM event data to large, default skip printf message */
#define ANDES_SWDTB_MERGER_CHECK_HPM	0

/* Max string line per bytes for console record */
#define MAX_STRING_BYTE			256

/*
 * Before enabling the option ANDES_SWDTB_MERGER_DEBUG_MSG, please increase
 * the size of CONFIG_CONSOLE_RECORD_OUT_SIZE_F in the defconfig.
 * It is highly recommended to add at least an additional 0x4000 in size.
 */
#define ANDES_SWDTB_MERGER_DEBUG_MSG	0
#if ANDES_SWDTB_MERGER_DEBUG_MSG
#define dtb_debug(fmt, args...) do {    \
	printf("%s(): ", __func__);     \
	printf(fmt, ##args);            \
} while (0)
#else
#define dtb_debug(fmt, args...)
#endif

#if ANDES_SWDTB_MERGER_CHECK
#define dtb_info(fmt, args...) do {     \
	printf(fmt, ##args);            \
} while (0)
#else
#define dtb_info(fmt, args...)
#endif

#define dtb_error(fmt, args...) do {                      \
	printf("********** Warning! **********\n");       \
	printf("%s(): ", __func__);                       \
	printf(fmt, ##args);                              \
	printf("******************************\n");       \
} while (0)

/* For adding a new node to the reserved memory */
#define ANDES_INJECT_NODE_START		(0x100000)
#define ANDES_INJECT_NODE_SIZE		(0x100000)

#define ANDES_DMA_POOL_NODE_START	(0x3E800000)
#define ANDES_DMA_POOL_NODE_SIZE	(0x200000)

#endif
