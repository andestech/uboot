// SPDX-License-Identifier: GPL-2.0
/*
 * swdtb merger for Andes dtb
 *
 * Copyright (C) 2024 Andes Technology Corporation
 *
 */

#include "swdtb_tool.h"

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
		      char *old_str, char *new_str)
{
	char *prop_name = "compatible";
	int ret;

	if ((strcmp(name, prop_name) == 0) &&
	    (strcmp(value, old_str) == 0)) {
		dtb_info("RAW: %s: %s\n", (char *)name, (char *)value);

		ret = fdt_setprop(fdt, node, name, new_str,
				  strlen(new_str) + 1);
		if (ret) {
			dtb_error("Error on fdt_setprop: %s\n",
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

void show_result(const void *fdt, int node, const char *prop_name, int type)
{
#ifdef ANDES_SWDTB_MERGER_CHECK
	const char *data;

	data = (char *)fdt_getprop(fdt, node, prop_name, NULL);
	if (!data)
		dtb_error("Error on fdt_getprop\n");

	if (type == RESULT_STRING) {
		/* The data is of string type; just display it. */
		printf("Result: %s: %s%s%s\n", prop_name, KYEL, data, KNRM);
	} else {
		printf("Result: %s: %s%d%s\n",
		       prop_name, KYEL, fdt32_to_cpu(*(u32 *)data), KNRM);
	}
#endif
}
