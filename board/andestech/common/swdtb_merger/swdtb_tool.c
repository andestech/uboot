// SPDX-License-Identifier: GPL-2.0
/*
 * swdtb merger for Andes dtb
 *
 * Copyright (C) 2024 Andes Technology Corporation
 *
 */

#include "swdtb_tool.h"

/*
 * The SWDTB merger entry precedes spl_clear_bss.
 * All global variables must be initialized before use.
 */
enum dma_type global_dma_type;
enum dtb_type global_dtb_type;
enum reserved_mem_type global_reserved_type;

void swdtb_global_initial(void)
{
	/*
	 * All global variables will be reset in spl_clear_bss.
	 * Please note the life of these variables.
	 */
	global_dma_type = DMA_TYPE_INIT;
	global_dtb_type = DTB_TYPE_INIT;
	global_reserved_type = RESERVED_MEM_INIT;
}

bool fdt_data_is_one_string(const char *data, int len)
{
	return ((len > 0) && (strnlen(data, len) == len - 1));
}

/*
 * The basic function for change compatible from old_str ot new_str
 *
 * @return 0 if ok, or FDT_ERR... if not.
 */
int compatible_change(void *fdt, int node, char *name, char *value,
		      char *old_str, char *new_str, int type)
{
	char *prop_name = "compatible";
	int ret;
	int (*comp_fixup)(void *fdt, int nodeoffset, const char *name,
			  const void *val, int len);

	if (type == COMPAT_TYPE_REPLACE)
		comp_fixup = fdt_setprop;
	else
		comp_fixup = fdt_appendprop;

	if ((strcmp(name, prop_name) == 0) &&
	    (strcmp(value, old_str) == 0)) {
		dtb_info("RAW: %s: %s\n", (char *)name, (char *)value);

		ret = comp_fixup(fdt, node, name, new_str,
				 strlen(new_str) + 1);
		if (ret) {
			dtb_error("Error on comp_fixup: %s\n",
				  fdt_strerror(ret));
		}

		show_result(fdt, node, prop_name, RESULT_STRING);

		return ret;
	}

	return !(RETURN_DONE);
}

void show_rawdtb(const char *prop_name, const char *node_name)
{
	dtb_info("No %s in %s\n", prop_name, node_name);
}

/*
 * This fixup will search dma-coherent and dma-noncoherent in the dtb
 * and set the coherent/noncoherent to global variable
 * finally, set the global variable to the target node.
 */
int dma_type_to_node(void *fdt, int node, char *name, const char *target_node)
{
	const char *target_1 = "dma-coherent";
	const char *target_2 = "dma-noncoherent";
	const char *target;
	const u32 *value;
	int ret;

	value = fdt_getprop(fdt, node, target_1, NULL);
	if (value) {
		/* Find the result */
		dtb_debug("Find %s in %s\n", target_1, target_node);
		return RETURN_DONE;
	}

	value = fdt_getprop(fdt, node, target_2, NULL);
	if (value) {
		/* Find the result */
		dtb_debug("Find %s in %s\n", target_2, target_node);
		return RETURN_DONE;
	}

	show_rawdtb(target_1, target_node);
	show_rawdtb(target_2, target_node);

	/* find global dma type coherent / noncoherent type */
	if (global_dma_type == DMA_TYPE_INIT) {
		const u32 *target_1_idx;

		target_1_idx = fdt_getprop(fdt, 0, target_1, NULL);
		if (target_1_idx) {
			global_dma_type = DMA_TYPE_COHERENT;
			printf("Bitmap's DMA type is %s\n", target_1);
		} else {
			/* The AX45MP_4C Gen1 is using the legecy DMA */
			dma_type_from_mmc_node(fdt);

			if (global_dma_type == DMA_TYPE_INIT) {
				global_dma_type = DMA_TYPE_NONCOHERENT;
				printf("Bitmap's DMA type is %s\n", target_2);
			}
		}
	}

	if (global_dma_type == DMA_TYPE_COHERENT)
		target = target_1;
	else if (global_dma_type == DMA_TYPE_NONCOHERENT)
		target = target_2;

	ret = fdt_setprop_empty(fdt, node, target);
	if (ret) {
		printf("error on fdt_setprop_empty: %s\n",
		       fdt_strerror(ret));
		return ret;
	}

#ifdef ANDES_SWDTB_MERGER_CHECK
	value = fdt_getprop(fdt, node, target, NULL);
	if (value) {
		/* Find the result */
		printf("Result: %s%s%s in %s%s%s\n",
		       KYEL, target, KNRM, KYEL, target_node, KNRM);
	}
#endif

	return ret;
}

/*
 * Find the DMA node by the compatible string, regardless of whether
 * it ends with 'g' or not. To disregard the order of modification in
 * DMA/MMC node compatible strings, it will search for both strings and
 * return the appropriate one.
 *
 * Example_1: andestech,atfsdc010g or andestech,atfsdc010
 * Example_2: andestech,atcdmac300g or aandestech,atcdmac300
 */
int find_node_for_gnog(void *fdt, const char *node_nog, const char *node_g)
{
	int offset_nog;
	int offset_g;
	int final_node;

	offset_nog = fdt_node_offset_by_compatible(fdt, 0, node_nog);

	offset_g = fdt_node_offset_by_compatible(fdt, 0, node_g);

	if (offset_nog > 0) {
		dtb_debug("offset_nog is %d\n", offset_nog);
		final_node = offset_nog;
	}

	if (offset_g > 0) {
		dtb_debug("offset_g is %d\n", offset_g);
		final_node = offset_g;
	}

	return final_node;
}

/*
 * The dma_type_from_mmc_node function attempts to parse
 * the dma-coherent property from the MMC node.
 * In most bitmaps, dma-coherent is located in the root of the FDT.
 * However, in the A[x]45MP4C_Gen1 bitmap, it is placed in
 * subnodes such as mmc, mac, and lcd
 */
void dma_type_from_mmc_node(void *fdt)
{
	const char *mmc_compat_g = "andestech,atfsdc010g";
	const char *mmc_compat = "andestech,atfsdc010";
	const char *target_1 = "dma-coherent";
	int mmc_node;
	const u32 *target_1_idx;

	mmc_node = find_node_for_gnog(fdt, mmc_compat, mmc_compat_g);

	target_1_idx = fdt_getprop(fdt, mmc_node, target_1, NULL);
	if (target_1_idx) {
		global_dma_type = DMA_TYPE_COHERENT;
		printf("Bitmap's DMA type is %s\n", target_1);
	}
}

void show_result(const void *fdt, int node, const char *prop_name, int type)
{
#ifdef ANDES_SWDTB_MERGER_CHECK
	const char *data;
	int count;
	int idx;

	data = (char *)fdt_getprop(fdt, node, prop_name, NULL);
	if (!data)
		dtb_error("Error on fdt_getprop\n");

	if (type == RESULT_STRING) {
		/* The data is of string type; just display it. */
		count = fdt_stringlist_count(fdt, node, prop_name);

		if (count == 1) {
			printf("Result: %s: %s%s%s\n", prop_name,
			       KYEL, data, KNRM);
			return;
		}

		printf("Result: %s: ", prop_name);
		for(idx = 0; idx < count; idx++) {
			data = fdt_stringlist_get(fdt, node, prop_name,
						  idx, NULL);
			printf("%s%s%s", KYEL, data, KNRM);
			if (idx != count - 1)
				printf(", ");
		}
		printf("\n");
	} else {
		printf("Result: %s: %s%d%s\n",
		       prop_name, KYEL, fdt32_to_cpu(*(u32 *)data), KNRM);
	}
#endif
}

void show_result_multi_num(const void *fdt, int node,
			   const char *prop_name, int num_count)
{
#ifdef ANDES_SWDTB_MERGER_CHECK
	const char *data;
	int idx;

	data = (char *)fdt_getprop(fdt, node, prop_name, NULL);
	if (!data)
		dtb_error("Error on fdt_getprop\n");

	printf("Result: %s in %s: %s",
	       prop_name, fdt_get_name(fdt, node, NULL), KYEL);
	for(idx = 0; idx < num_count; idx++) {
		printf("%d ", fdt32_to_cpu(*((u32 *)data + idx)));
	}
	printf("%s\n", KNRM);
#endif
}

int show_reserved_memory_node(const void *fdt, int node,
			      const char *compatible)
{
#ifdef ANDES_SWDTB_MERGER_CHECK
	struct fdt_memory carveout;
	fdt_size_t size;

	const struct fdt_node_header *nh =
		fdt_offset_ptr_(fdt, node);
	printf("Result: %s: %s %s %s\n",
	       compatible, KYEL, nh->name, KNRM);

	carveout.start =
		fdtdec_get_addr_size_auto_noparent(fdt, node,
						   "reg", 0, &size,
						   true);
	if (carveout.start == FDT_ADDR_T_NONE) {
		dtb_debug("failed to read address/size from \"reg\" property\n");
		return -FDT_ERR_NOTFOUND;
	}

	carveout.end = carveout.start + size - 1;

	printf("Reserved %s0x%lx%s ~ %s0x%lx%s\n",
	       KYEL, (unsigned long)carveout.start, KNRM,
	       KYEL, (unsigned long)carveout.end, KNRM);

	return RETURN_DONE;
#endif
}

int dma_type_fixup(void *fdt, int node, char *name,
		   char *value, const char *target_node)
{
	if (fdt_node_name_cmp(fdt, node, target_node))
		return dma_type_to_node(fdt, node, name, target_node);

	return !(RETURN_DONE);
}

int dma_set_dmas_array(void *fdt, int node, struct dmas *arr, int arr_sz)
{
	const char *dmas = "dmas";
	const char *dma_compat = "andestech,atcdmac300";
	const char *dma_compat_g = "andestech,atcdmac300g";
	const u32 *value;
	int dmanode;
	int dma_phandle;
	int ret;
	int idx;
	int total_size;
	int count_fdt32;

	value = fdt_getprop(fdt, node, dmas, NULL);
	if (value)
		return RETURN_DONE;

	dmanode = find_node_for_gnog(fdt, dma_compat, dma_compat_g);
	if (dmanode <= 0)
		return dmanode;

	dma_phandle = fdt_get_phandle(fdt, dmanode);
	if (!dma_phandle) {
		dma_phandle = fdt_create_phandle(fdt, dmanode);
		if (!dma_phandle) {
			dtb_error("Error on fdt_get_phandle: %s\n",
				  fdt_strerror(dma_phandle));
			return dma_phandle;
		}
	}

	for (idx = 0; idx < arr_sz; idx++) {
		/* Only even indices store the DMA's phandle */
		arr[idx].phandle = cpu_to_fdt32(dma_phandle);
	}

	total_size = arr_sz * sizeof(struct dmas);
	count_fdt32 = total_size / sizeof(fdt32_t);

	ret = fdt_appendprop(fdt, node, dmas, arr, total_size);
	if (ret) {
		printf("fdt_appendprop: err=%s\n", fdt_strerror(ret));
		return ret;
	}

	show_result_multi_num(fdt, node, dmas, count_fdt32);

	return ret;
}

#if defined(CONFIG_SPL_BUILD) && CONFIG_IS_ENABLED(USE_TINY_PRINTF)
char *simple_itoa(ulong i)
{
	static char local_toa[22];
	/* 21 digits plus null terminator, good for 64-bit or smaller ints */
	char *p = &local_toa[21];

	*p-- = '\0';
	do {
		*p-- = '0' + i % 10;
		i /= 10;
	} while (i > 0);
	return p + 1;
}
#endif

int count_serial_length(const char *serial_string)
{
	int count = 0;

	while (isdigit(*serial_string++))
		++count;

	return count;
}

char *replace_serial_string(const char *origin_string, int replace_start,
			    int replace_length, const char *new_string,
			    int new_length)
{
	int new_size;
	char *comb_string;

	/* Add 1 space to copy the \0. */
	new_size = strlen(origin_string) - replace_length + new_length + 1;
	comb_string = calloc(1, new_size);

	strncpy(comb_string, origin_string, replace_start);
	strncpy(comb_string + replace_start, new_string, new_length);

	strncpy(comb_string + replace_start + new_length,
		origin_string + replace_start + replace_length,
		strlen(origin_string) - replace_start - replace_length + 1);

	return comb_string;
}

int fdt_node_name_cmp(const void *fdt, int node, const char *target_node)
{
	const char *full_name;
	int length;

	length = strlen(target_node);
	full_name = fdt_get_name(fdt, node, NULL);

	if (strncmp(full_name, target_node, length) == 0 &&
	    (full_name[length] == '@' || full_name[length] == '\0'))
		return 1;
	else
		return 0;
}

int find_interrupt_node(const void *fdt)
{
	const char *irq_compat = "riscv,plic0";
	const char *aplic_compat = "riscv,aplic";
	const char *m_children = "riscv,children";
	int irq_node;
	const fdt32_t *s_phandle;

	/* Find the interrupt controller node using plic */
	irq_node = fdt_node_offset_by_compatible(fdt, 0, irq_compat);
	if (irq_node > 0)
		return irq_node;

	/* Find the interrupt controller node using aplic */
	fdt_for_each_node_by_compatible(irq_node, fdt, -1, aplic_compat) {
		/* If the node has "riscv,children", it's m-mode aplic */
		s_phandle = fdt_getprop(fdt, irq_node, m_children, NULL);
		if (s_phandle)
			continue;
		return irq_node;
	}

	dtb_error("Cannot find the interrupt\n");
	return 0;
}
