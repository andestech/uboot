/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Header file for the swdtb merger for Andes dtb
 *
 * Copyright (C) 2024 Andes Technology Corporation
 */
#ifndef __SWDTB_MERGER_FIXUP_H_
#define __SWDTB_MERGER_FIXUP_H_

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "swdtb_tool.h"
#include "swdtb_config.h"
#include "andes_hpm.h"

/* For the uncountable */
#define COUNT_INFINITE	(0xFFFFFFFF)
#define COUNT_MAX	(4096)

#define SWDTB_ENABLE	(1)
#define SWDTB_DISABLE	(0)

struct swdtb_table {
	unsigned int enable;
	unsigned int count;
	char *name;
	int (*fixup)(void *fdt, int node, char *name, char *value);
};

int plicsw_fixup(void *fdt, int node, char *name, char *value);
int using_generic_dma(void *fdt, int node, char *name, char *value);
int using_generic_sdc(void *fdt, int node, char *name, char *value);
int ae350_fixup(void *fdt, int node, char *name, char *value);
int plmt_fixup(void *fdt, int node, char *name, char *value);
int cpu_intc_fixup(void *fdt, int node, char *name, char *value);

int riscv_isa_fixup(void *fdt, int node, char *name, char *value);
int andespmu_node_fixup(void *fdt, int node, char *name, char *value);

int l2c_cache_line_fixup(void *fdt, int node, char *name, char *value);
int l2c_interrupt_fixup(void *fdt, int node, char *name, char *value);

int spi_quad_read_fixup(void *fdt, int node, char *name, char *value);

int dma_type_to_dma_fixup(void *fdt, int node, char *name, char *value);
int dma_type_to_mac_fixup(void *fdt, int node, char *name, char *value);
int dma_type_to_mmc_fixup(void *fdt, int node, char *name, char *value);
int dma_type_to_snd_fixup(void *fdt, int node, char *name, char *value);
int dma_type_to_lcd_fixup(void *fdt, int node, char *name, char *value);

int insert_inject_node(void *fdt, int node, char *name, char *value);
int dma_global_pool_fixup(void *fdt, int node, char *name, char *value);

int andespmu_event_fixup(void *fdt, int node, char *name, char *value);

#define DMA_HANDSHAKE_ID_SPI_TX	0x0
#define DMA_HANDSHAKE_ID_SPI_RX	0x1
#define DMA_HANDSHAKE_ID_MMC	0x9

int mmc_dma_rxtx_fixup(void *fdt, int node, char *name, char *value);
int mmc_dma_dmas_fixup(void *fdt, int node, char *name, char *value);
int spi_dma_rxtx_fixup(void *fdt, int node, char *name, char *value);
int spi_dma_dmas_fixup(void *fdt, int node, char *name, char *value);
int dma_cells_fixup(void *fdt, int node, char *name, char *value);

int uart_baudrate_fixup(void *fdt, int node, char *name, char *value);
int bootargs_baudrate_fixup(void *fdt, int node, char *name, char *value);
int stdout_baudrate_fixup(void *fdt, int node, char *name, char *value);
#endif
