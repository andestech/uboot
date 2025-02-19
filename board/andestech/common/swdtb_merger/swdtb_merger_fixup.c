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
#include <linux/ctype.h>
#include <linux/libfdt.h>
#include <log.h>
#include <fdt.h>
#include <fdtdec.h>
#include "swdtb_merger_fixup.h"
#include "swdtb_merger.h"
#include "swdtb_tool.h"

/**
 * The plicsw_fixup() search the old_str and replace it using new_str
 * in interrupt-controller@e6400000 node
 * "riscv,plic1" ==> "andestech,plicsw"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int plicsw_fixup(void *fdt, int node, char *name, char *value)
{
	char *old_str = "riscv,plic1";
	char *new_str = "andestech,plicsw";
	int type = COMPAT_TYPE_REPLACE;

	return compatible_change(fdt, node, name, value,
				 old_str, new_str, type);
}

/**
 * The using_generic_dma() search the old_str and replace it using new_str
 * in dma@f0c00000 node
 * "andestech,atcdmac300g" ==> "andestech,atcdmac300"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int using_generic_dma(void *fdt, int node, char *name, char *value)
{
	char *old_str = "andestech,atcdmac300g";
	char *new_str = "andestech,atcdmac300";
	int type = COMPAT_TYPE_REPLACE;

	return compatible_change(fdt, node, name, value,
				 old_str, new_str, type);
}

/**
 * The using_generic_sdc() search the old_str and replace it using new_str
 * in mmc@f0e00000 node
 * "andestech,atfsdc010g" ==> "andestech,atfsdc010"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int using_generic_sdc(void *fdt, int node, char *name, char *value)
{
	char *old_str = "andestech,atfsdc010g";
	char *new_str = "andestech,atfsdc010";
	int type = COMPAT_TYPE_REPLACE;

	return compatible_change(fdt, node, name, value,
				 old_str, new_str, type);
}

/**
 * The ae350_fixup() search the old_str and replace it using new_str
 * in root node
 * "andestech,ax25" ==> "andestech,ae350"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int ae350_fixup(void *fdt, int node, char *name, char *value)
{
#if defined(CONFIG_ARCH_RV64I)
	char *old_str = "andestech,ax25";
#else
	char *old_str = "andestech,a25";
#endif
	char *new_str = "andestech,ae350";
	int type = COMPAT_TYPE_REPLACE;

	return compatible_change(fdt, node, name, value,
				 old_str, new_str, type);
}

/**
 * The plmt_fixup() search the old_str and replace it using new_str
 * in plmt0@e6000000 node
 * "riscv,plmt0" ==> "andestech,plmt0"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int plmt_fixup(void *fdt, int node, char *name, char *value)
{
	char *old_str = "riscv,plmt0";
	char *new_str = "andestech,plmt0";
	int type = COMPAT_TYPE_REPLACE;

	return compatible_change(fdt, node, name, value,
				 old_str, new_str, type);
}

/**
 * The riscv_isa_fixup() function is used for handling ISA string legacy mode
 * in Linux 6.6.
 * 1. remove version numbers of extension:
 * Example "rv64i2p0m2p0a2p0f2p0d2p0c2p0" ==> "rv64imafdc"
 * 2. change "xv5-1p1" to "xandes"
 * 3. change "xdsp0p0" to "xdsp"
 *
 * example 1: in AX45MP 4C
 * "rv64i2p0m2p0a2p0f2p0d2p0c2p0xv5-1p1xdsp0p0" ==>
 * "rv64imafdc_xandes_xandesdsp_xandespmu"
 *
 * example 2: in AX27L2
 * "rv64i2p0m2p0a2p0f2p0d2p0c2p0xv5-1p1xdsp0p0" ==>
 * "rv64imafdc_xandes_xandesdsp_xandespmu"
 *
 * example 3: in AX45MPV
 * "rv64i2p0m2p0a2p0f2p0d2p0c2p0v0p7p2xv5-1p1xdsp0p0" ==>
 * "rv64imafdcv_xandes_xandesdsp_xandespmu"
 *
 * example 4: in AX45MPV (fixed ISA string)
 * "rv64imafdcv_xandes_xandesdsp_xandespmu" ==>
 * "rv64imafdcv_xandes_xandesdsp_xandespmu"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int riscv_isa_fixup(void *fdt, int node, char *name, char *value)
{
#if defined(CONFIG_ARCH_RV64I)
	const char *rv_str = "rv64";
#else
	const char *rv_str = "rv32";
#endif
	const char *xv5_str = "xv5-";
	const char *old_dsp = "xdsp";
	const char *new_dsp = "_xandesdsp";

	const char *prop_name = "riscv,isa";
	char *old_str = value;
	int idx = 0;
	int new_idx = 0;
	int ret;
	/*
	 * Cannot detect the old string, the old string is a
	 * subset of the new string.
	 * 0 is no new_dsp, 1 indicates that it contains new_dsp.
	 */
	int new_dsp_idx = 0;
	int old_xv5_idx = 0;
	int in_subver_str = 0;

	if (strcmp(name, prop_name) == 0) {
		/* Must using calloc */
		char *new_str = calloc(1, strlen(old_str));

		if (strstr(old_str, new_dsp)) {
			/* Contains new "_xdsp" strings. */
			new_dsp_idx = 1;
		}
		if (strstr(old_str, xv5_str)) {
			/* Contains old "xv5-" strings. */
			old_xv5_idx = 1;
		}

		while (idx < strlen(old_str)) {
			if (!strncasecmp(&old_str[idx], rv_str, strlen(rv_str))) {
				strncat(new_str, rv_str, strlen(rv_str));

				idx += strlen(rv_str);
				new_idx += strlen(rv_str);
				continue;
			}

			/*
			 * Remove subversion phase
			 * The subversion format is 0p0 1p0 2p0 or 0p7p2...
			 */
			if (isdigit(old_str[idx])) {
				idx += 1;
				in_subver_str = 1;
				continue;
			}

			if (in_subver_str && (old_str[idx] == 'p')) {
				idx += 1;
				continue;
			}

			in_subver_str = 0;

			/*
			 * Remove xv5-1p1, comparison to "xv5-" only
			 * the subversion of "xv5" will be processed in remove
			 * subversion phase
			 */
			if (old_xv5_idx &&
			    !strncmp(&old_str[idx],
				     xv5_str, strlen(xv5_str))) {
				const char *new_xv5 = "_xandes";

				strncat(new_str, new_xv5, strlen(new_xv5));

				/* Remove xv5-*/
				idx += strlen(xv5_str);
				new_idx += strlen(new_xv5);
				continue;
			}

			/* Change xdsp to _xdps */
			if (!new_dsp_idx &&
			    !strncmp(&old_str[idx],
				     old_dsp, strlen(old_dsp))) {
				strncat(new_str, new_dsp, strlen(new_dsp));

				idx += strlen(old_dsp);
				new_idx += strlen(new_dsp);
				continue;
			}

			new_str[new_idx] = old_str[idx];
			dtb_debug("Current new ISA string: %s\n", new_str);

			idx++;
			new_idx++;
		}

		/* Add end flag to new string tail */
		new_str[new_idx] = '\0';
		dtb_debug("New string: %s: %s%s%s length:%ld\n",
			  prop_name, KYEL, new_str, KNRM, strlen(new_str));

		if (strncmp(value, new_str, strlen(new_str)) == 0) {
			/* Both strings identical */
			return RETURN_DONE;
		}

		dtb_info("RAW: %s: %s\n", (char *)name, (char *)value);

		/* The end flag not in the strlen, length +1 is needed */
		ret = fdt_setprop(fdt, node, name, new_str,
				  strlen(new_str) + 1);
		free(new_str);
		if (ret) {
			dtb_error("Error on fdt_setprop: %s\n",
				  fdt_strerror(ret));
			return ret;
		}

		ret = andespmu_node_fixup(fdt, node, (char *)prop_name, NULL);
		if (ret) {
			dtb_error("Error on fdt_setprop: %s\n",
				  fdt_strerror(ret));
			return ret;
		}

		show_result(fdt, node, prop_name, RESULT_STRING);

		return ret;
	}

	return !(RETURN_DONE);
}

/**
 * This is the subfeature of riscv_isa_fixup
 * for non sscofpmf and 25/27/45 bitmap we will addend _xandespmu to the
 * isa string
 * "rv64imafdc" ==> "rv64imafdc_xandespmu"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int andespmu_node_fixup(void *fdt, int node, char *name, char *value)
{
	const char *prop_name = "riscv,isa";
	/* For non "sscofpmf" bitmap */
	const char *target_name = "sscofpmf";
	const char *pmu_isa = "_xandespmu";
	const char *cpu_prop = "model";
	const char *cpu_mode;
	const char *compare_model = "andestech,ax65";
	const char *old_str;
	char *new_str;
	int ret;

	old_str = fdt_getprop(fdt, node, prop_name, NULL);

	/* The "sscofpmf" is the major string in this fixup, check first. */
	if (strstr(old_str, target_name)) {
		/* Already contains "sscofpmf" strings. */
		return RETURN_DONE;
	}

	/* The "_xandespmu" is the major string in this fixup, check first. */
	if (strstr(old_str, pmu_isa)) {
		/* Already contains "_xandespmu" strings. */
		return RETURN_DONE;
	}

	cpu_mode = fdt_getprop(fdt, 0, cpu_prop, NULL);
	if (!cpu_mode) {
		printf("Not found cpu model\n");
		return !(RETURN_DONE);
	}

	/* The bitmap cpu is not 25 27 45 */
	if (strcmp(cpu_mode, compare_model) == 0) {
		/* The bitmap is ax65 we don't need to add xandespmu for ax65 */
		printf("CPU is %s\n", compare_model);
		return RETURN_DONE;
	}

	/* Must using calloc */
	new_str = calloc(1, strlen(old_str) + strlen(pmu_isa) + 1);
	strncat(new_str, old_str, strlen(old_str));
	/* +1 for '\0' */
	strncat(new_str, pmu_isa, strlen(pmu_isa) + 1);

	/* The end flag not in the strlen, length +1 is needed */
	ret = fdt_setprop(fdt, node, name, new_str,
			  strlen(new_str) + 1);
	if (ret)
		dtb_error("Error on fdt_setprop: %s\n", fdt_strerror(ret));

	free(new_str);

	return ret;
}

/**
 * The l2c_cache_line_fixup() will read the d-cache-line-size from cpu node
 * and write to L2C node
 * "NONE" ==> "cache-line-size = <0x40>;"
 * in 25 bitmap d-cache-line-size is 32
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int l2c_cache_line_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "l2-cache";
	const char *target_name = "cache-line-size";
	const char *refer_node = "/cpus";
	int cpu_node;
	const char *cpu_prop = "d-cache-line-size";
	int fdt_refer_node;
	const char *full_name;
	const u32 *target_value;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);

	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		const u32 *value;

		value = fdt_getprop(fdt, node, target_name, NULL);
		if (!value) {
			show_rawdtb(target_name, target_node);

			fdt_refer_node = fdt_path_offset(fdt, refer_node);
			cpu_node = fdt_first_subnode(fdt, fdt_refer_node);
			dtb_debug("The fdt_refer_node value: %d\n",
				  fdt_refer_node);

			target_value =
				fdt_getprop(fdt, cpu_node, cpu_prop, NULL);

			dtb_debug("Reference value in CPU node: %d\n",
				  fdt32_to_cpu(*target_value));

			ret = fdt_appendprop_cell(fdt, node, target_name,
						  fdt32_to_cpu(*target_value));
			if (ret) {
				dtb_error("Error on fdt_appendprop_cell: %s\n",
					  fdt_strerror(ret));
			}

			show_result(fdt, node, target_name, RESULT_NUMERAL);

			return ret;
		}
	}

	return !(RETURN_DONE);
}

/**
 * The l2c_interrupt_fixup() will add the interrupts and interrupt-parent
 * into the l2-cache
 * Example:
 * interrupts = <0x10 0x04>;
 * interrupt-parent = <0x06>;
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int l2c_interrupt_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "l2-cache";
	const char *target = "interrupts";
	const char *target_parent = "interrupt-parent";

	/* AE350 PLIC Interrupt Source */
	u32 target_pin = 16;
	u32 target_trig = IRQ_TYPE_LEVEL_HIGH;

	const char *irq_compat = "riscv,plic0";
	const char *irq_cell_str = "#interrupt-cells";
	int irq_node;
	int irq_phandle;
	int irq_cells;

	const fdt32_t *irq_prop;
	const char *full_name;
	u32 tmp[2];
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);

	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		const u32 *value;

		value = fdt_getprop(fdt, node, target, NULL);
		if (value) {
			/* Find the target in the node skip */
			return RETURN_DONE;
		}

		show_rawdtb(target, target_node);

		/* Add interrupt-parent */
		irq_node = fdt_node_offset_by_compatible(fdt, 0, irq_compat);
		if (irq_node < 0) {
			dtb_error("Error on fdt_node_offset_by_compatible: %s\n",
				  fdt_strerror(irq_node));
			return irq_node;
		}

		irq_phandle = fdt_get_phandle(fdt, irq_node);
		if (!irq_phandle) {
			dtb_error("Error on fdt_get_phandle: %s\n",
				  fdt_strerror(irq_phandle));
		}

		/* Add interrupts */
		irq_prop = fdt_getprop(fdt, irq_node,
				       irq_cell_str, NULL);

		if (!irq_prop) {
			dtb_error("Missing %s in interrupt-parent: %d\n",
				  irq_cell_str, *irq_prop);
			return -EINVAL;
		}

		irq_cells = fdt32_to_cpu(*irq_prop);
		if (irq_cells != 2) {
			dtb_error("%s is not equal to 2 (%d)\n",
				  irq_cell_str, irq_cells);
			return -EINVAL;
		}

		/* For cell is 2 */
		ret = fdt_appendprop_u32(fdt, node,
					 target_parent, irq_phandle);
		if (ret < 0) {
			dtb_error("Error on fdt_appendprop_u32 for %s: %s\n",
				  target_parent, fdt_strerror(ret));
			return ret;
		}

		tmp[0] = cpu_to_fdt32(target_pin);
		tmp[1] = cpu_to_fdt32(target_trig);

		ret = fdt_appendprop(fdt, node, target,
				     tmp, sizeof(tmp));
		if (ret) {
			dtb_error("Error on fdt_appendprop: %s\n",
				  fdt_strerror(ret));
		}

		show_result(fdt, node, target, RESULT_NUMERAL);
		show_result(fdt, node, target_parent, RESULT_NUMERAL);

		return ret;
	}

	return !(RETURN_DONE);
}

/**
 * The spi_quad_read_fixup() enables quad mode for SPI flash by inserting
 * "spi-rx-bus-width" and "spi-tx-bus-width" into SPI flash subnode
 * example:
 * spi-rx-bus-width = <0x04>;
 * spi-tx-bus-width = <0x04>;
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int spi_quad_read_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "flash";
	const char *tx_name = "spi-tx-bus-width";
	const char *rx_name = "spi-rx-bus-width";
	const char *full_name;
	const u32 tx_value = 4;
	const u32 rx_value = 4;
	int tx_ret;
	int rx_ret;

	full_name = fdt_get_name(fdt, node, NULL);

	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		const u32 *value;

		value = fdt_getprop(fdt, node, tx_name, NULL);
		if (!value) {
			show_rawdtb(tx_name, target_node);

			tx_ret = fdt_appendprop_cell(fdt, node,
						     tx_name, tx_value);
			if (tx_ret) {
				dtb_error("Error on %s fdt_appendprop_cell: %s\n",
					  tx_name, fdt_strerror(tx_ret));
			}

			show_result(fdt, node, tx_name, RESULT_NUMERAL);
		}

		value = fdt_getprop(fdt, node, rx_name, NULL);
		if (!value) {
			show_rawdtb(rx_name, target_node);

			rx_ret = fdt_appendprop_cell(fdt, node,
						     rx_name, rx_value);
			if (rx_ret) {
				dtb_error("Error on %s fdt_appendprop_cell: %s\n",
					  rx_name, fdt_strerror(rx_ret));
			}

			show_result(fdt, node, rx_name, RESULT_NUMERAL);
		}

		if (!tx_ret && !rx_ret)
			return RETURN_DONE;
	}

	return !(RETURN_DONE);
}

/**
 * The dma_type_to_xxx_fixup functions use a global variable to
 * record whether the DMA is dma-coherent or dma-noncoherent.
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int dma_type_to_dma_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "dma";
	return dma_type_fixup(fdt, node, name, value, target_node);
}

int dma_type_to_mac_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "mac";
	return dma_type_fixup(fdt, node, name, value, target_node);
}

int dma_type_to_mmc_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "mmc";
	return dma_type_fixup(fdt, node, name, value, target_node);
}

int dma_type_to_snd_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "snd";
	return dma_type_fixup(fdt, node, name, value, target_node);
}

int dma_type_to_lcd_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "lcd";
	return dma_type_fixup(fdt, node, name, value, target_node);
}

/**
 * The insert_inject_node() function will add the injection node to
 * reserved-memory. If reserved-memory does not exist, this function
 * will create it as well. If the reserved-memory node exists before
 * the CPU starts, the SWDTB merger will skip inserting the inject node.
 * reserved-memory {
 *     #address-cells = <0x02>;
 *     #size-cells = <0x02>;
 *     ranges;
 *     andes_inject@100000 {
 *         compatible = "inject";
 *         reg = <0x00 0x100000 0x00 0x100000>;
 *         reusable;
 *     };
 * };
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int insert_inject_node(void *fdt, int node, char *name, char *value)
{
	struct fdt_memory inject_node = {
		.start = ANDES_INJECT_NODE_START,
		.end = ANDES_INJECT_NODE_START + ANDES_INJECT_NODE_SIZE - 1,
	};

	unsigned long flags = 0;
	int ret;
	const char *node_name = "andes_inject";
	const char *compatible = "inject";
	int reserved_off;
	int inject_off;
	u32 phandle;
	u32 rmem_offset;

	reserved_off = fdt_path_offset(fdt, "/reserved-memory");
	if (reserved_off > 0) {
		if (global_reserved_type == RESERVED_MEM_INIT)
			global_reserved_type = RESERVED_MEM_IN_DTB;

		if (global_reserved_type == RESERVED_MEM_IN_DTB) {
			printf("%sReserved-memory node exists in the DTB%s\n",
			       KYEL, KNRM);
			printf("%sSkip insertion of %s%s\n",
			       KYEL, node_name, KNRM);
			return RETURN_DONE;
		}

		inject_off = fdt_subnode_offset(fdt, reserved_off, node_name);
		if (inject_off > 0) {
			/* The target node andes_inject already exists */
			return RETURN_DONE;
		}
	}

	if (global_reserved_type == RESERVED_MEM_INIT)
		global_reserved_type = RESERVED_MEM_EMPTY;

	/* Inject the reserved-memory nodes into the DTS */
	ret = fdtdec_add_reserved_memory(fdt, node_name, &inject_node,
					 &compatible, 1, &phandle, flags);
	if (ret) {
		dtb_error("fdtdec_add_reserved_memory failed:%s\n",
			  fdt_strerror(ret));
		return ret;
	}

	/*
	 * In order to find the node we added, use the "phandle"
	 * to point to it.
	 */
	rmem_offset = fdt_node_offset_by_phandle(fdt, phandle);
	if (rmem_offset)
		fdt_setprop_empty(fdt, rmem_offset, "reusable");

	ret = show_reserved_memory_node(fdt, rmem_offset, compatible);

	return ret;
}

/**
 * This fixup will add the injection node to reserved-memory.
 * If reserved-memory does not exist, this fixup will create it as well.
 * If the reserved-memory node exists before the CPU starts, the SWDTB
 * merger will skip inserting the dma_global_pool0 node.
 * reserved-memory {
 *     #address-cells = <0x02>;
 *      #size-cells = <0x02>;
 *      ranges;
 *      andes_dma_global_pool0@3e800000 {
 *           linux,dma-default;
 *           compatible = "shared-dma-pool";
 *           reg = <0x00 0x3e800000 0x00 0x200000>;
 *           phandle = <0x06>;
 *           no-map;
 *     };
 * };
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int dma_global_pool_fixup(void *fdt, int node, char *name, char *value)
{
	/* For AE350 platform */
	struct fdt_memory dma_pool = {
		.start = ANDES_DMA_POOL_NODE_START,
		.end = ANDES_DMA_POOL_NODE_START + ANDES_DMA_POOL_NODE_SIZE - 1,
	};

	unsigned long flags = FDTDEC_RESERVED_MEMORY_NO_MAP;
	int ret;
	int reserved_off;
	int dma_off;
	const char *node_name = "dma_global_pool0";
	const char *compatible = "shared-dma-pool";
	const char *dma_default = "linux,dma-default";
	u32 phandle;
	u32 rmem_offset;

	reserved_off = fdt_path_offset(fdt, "/reserved-memory");
	if (reserved_off > 0) {
		if (global_reserved_type == RESERVED_MEM_INIT)
			global_reserved_type = RESERVED_MEM_IN_DTB;

		if (global_reserved_type == RESERVED_MEM_IN_DTB) {
			printf("%sReserved-memory node exists in the DTB%s\n",
			       KYEL, KNRM);
			printf("%sSkip insertion of %s%s\n",
			       KYEL, node_name, KNRM);
			return RETURN_DONE;
		}

		dma_off = fdt_subnode_offset(fdt, reserved_off, node_name);
		if (dma_off > 0) {
			/* The target node dma_global_pool0 already exists */
			return RETURN_DONE;
		}
	}

	if (global_reserved_type == RESERVED_MEM_INIT)
		global_reserved_type = RESERVED_MEM_EMPTY;

	/* Inject the reserved-memory nodes into the DTS */
	ret = fdtdec_add_reserved_memory(fdt, node_name, &dma_pool,
					 &compatible, 1, &phandle, flags);
	if (ret) {
		dtb_error("fdtdec_add_reserved_memory failed: %s\n",
			  fdt_strerror(ret));
		return ret;
	}

	rmem_offset = fdt_node_offset_by_phandle(fdt, phandle);
	if (rmem_offset)
		fdt_setprop_empty(fdt, rmem_offset, dma_default);

	ret = show_reserved_memory_node(fdt, rmem_offset, compatible);

	return ret;
}

/**
 * The andespmu_event_fixup() will add riscv,raw-event-to-mhpmcounters,
 * riscv,event-to-mhpmcounters and riscv,event-to-mhpmevent into pmu node,
 * porting from OpenSBI
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int andespmu_event_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "pmu";
	const char *cpu_prop = "model";
	const char *full_name;
	const char *cpu_mode;
	const char *cpu_str;
	unsigned long cpu;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		cpu_mode = fdt_getprop(fdt, 0, cpu_prop, NULL);
		if (!cpu_mode) {
			dtb_error("Not found cpu model\n");
			return !(RETURN_DONE);
		}
		/* Get CPU series number */
		cpu_str = cpu_mode + (strlen(cpu_mode) - 2);
		cpu = simple_strtoul(cpu_str, NULL, 10);

		ret = ae350_fdt_add_pmu(fdt, node, cpu);

		return ret;
	}

	return !(RETURN_DONE);
}

int cpu_intc_fixup(void *fdt, int node, char *name, char *value)
{
	char *old_str = "riscv,cpu-intc";
	char *new_str = "andestech,cpu-intc";
	int type = COMPAT_TYPE_APPEND;

	return compatible_change(fdt, node, name, value,
				 old_str, new_str, type);
}

/**
 * This fixup will add the dma_names into mmc node.
 * @return 0 if ok, or FDT_ERR... if not.
 */
int mmc_dma_rxtx_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "mmc";
	const char *dma_names = "dma-names";
	const char *dma_rxtx = "rxtx";
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		const u32 *value;

		value = fdt_getprop(fdt, node, dma_names, NULL);
		if (!value) {
			show_rawdtb(dma_rxtx, target_node);
			/* add default property of fixed link */
			ret = fdt_appendprop_string(fdt, node,
						    dma_names, dma_rxtx);
			if (ret) {
				printf("fdt_appendprop_string: err=%s\n",
				       fdt_strerror(ret));
				return ret;
			}

			show_result(fdt, node, dma_names, RESULT_STRING);
		}

		return ret;
	}

	return !(RETURN_DONE);
}

/**
 * This fixup will add the dmas into mmc node.
 * dmas has two variable, the first is point to the dma node,
 * the second is the fixed handshake id.
 * @return 0 if ok, or FDT_ERR... if not.
 */
int mmc_dma_dmas_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "mmc";
	const char *full_name;
	struct dmas dmas_array[1];

	/* The even indices of the array store the DMA's phandle. */
	dmas_array[0].handshake_id = cpu_to_fdt32(DMA_HANDSHAKE_ID_MMC);

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		return dma_set_dmas_array(fdt, node, dmas_array,
					  ARRAY_SIZE(dmas_array));
	}

	return !(RETURN_DONE);
}

/**
 * This fixup will add the #dma-cells into dma node.
 * The dma-cells are for the format of the 'interrupts' property.
 * @return 0 if ok, or FDT_ERR... if not.
 */
int dma_cells_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "dma";
	const char *dma_cells = "#dma-cells";
	const u32 cells_value = 1;
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		const u32 *value;

		value = fdt_getprop(fdt, node, dma_cells, NULL);
		if (!value) {
			show_rawdtb(dma_cells, target_node);
			ret = fdt_appendprop_cell(fdt, node,
						  dma_cells, cells_value);
			if (ret) {
				printf("fdt_appendprop_string: err=%s\n",
				       fdt_strerror(ret));
				return ret;
			}

			show_result(fdt, node, dma_cells, RESULT_NUMERAL);

			return ret;
		}
	}

	return !(RETURN_DONE);
}

/**
 * uart_baudrate_fixup() modifies or adds the `current-speed` property
 * to all UART nodes in the DTS using the CONFIG_BAUDRATE value.
 *
 * DTS:
 *   serial@f0300000 {
 *     compatible = "andestech,uart16550\0ns16550a";
 *     reg = <0x00 0xf0300000 0x00 0x1000>;
 *     interrupts = <0x09 0x04>;
 *     interrupt-parent = <0x03>;
 *     clock-frequency = <0x12c0000>;
 *     current-speed = <38400>;
 *     reg-shift = <0x02>;
 *     reg-offset = <0x20>;
 *     reg-io-width = <0x04>;
 *     no-loopback-test = <0x01>;
 *   };
 *
 * If CONFIG_BAUDRATE==115200, the function ensures:
 *   current-speed = <115200>;
 *
 * @return 0 if successful, or FDT_ERR... if not.
 */
int uart_baudrate_fixup(void *fdt, int node, char *name, char *value)
{
	const char *uart_compatible = "andestech,uart16550";
	const char *current_speed_name = "current-speed";
	int node_offset = -1;
	int ret;
	int config_baudrate = CONFIG_BAUDRATE;

	/* Iterate through all nodes to find UART nodes */
	while ((node_offset = fdt_node_offset_by_compatible(
			fdt, node_offset, uart_compatible)) >= 0) {
		const u32 *current_speed;
		int len;
		int speed;

		/* Check if `current-speed` already exists */
		current_speed = fdt_getprop(fdt, node_offset,
					    current_speed_name, &len);
		if (current_speed) {
			speed = fdt32_to_cpu(*current_speed);

			/* Skip if speed matches config */
			if (speed == config_baudrate)
				continue;

			dtb_info("Node: %s, Current-speed: %d\n",
				 fdt_get_name(fdt, node_offset, NULL),
				 speed);

			/* If it exists, update the value */
			ret = fdt_setprop_u32(fdt, node_offset,
					      current_speed_name,
					      config_baudrate);
			if (ret) {
				dtb_error("Failed to update %s: %s\n",
					  current_speed_name,
					  fdt_strerror(ret));
				return ret;
			}
		} else {
			/* If it does not exist, add the property */
			ret = fdt_appendprop_u32(fdt, node_offset,
						 current_speed_name,
						 config_baudrate);
			if (ret) {
				dtb_error("Failed to add %s: %s\n",
					  current_speed_name,
					  fdt_strerror(ret));
				return ret;
			}
			dtb_info("Node: %s, no current-speed\n",
				 fdt_get_name(fdt, node_offset, NULL));
		}

		/* Debug output to show the result */
		show_result(fdt, node_offset, current_speed_name,
			    RESULT_NUMERAL);
	}

	/* If no UART nodes were found, return an error */
	if (node_offset < 0 && node_offset != -FDT_ERR_NOTFOUND) {
		dtb_error("Error while searching for UART nodes: %s\n",
			  fdt_strerror(node_offset));
		return node_offset;
	}

	return RETURN_DONE;
}

int search_serial_index_size(const char *origin_string, int *index,
			     const char *baudrate)
{
	char *token;
	char *bootargs_token;
	const char *split_char = " ";
	char *serial_str;
	int replace_length;

	/*
	 * In this context, strndup calls malloc and strncpy,
	 * performing a "full copy" of the entire string size.
	 * This is why we don't use memset for the duplicated string.
	 */
	bootargs_token = strdup(origin_string);

	token = strtok(bootargs_token, split_char);
	while (token) {
		if (strstr(token, "console") &&
		    strstr(token, ",")) {
			break;
		}
		token = strtok(NULL, split_char);
	}
	/* The first character is "," skip by add 1 */
	serial_str = strstr(token, ",") + 1;

	replace_length = count_serial_length(serial_str);

	if (replace_length > 0 &&
	    strncmp(serial_str, baudrate, strlen(baudrate)) == 0) {
		replace_length = 0;
		goto out;
	}

	*index = serial_str - bootargs_token;

out:
	free(bootargs_token);
	return replace_length;
}

int bootargs_baudrate_fixup(void *fdt, int node, char *name, char *value)
{
	const char *prop_name = "bootargs";
	const char *config_baudrate = simple_itoa(CONFIG_BAUDRATE);
	const char *bootargs;
	int replace_length;
	int replace_idx;
	char *new_baudrate;
	int ret;

	if (strncmp(name, prop_name, strlen(prop_name)) == 0) {
		bootargs = fdt_getprop(fdt, node, prop_name, NULL);
		replace_length = search_serial_index_size(bootargs,
							  &replace_idx,
							  config_baudrate);
		if (replace_length == 0)
			return RETURN_DONE;

		dtb_info("Node: %s, %s: %s\n",
			 fdt_get_name(fdt, node, NULL),
			 prop_name, bootargs);

		new_baudrate = replace_serial_string(bootargs,
						     replace_idx,
						     replace_length,
						     config_baudrate,
						     strlen(config_baudrate));
		/* The end flag not in the strlen, length +1 is needed */
		ret = fdt_setprop(fdt, node, prop_name, new_baudrate,
				  strlen(new_baudrate) + 1);
		free(new_baudrate);
		if (ret) {
			dtb_error("Error on fdt_setprop: %s\n",
				  fdt_strerror(ret));
			return ret;
		}

		show_result(fdt, node, prop_name, RESULT_STRING);

		return RETURN_DONE;
	}

	return !(RETURN_DONE);
}

int stdout_baudrate_fixup(void *fdt, int node, char *name, char *value)
{
	const char *prop_stdout = "stdout-path";
	const char *config_baudrate = simple_itoa(CONFIG_BAUDRATE);
	const char *stdout_path;
	char *stdout_parameter;
	int replace_length;
	int replace_idx;
	char *new_baudrate;
	int ret;

	if (strncmp(name, prop_stdout, strlen(prop_stdout)) == 0) {
		/* The stdout-path have already correct */
		stdout_path = fdt_getprop(fdt, node, prop_stdout, NULL);
		if (strstr(stdout_path, config_baudrate))
			return RETURN_DONE;

		/* The stdout-path using full path mode */
		stdout_parameter = strchr(stdout_path, ':');
		if (!stdout_parameter)
			return RETURN_DONE;

		dtb_info("Node: %s, %s: %s\n", fdt_get_name(fdt, node, NULL),
			 prop_stdout, stdout_path);

		/* The first character is ":" skip by set idx = 1 */
		stdout_parameter += 1;
		replace_length = count_serial_length(stdout_parameter);

		replace_idx = stdout_parameter - stdout_path;

		new_baudrate = replace_serial_string(stdout_path,
						     replace_idx,
						     replace_length,
						     config_baudrate,
						     strlen(config_baudrate));

		/* The end flag not in the strlen, length +1 is needed */
		ret = fdt_setprop(fdt, node, prop_stdout, new_baudrate,
				  strlen(new_baudrate) + 1);
		free(new_baudrate);
		if (ret) {
			dtb_error("Error on fdt_setprop: %s\n",
				  fdt_strerror(ret));
			return ret;
		}

		show_result(fdt, node, prop_stdout, RESULT_STRING);

		return RETURN_DONE;
	}

	return !(RETURN_DONE);
}

/**
 * This fixup will add the dma_names into spi node.
 * @return 0 if ok, or FDT_ERR... if not.
 */
int spi_dma_rxtx_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "spi";
	const char *dma_names = "dma-names";
	const char *dma_spi_tx = "spi_tx";
	const char *dma_spi_rx = "spi_rx";
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		const u32 *value;

		value = fdt_getprop(fdt, node, dma_names, NULL);
		if (!value) {
			show_rawdtb(dma_spi_tx, target_node);
			/* add default property of fixed link */
			ret = fdt_appendprop_string(fdt, node,
						    dma_names, dma_spi_tx);
			if (ret) {
				printf("fdt_appendprop_string: err=%s\n",
				       fdt_strerror(ret));
				return ret;
			}

			show_rawdtb(dma_spi_rx, target_node);
			/* add default property of fixed link */
			ret = fdt_appendprop_string(fdt, node,
						    dma_names, dma_spi_rx);
			if (ret) {
				printf("fdt_appendprop_string: err=%s\n",
				       fdt_strerror(ret));
				return ret;
			}

			show_result(fdt, node, dma_names, RESULT_STRING);
		}

		return ret;
	}

	return !(RETURN_DONE);
}

/**
 * This fixup will add the dmas into spi node.
 * dmas has two variable, the first is point to the dma node,
 * the second is the fixed handshake id.
 * @return 0 if ok, or FDT_ERR... if not.
 */
int spi_dma_dmas_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "spi";
	const char *full_name;
	struct dmas dmas_array[2];

	/* The even indices of the array store the DMA's phandle. */
	dmas_array[0].handshake_id = cpu_to_fdt32(DMA_HANDSHAKE_ID_SPI_TX);
	dmas_array[1].handshake_id = cpu_to_fdt32(DMA_HANDSHAKE_ID_SPI_RX);

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		return dma_set_dmas_array(fdt, node, dmas_array,
					  ARRAY_SIZE(dmas_array));
	}

	return !(RETURN_DONE);
}
