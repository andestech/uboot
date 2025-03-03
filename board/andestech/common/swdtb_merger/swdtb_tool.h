/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Header file for the swdtb merger for Andes dtb
 *
 * Copyright (C) 2024 Andes Technology Corporation
 */
#ifndef __SWDTB_TOOL_H_
#define __SWDTB_TOOL_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <linux/libfdt.h>
#include <linux/ctype.h>
#include <fdtdec.h>
#include <fdt_support.h>
#include "swdtb_config.h"
#include "swdtb_merger_fixup.h"
#include "swdtb_merger.h"
#include "swdtb_tool.h"
#include "../../../scripts/dtc/libfdt/libfdt_internal.h"

typedef u32 cell_t;

#define KNRM  "\x1B[0m"
#define KRED  "\x1B[31m"
#define KGRN  "\x1B[32m"
#define KYEL  "\x1B[33m"
#define KBLU  "\x1B[34m"
#define KMAG  "\x1B[35m"
#define KCYN  "\x1B[36m"
#define KWHT  "\x1B[37m"

#define IRQ_TYPE_NONE		0
#define IRQ_TYPE_EDGE_RISING	1
#define IRQ_TYPE_EDGE_FALLING	2
#define IRQ_TYPE_EDGE_BOTH	(IRQ_TYPE_EDGE_FALLING | IRQ_TYPE_EDGE_RISING)
#define IRQ_TYPE_LEVEL_HIGH	4
#define IRQ_TYPE_LEVEL_LOW	8

enum dma_type {
	DMA_TYPE_INIT = 0,
	DMA_TYPE_COHERENT = 1,
	DMA_TYPE_NONCOHERENT = 2,
};

enum dtb_type {
	DTB_TYPE_INIT = 0,
	DTB_TYPE_USER = 1,
	DTB_TYPE_HW_DTB = 2,
};

extern enum dtb_type global_dtb_type;

enum reserved_mem_type {
	RESERVED_MEM_INIT = 0,
	RESERVED_MEM_IN_DTB = 1,
	RESERVED_MEM_EMPTY = 2,
};

extern enum reserved_mem_type global_reserved_type;

void swdtb_global_initial(void);

bool fdt_data_is_one_string(const char *data, int len);

enum compat_type {
	COMPAT_TYPE_REPLACE,
	COMPAT_TYPE_APPEND,
};
int compatible_change(void *fdt, int node, char *name, char *value,
		      char *old_str, char *new_str, int type);

int dma_type_to_node(void *fdt, int node, char *name, const char *target_node);
int dma_type_fixup(void *fdt, int node, char *name,
		   char *value, const char *target_node);
void dma_type_from_mmc_node(void *fdt);
int find_node_for_gnog(void *fdt, const char *node_nog, const char *node_g);

void show_rawdtb(const char *prop_name, const char *node_name);

#define RETURN_DONE	0
#define RESULT_STRING	0
#define RESULT_NUMERAL	1
void show_result(const void *fdt, int node, const char *prop_name, int type);
void show_result_multi_num(const void *fdt, int node,
			   const char *prop_name, int num_count);

int show_reserved_memory_node(const void *fdt, int node,
			      const char *compatible);

struct dmas {
	fdt32_t phandle;
	fdt32_t handshake_id;
};
int dma_set_dmas_array(void *fdt, int node, struct dmas *arr, int arr_sz);

#if defined(CONFIG_SPL_BUILD) && CONFIG_IS_ENABLED(USE_TINY_PRINTF)
char *simple_itoa(ulong val);
#endif

int count_serial_length(const char *serial_string);
char *replace_serial_string(const char *origin_string, int replace_start,
			    int replace_length, const char *new_string,
			    int new_length);

int fdt_node_name_cmp(const void *fdt, int node, const char *target_node);
int find_interrupt_node(const void *fdt);
#endif
