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

	return compatible_change(fdt, node, name, value, old_str, new_str);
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

	return compatible_change(fdt, node, name, value, old_str, new_str);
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

	return compatible_change(fdt, node, name, value, old_str, new_str);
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

	return compatible_change(fdt, node, name, value, old_str, new_str);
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

	return compatible_change(fdt, node, name, value, old_str, new_str);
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
 * "rv64imafdc_xandes_xdsp_xandespmu"
 *
 * example 2: in AX27L2
 * "rv64i2p0m2p0a2p0f2p0d2p0c2p0xv5-1p1xdsp0p0" ==>
 * "rv64imafdc_xandes_xdsp_xandespmu"
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int riscv_isa_fixup(void *fdt, int node, char *name, char *value)
{
#define ISA_SUBVERSION_LENGTH	3
#if defined(CONFIG_ARCH_RV64I)
	const char *rv_str = "rv64";
#else
	const char *rv_str = "rv32";
#endif
	const char *xv5_str = "xv5-";
	const char *old_dsp = "xdsp";
	const char *new_dsp = "_xdsp";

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

		if (global_dtb_type == DTB_TYPE_USER) {
			if (!new_dsp_idx || old_xv5_idx) {
				printf("Warning: The %s (%s) needs to be changed\n",
				       prop_name, old_str);
			}
			return RETURN_DONE;
		}

		while (idx < strlen(old_str)) {
			if (!strncmp(&old_str[idx], rv_str, strlen(rv_str))) {
				strncat(new_str, rv_str, strlen(rv_str));

				idx += strlen(rv_str);
				new_idx += strlen(rv_str);
				continue;
			}

			/*
			 * Remove subversion phase
			 * The subversion format is 0p0 1p0 2p0 ....
			 */
			if (isdigit(old_str[idx])) {
				if (old_str[idx + 1] == 'p') {
					if (isdigit(old_str[idx + 2])) {
						idx += ISA_SUBVERSION_LENGTH;
						continue;
					}
				}
			}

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
			if (global_dtb_type == DTB_TYPE_USER) {
				dtb_info("Warning: The %s node need (%s)\n",
					 target_node, target_name);
				return RETURN_DONE;
			}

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

		if (global_dtb_type == DTB_TYPE_USER) {
			/*
			 * The L2C interrupts does not affect booting process,
			 * just skip it when not in use with the built-in DTB.
			 */
			return RETURN_DONE;
		}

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

		if (global_dtb_type == DTB_TYPE_USER) {
			/*
			 * The SPI quad mode does not affect booting process
			 * just skip it.
			 */
			return RETURN_DONE;
		}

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
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		ret = dma_type_to_node(fdt, node, name, target_node);
		return ret;
	}
	return !(RETURN_DONE);
}

int dma_type_to_mac_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "mac";
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		ret = dma_type_to_node(fdt, node, name, target_node);
		return ret;
	}
	return !(RETURN_DONE);
}

int dma_type_to_mmc_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "mmc";
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		ret = dma_type_to_node(fdt, node, name, target_node);
		return ret;
	}
	return !(RETURN_DONE);
}

int dma_type_to_snd_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "snd";
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		ret = dma_type_to_node(fdt, node, name, target_node);
		return ret;
	}
	return !(RETURN_DONE);
}

int dma_type_to_lcd_fixup(void *fdt, int node, char *name, char *value)
{
	const char *target_node = "lcd";
	const char *full_name;
	int ret;

	full_name = fdt_get_name(fdt, node, NULL);
	if (strncmp(full_name, target_node, strlen(target_node)) == 0) {
		ret = dma_type_to_node(fdt, node, name, target_node);
		return ret;
	}
	return !(RETURN_DONE);
}

/**
 * The insert_inject_node() function will add the injection node to
 * reserved-memory. If reserved-memory does not exist, this function
 * will create it as well.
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

	if (global_dtb_type == DTB_TYPE_USER) {
		/*
		 * The inject node does not affect booting process,
		 * just skip it when not in use with the built-in DTB.
		 */
		return RETURN_DONE;
	}

	reserved_off = fdt_path_offset(fdt, "/reserved-memory");
	if (reserved_off > 0) {
		inject_off = fdt_subnode_offset(fdt, reserved_off, node_name);
		if (inject_off > 0) {
			/* The target node andes_inject already exists */
			return RETURN_DONE;
		}
	}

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

	if (global_dtb_type == DTB_TYPE_USER) {
		/*
		 * The dma global pool node does not affect booting process,
		 * just skip it when not in use with the built-in DTB.
		 */
		return RETURN_DONE;
	}

	reserved_off = fdt_path_offset(fdt, "/reserved-memory");
	if (reserved_off > 0) {
		dma_off = fdt_subnode_offset(fdt, reserved_off, node_name);
		if (dma_off > 0) {
			/* The target node dma_global_pool0 already exists */
			return RETURN_DONE;
		}
	}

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
