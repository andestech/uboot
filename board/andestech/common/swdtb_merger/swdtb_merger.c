// SPDX-License-Identifier: GPL-2.0
/*
 * swdtb merger for Andes dtb
 *
 * Copyright (C) 2024 Andes Technology Corporation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <console.h>
#include <linux/ctype.h>
#include <linux/libfdt.h>
#include <fdt.h>
#include "swdtb_merger.h"

/*
 * The table for adding property or changing node information.
 * Assign the value of the first element to be SWDTB_ENABLE
 * or SWDTB_DISABLE to enable or disable a sub-feature.
 */
struct swdtb_table dtb_merge_table[] = {
	{SWDTB_ENABLE,	1,
	 "plicsw compatible string",	plicsw_fixup},
	{SWDTB_ENABLE,	1,
	 "plmt compatible string",	plmt_fixup},
	{SWDTB_ENABLE,	1,
	 "using generic dma",		using_generic_dma},
	{SWDTB_ENABLE,	1,
	 "using generic sdc",		using_generic_sdc},
	{SWDTB_ENABLE,	1,
	 "change ax25 to ae350",	ae350_fixup},
	{SWDTB_ENABLE,	COUNT_INFINITE,
	 "isa string for Linux 6.6",	riscv_isa_fixup},
	{SWDTB_ENABLE,	COUNT_INFINITE,
	 "using andestech cpu intc",	cpu_intc_fixup},
	{SWDTB_ENABLE,	1,
	 "set l2c cache line",		l2c_cache_line_fixup},
	{SWDTB_ENABLE,	1,
	 "l2c interrupt pin",		l2c_interrupt_fixup},
	{SWDTB_ENABLE,	1,
	 "spi quad mode",		spi_quad_read_fixup},
	{SWDTB_ENABLE,	1,
	 "dma type to dma",		dma_type_to_dma_fixup},
	{SWDTB_ENABLE,	1,
	 "dma type to mac",		dma_type_to_mac_fixup},
	{SWDTB_ENABLE,	1,
	 "dma type to mmc",		dma_type_to_mmc_fixup},
	{SWDTB_ENABLE,	1,
	 "dma type to snd",		dma_type_to_snd_fixup},
	{SWDTB_ENABLE,	1,
	 "dma type to lcd",		dma_type_to_lcd_fixup},
	{SWDTB_ENABLE,	1,
	 "add hpm event",		andespmu_event_fixup},
	{SWDTB_ENABLE,	1,
	 "add dma rxtx",		mmc_dma_rxtx_fixup},
	{SWDTB_ENABLE,	1,
	 "add dmas",			mmc_dma_dmas_fixup},
	{SWDTB_ENABLE,	1,
	 "add dma cell",		dma_cells_fixup},
	{SWDTB_ENABLE,	1,
	 "fix uart baud rate",		uart_baudrate_fixup},
	{SWDTB_ENABLE,	1,
	 "fix bootargs baud rate",	bootargs_baudrate_fixup},
	{SWDTB_ENABLE,	1,
	 "fix stdout baud rate",	stdout_baudrate_fixup},
	{SWDTB_ENABLE,	1,
	 "add dma spi_tx spi_rx",	spi_dma_rxtx_fixup},
	{SWDTB_ENABLE,	1,
	 "add dmas to spi",		spi_dma_dmas_fixup},
};

/*
 * The table is for appending nodes only.
 * If you want to disable a sub-feature, change SWDTB_ENABLE to SWDTB_DISABLE
 */
struct swdtb_table dtb_insert_table[] = {
	{SWDTB_ENABLE,	1,
	 "insert inject node",		insert_inject_node},
	{SWDTB_ENABLE,	1,
	 "insert global dma pool node",	dma_global_pool_fixup},
};

static void process_string_data(void *blob, int node, char *name, char *value)
{
	int element_cnt;
	int ret;

	dtb_debug("Name(s): %s: %s\n", name, value);
	element_cnt = sizeof(dtb_merge_table) / sizeof(struct swdtb_table);

	for (int idx = 0 ; idx < element_cnt; idx++) {
		if (dtb_merge_table[idx].enable &&
		    dtb_merge_table[idx].count) {
			ret = dtb_merge_table[idx].fixup((void *)blob, node,
							 (char *)name, value);
			if (!ret && dtb_merge_table[idx].count &&
			    dtb_merge_table[idx].count < COUNT_MAX) {
				/* to reduce the loop */
				dtb_merge_table[idx].count--;
			}
		}
	}
}

static void process_numeral_data(void *blob, int node, char *name, int len)
{
#if ANDES_SWDTB_MERGER_DEBUG_MSG
	const u32 *value;

	value = fdt_getprop(blob, node, name, NULL);
	if ((value) && (len % 4 == 0)) {
		for (int idx = 0; idx < len / 4; idx++) {
			dtb_debug("Name: %s: %08x\n",
				  name, fdt32_to_cpu(*(value + idx)));
		}
	}
#endif
	/* Still no code here */
}

static void process_insert_node(void *fdt)
{
	int element_cnt;

	/* Begin appending a new node.*/
	element_cnt = sizeof(dtb_insert_table) / sizeof(struct swdtb_table);
	for (int idx = 0 ; idx < element_cnt; idx++) {
		if (dtb_insert_table[idx].enable &&
		    dtb_insert_table[idx].count) {
			/*
			 * There is no need to decrease the count, as the
			 * function is executed only once here.
			 */
			dtb_insert_table[idx].fixup(fdt, 0, NULL, NULL);
		}
	}
}

/**
 * List all properties in a node, one per line.
 * @blob:	FDT blob
 * @node:	Node to display
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
static int list_properties(const void *blob, int node)
{
	const struct fdt_property *data;
	const char *name;
	u32 len;
	int prop;

	prop = fdt_first_property_offset(blob, node);
	do {
		/* Stop silently when there are no more properties */
		if (prop < 0)
			return prop == -FDT_ERR_NOTFOUND ? 0 : prop;

		data = fdt_get_property_by_offset(blob, prop, &len);
		name = fdt_string(blob, fdt32_to_cpu(data->nameoff));
		if (name) {
			if (fdt_data_is_one_string(data->data, len)) {
				/* The String data */
				process_string_data((void *)blob, node,
						    (char *)name,
						    (char *)data->data);
			} else {
				/* The numeral data */
				process_numeral_data((void *)blob, node,
						     (char *)name, len);
			}
		}
		prop = fdt_next_property_offset(blob, prop);
	} while (1);
}

/**
 * Traverse all of node and its property
 * support 3 sub-layer under "/"", ae350 max is 4 layer.
 * the order is root -> node -> subnode -> childnode
 * The time complexity is O(M x N)
 * M is the properties of the target DTB
 * N is the element of dtb_merge_table
 * @fdt_blob:	The address for the fdt_blob
 */
static int swdtb_find_node(void *fdt)
{
	int parent, node, subnode, childnode;

	dtb_debug("Address:%016lx\n", (unsigned long)fdt);

	parent = fdt_path_offset(fdt, "/");
	if (parent < 0) {
		log_err("Error on find /\n");
		return -ENODEV;
	}

	/* For root node property, like compatible string */
	list_properties(fdt, node);

	fdt_for_each_subnode(node, fdt, parent) {
		list_properties(fdt, node);

		fdt_for_each_subnode(subnode, fdt, node) {
			list_properties(fdt, subnode);

			/* For the changed Flash information under the node of
			 * the SPI, we need add one more layer.
			 * It's full path is "/" => "soc" => spi => flash
			 */
			fdt_for_each_subnode(childnode, fdt, subnode) {
				/* For level 3 subnode */
				list_properties(fdt, childnode);
			}
		}
	}

	process_insert_node(fdt);

	return 0;
}

/**
 * The main entry of swdtb merger
 * @fdt_blob:	The address for the fdt_blob
 * @is_hwdtb:	True is using built-in DTB.
 */
void swdtb_merger(void *fdt_blob, int is_hwdtb)
{
	/* Cosnsole record for printf message before the serial initial */
	console_record_init();
	console_record_reset_enable();

	/*
	 * The SWDTB merger entry is before spl_clear_bss.
	 * All global variables must be initialized before use.
	 */
	swdtb_global_initial();

	printf("Using swdtb merger");
	if (is_hwdtb) {
		global_dtb_type = DTB_TYPE_HW_DTB;
		printf(" for built-in DTB\n");
	} else {
		global_dtb_type = DTB_TYPE_USER;
		printf("\n");
	}

	if (fdt_magic((void *)fdt_blob) != FDT_MAGIC) {
		printf("FDT_MAGIC is not match\n");
		return;
	}

	/* Increase fdt space */
	fdt_increase_size(fdt_blob, 4096);

	swdtb_find_node(fdt_blob);
}

/**
 * To hook the original fdt_blob, Use SWDTB_FDTBLOB instead.
 * @fdt_blob:	The pointer to the address of fdt_blob
 * @is_hwdtb:	True is using built-in DTB.
 */
void swdtb_merger_hook_fdtblob(void **fdt_blob, int is_hwdtb)
{
#if CONFIG_IS_ENABLED(RISCV_MMODE)
	memcpy((void *)SWDTB_FDTBLOB, *fdt_blob, fdt_totalsize(*fdt_blob));
	*fdt_blob = map_sysmem(SWDTB_FDTBLOB, 0);
	swdtb_merger((void *)SWDTB_FDTBLOB, is_hwdtb);
#endif
}

/**
 * To show the console record per line
 * Should only be used after serial is initialized
 *
 * Return: 0 on success, or a negative error number
 */
int swdtb_merger_show_console_record(void)
{
	int ret;
	char buf[MAX_STRING_BYTE] = { 0 };

	while (1) {
		/*
		 * "sizeof(buf) - 5" refers to function fastboot_multiresponse
		 * in drivers/fastboot
		 */
		ret = console_record_readline(buf, sizeof(buf) - 5);

		if (ret > 1) {
			printf("%s\n", buf);
		} else if (ret < 0) {
			printf("error on console_record_readline:%d\n", ret);
			if (ret == -ENOSPC)
				printf("please increase CONFIG_CONSOLE_RECORD_OUT_SIZE_F\n");
			return ret;
		} else if (*buf == '\0') {
			/*
			 * When ret == 1 and buf == '\0', it means we are done.
			 * When ret == 0 and buf == '\0', it means that the
			 * console record output mechanism hit an incomplete
			 * string and then go to error handling.
			 * In both cases, all of them need to be terminated.
			 */
			break;
		}
	}

	return 0;
}
