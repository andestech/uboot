// SPDX-License-Identifier: GPL-2.0
/*
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2024 Andes Technology Corporation
 */

#include "andes_hpm.h"

const struct event_select andes_hw_evt_selects[] = {
	/* Hardware general events (Type #0) */
	{
		/* perf: cycles (eidx: 0x1) */
		.eidx = SBI_PMU_HW_CPU_CYCLES,
		.select = ANDES_CYCLES
	},
	{
		/* perf: instructions (eidx: 0x2) */
		.eidx = SBI_PMU_HW_INSTRUCTIONS,
		.select = ANDES_INSTRET
	},
	{
		/* perf: cache-references (eidx: 0x3) */
		.eidx = SBI_PMU_HW_CACHE_REFERENCES,
		.select = ANDES_DCACHE_ACCESS
	},
	{
		/* perf: cache-misses (eidx: 0x4) */
		.eidx = SBI_PMU_HW_CACHE_MISSES,
		.select = ANDES_DCACHE_MISS
	},
	{
		/* perf: branches (eidx: 0x5) */
		.eidx = SBI_PMU_HW_BRANCH_INSTRUCTIONS,
		.select = ANDES_CONDITION_BR,
	},
	{
		/* perf: branch-misses (eidx: 0x6) */
		.eidx = SBI_PMU_HW_BRANCH_MISSES,
		.select = ANDES_MISPREDICT_CONDITION_BR,
	},
	/* Hardware cache events (Type #1) */
	{
		/* perf: L1-dcache-loads (eidx: 0x10000) */
		.eidx = SBI_PMU_HW_CACHE_EVENT_IDX(L1D, READ, ACCESS),
		.select = ANDES_DCACHE_LOAD_ACCESS
	},
	{
		/* perf: L1-dcache-loads-misses (eidx: 0x10001) */
		.eidx = SBI_PMU_HW_CACHE_EVENT_IDX(L1D, READ, MISS),
		.select = ANDES_DCACHE_LOAD_MISS
	},
	{
		/* perf: L1-dcache-stores (eidx: 0x10002) */
		.eidx = SBI_PMU_HW_CACHE_EVENT_IDX(L1D, WRITE, ACCESS),
		.select = ANDES_DCACHE_STORE_ACCESS
	},
	{
		/* perf: L1-dcache-store-misses (eidx: 0x10003) */
		.eidx = SBI_PMU_HW_CACHE_EVENT_IDX(L1D, WRITE, MISS),
		.select = ANDES_DCACHE_STORE_MISS
	},
	{
		/* perf: L1-icache-load (eidx: 0x10008) */
		.eidx = SBI_PMU_HW_CACHE_EVENT_IDX(L1I, READ, ACCESS),
		.select = ANDES_ICACHE_ACCESS
	},
	{
		/* perf: L1-icache-load-misses (eidx: 0x10009) */
		.eidx = SBI_PMU_HW_CACHE_EVENT_IDX(L1I, READ, MISS),
		.select = ANDES_ICACHE_MISS
	},
	{ /* sentinel */ }
};

const struct event_counter andes_hw_evt_cnters[] = {
	{
		/* perf: cycles (eidx: 0x1) */
		.eidx_start = SBI_PMU_HW_CPU_CYCLES,
		/* perf: branch-misses (eidx: 0x6) */
		.eidx_end = SBI_PMU_HW_BRANCH_MISSES,
		.ctr_map = ANDES_MHPM_MAP,
	},
	{
		/* perf: L1-dcache-loads (eidx: 0x10000) */
		.eidx_start = SBI_PMU_HW_CACHE_EVENT_IDX(L1D, READ, ACCESS),
		/* perf: L1-dcache-store-misses (eidx: 0x10003) */
		.eidx_end = SBI_PMU_HW_CACHE_EVENT_IDX(L1D, WRITE, MISS),
		.ctr_map = ANDES_MHPM_MAP,
	},
	{
		/* perf: L1-icache-load (eidx: 0x10008) */
		.eidx_start = SBI_PMU_HW_CACHE_EVENT_IDX(L1I, READ, ACCESS),
		/* perf: L1-icache-load-misses (eidx: 0x10009) */
		.eidx_end = SBI_PMU_HW_CACHE_EVENT_IDX(L1I, READ, MISS),
		.ctr_map = ANDES_MHPM_MAP,
	},
	{ /* sentinel */ }
};

const struct raw_event_counter andes2x_raw_evt_cnters[] = {
	{
		.select = ANDES_CYCLES,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INSTRET,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_LOAD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_STORE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ATOMIC_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_SYS_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_COMPUTE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_TAKEN_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_JAL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_JALR_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_RET_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CONTROL_TRANS_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_EX9_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_MUL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_DIV_REMAINDER_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_LOAD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_STORE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_ADD_SUB_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_MUL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_FUSED_MULADD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_DIV_SQUARE_ROOT_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_OTHER_FLOAT_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_MUL_AND_SUB_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ILM_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DLM_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ICACHE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ICACHE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_LOAD_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_LOAD_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_STORE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_STORE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_WB,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_ICACHE_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_DCACHE_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_UNCACHED_IFETCH_FROM_BUS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_UNCACHED_LOAD_FROM_BUS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_UNCACHED_IFETCH,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_UNCACHED_LOAD,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_ITLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_ITLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_DTLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_ITLB_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_PIPE_STALL_CYCLE_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_TAKE_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_TARGET_RET_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES2X_REPLY_LAS_SAS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{ /* sentinel */ }
};

const struct raw_event_counter andes45_raw_evt_cnters[] = {
	{
		.select = ANDES_CYCLES,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INSTRET,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_LOAD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_STORE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ATOMIC_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_SYS_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_COMPUTE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_TAKEN_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_JAL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_JALR_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_RET_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CONTROL_TRANS_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_EX9_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_MUL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_DIV_REMAINDER_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_LOAD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_STORE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_ADD_SUB_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_MUL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_FUSED_MULADD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_DIV_SQUARE_ROOT_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_OTHER_FLOAT_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_MUL_AND_SUB_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_RETIRED_OP,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ILM_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DLM_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ICACHE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ICACHE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_LOAD_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_LOAD_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_STORE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_STORE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_WB,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_ICACHE_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_DCACHE_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_UNCACHED_IFETCH_FROM_BUS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_UNCACHED_LOAD_FROM_BUS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_UNCACHED_IFETCH,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_UNCACHED_LOAD,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_ITLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_ITLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_DTLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_ITLB_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_PIPE_STALL_CYCLE_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_HW_PREFETCH_BUS_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_FOR_OPERAND,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_TAKE_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_TARGET_RET_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{ /* sentinel */ }
};

const struct raw_event_counter andes65_raw_evt_cnters[] = {
	{
		.select = ANDES_CYCLES,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INSTRET,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_LOAD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_STORE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ATOMIC_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_SYS_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_COMPUTE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_TAKEN_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_JAL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_JALR_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_RET_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CONTROL_TRANS_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_EX9_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_MUL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_INT_DIV_REMAINDER_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_LOAD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_STORE_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_ADD_SUB_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_MUL_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_FUSED_MULADD_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_FLOAT_DIV_SQUARE_ROOT_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_OTHER_FLOAT_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_RETIRED_OP,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ICACHE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_ICACHE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_LOAD_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_LOAD_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_STORE_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_STORE_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_DCACHE_WB,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_ICACHE_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_DCACHE_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_UNCACHED_IFETCH_FROM_BUS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_UNCACHED_LOAD_FROM_BUS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_UNCACHED_IFETCH,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_UNCACHED_LOAD,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_ITLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_ITLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_DTLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MAIN_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_CYCLE_WAIT_ITLB_FILL,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_PIPE_STALL_CYCLE_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_HW_PREFETCH_BUS_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_L1_ITLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_L1_ITLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_L1_DTLB_ACCESS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_L1_DTLB_MISS,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_TAKE_CONDITION_BR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES_MISPREDICT_TARGET_RET_INST,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{
		.select = ANDES65_REPLY_LOAD_ORDER_ECC_ERR,
		.select_mask = ANDES_RAW_EVENT_MASK,
		.ctr_map = ANDES_MHPM_MAP
	},
	{ /* sentinel */ }
};

int ae350_fdt_add_pmu(void *fdt, int node, unsigned long cpu)
{
	struct event_select *selects =
		(struct event_select *)andes_hw_evt_selects;
	struct event_counter *counters =
		(struct event_counter *)andes_hw_evt_cnters;
	struct raw_event_counter *rcounters;

	if (cpu == 65)
		rcounters = (struct raw_event_counter *)andes65_raw_evt_cnters;
	else if (cpu == 45)
		rcounters = (struct raw_event_counter *)andes45_raw_evt_cnters;
	else
		rcounters = (struct raw_event_counter *)andes2x_raw_evt_cnters;

	return fdt_add_pmu(fdt, node, selects, counters, rcounters);
}

void show_hpm_data(void *fdt, int node, const char *name, int row)
{
#if ANDES_SWDTB_MERGER_CHECK_HPM
	const u32 *offset;
	u32 len;

	offset = fdt_getprop(fdt, node, name, &len);
	printf("%s%s%s:\n", KYEL, name, KNRM);
	for (int idx = 0; idx < len / 4; idx++) {
		printf("%08x", fdt32_to_cpu(*(offset + idx)));
		if ((idx % row) == (row - 1))
			printf("\n");
		else
			printf(" ");
	}
#else
	printf("Andes PMU: %s%s%s\n", KYEL, name, KNRM);
#endif
}

int fdt_add_pmu(void *fdt, int node,
		struct event_select *selects,
		struct event_counter *counters,
		struct raw_event_counter *rcounters)
{
	int i, ret;
	/* An entry of "riscv,event-to-mhpmevent" */
	fdt32_t evt_to_mhpmevent[3];
	/* An entry of "riscv,event-to-mhpmcounters" */
	fdt32_t evt_to_mhpmcounters[3];
	/* An entry of "riscv,raw-event-to-mhpmcounters" */
	fdt32_t raw_evt_to_mhpmcounters[5];

	const char *mhpmevent = "riscv,event-to-mhpmevent";
	const char *mhpmcounters = "riscv,event-to-mhpmcounters";
	const char *raw_event_to_mhpm = "riscv,raw-event-to-mhpmcounters";

	/* The compatible string must be "riscv,pmu" */
	ret = fdt_setprop_string(fdt, node, "compatible", "riscv,pmu");
	if (ret)
		return ret;

	/*
	 * If some of properties have been provided, do nothing,
	 * we assume it's a valid pmu node.
	 * see: https://github.com/riscv-software-src/opensbi/blob/master/docs/pmu_support.md#sbi-pmu-device-tree-bindings
	 */
	if (fdt_getprop(fdt, node, mhpmevent, NULL) ||
	    fdt_getprop(fdt, node, mhpmcounters, NULL) ||
	    fdt_getprop(fdt, node, raw_event_to_mhpm, NULL)) {
		/* HPM event is existed! */
		return RETURN_DONE;
	}

	/*
	 * If "riscv,event-to-mhpmevent" is present,
	 * "riscv,event-to-mhpmcounters" must be provided as well.
	 */
	if (selects && !counters)
		return -EINVAL;

	/* Add riscv,event-to-mhpmevent */
	for (i = 0; selects && selects[i].eidx; i++) {
		evt_to_mhpmevent[0] = cpu_to_fdt32(selects[i].eidx);
		evt_to_mhpmevent[1] = cpu_to_fdt32(selects[i].select >> 32);
		evt_to_mhpmevent[2] = cpu_to_fdt32(selects[i].select & ~0UL);

		ret = fdt_appendprop(fdt, node, mhpmevent,
				     evt_to_mhpmevent,
				     sizeof(struct event_select));
		if (ret) {
			printf("Error on set %s: %d\n", mhpmevent, ret);
			return ret;
		}
	}

	/* Add riscv,event-to-mhpmcounters */
	for (i = 0; counters && counters[i].eidx_start; i++) {
		evt_to_mhpmcounters[0] = cpu_to_fdt32(counters[i].eidx_start);
		evt_to_mhpmcounters[1] = cpu_to_fdt32(counters[i].eidx_end);
		evt_to_mhpmcounters[2] = cpu_to_fdt32(counters[i].ctr_map);

		ret = fdt_appendprop(fdt, node, mhpmcounters,
				     evt_to_mhpmcounters,
				     sizeof(struct event_counter));
		if (ret) {
			printf("Error on set %s: %d\n", mhpmcounters, ret);
			return ret;
		}
	}

	/* Add riscv,raw-event-to-mhpmcounters */
	for (i = 0; rcounters && rcounters[i].select; i++) {
		raw_evt_to_mhpmcounters[0] =
			cpu_to_fdt32(rcounters[i].select >> 32);
		raw_evt_to_mhpmcounters[1] =
			cpu_to_fdt32(rcounters[i].select & ~0UL);
		raw_evt_to_mhpmcounters[2] =
			cpu_to_fdt32(rcounters[i].select_mask >> 32);
		raw_evt_to_mhpmcounters[3] =
			cpu_to_fdt32(rcounters[i].select_mask & ~0UL);
		raw_evt_to_mhpmcounters[4] =
			cpu_to_fdt32(rcounters[i].ctr_map);

		ret = fdt_appendprop(fdt, node, raw_event_to_mhpm,
				     raw_evt_to_mhpmcounters,
				     sizeof(struct raw_event_counter));
		if (ret) {
			printf("Error on set %s: %d\n", raw_event_to_mhpm, ret);
			return ret;
		}
	}

	show_hpm_data(fdt, node, mhpmevent,
		      sizeof(struct event_select) / sizeof(uint32_t));
	show_hpm_data(fdt, node, mhpmcounters,
		      sizeof(struct event_counter) / sizeof(uint32_t));
	show_hpm_data(fdt, node, raw_event_to_mhpm,
		      sizeof(struct raw_event_counter) / sizeof(uint32_t));

	return RETURN_DONE;
}
