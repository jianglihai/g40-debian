// SPDX-License-Identifier: BSD-3-Clause
/*
 * lk2nd 诊断：把 LK 控制台输出环形写入原厂 ramoops 的 console 区（候选多地址）。
 * 内核 dmesg: ramoops attached 0x400000@0x91000000 (record/console/ftrace/pmsg 各 1MiB)
 * 但 console 区具体偏移未定 -> 同时写入 4 个 1MiB 对齐候选区，哪个是内核真正的 console
 * 区，下次启动 pstore 就能读出 lk2nd 文本。
 * 头部格式 (mainline/QC persistent_ram_buffer):
 *   { sig='DBGC'(0x43474244), start(最旧字节下标), size(有效字节数), data[] }
 */
#include <debug.h>
#include <arch/arm/mmu.h>

#define LK2ND_PCONSOLE_SIG    0x43474244U  /* 'DBGC' */
#define LK2ND_PCONSOLE_SIZE   0x100000UL   /* 每个 zone 1MiB */

static const unsigned long lk2nd_pconsole_bases[] = {
	0x91000000UL, 0x91100000UL, 0x91200000UL, 0x91300000UL,
};

struct pram_buf {
	unsigned int sig;
	unsigned int start;
	unsigned int size;
};

static int lk2nd_pconsole_inited;

void lk2nd_pconsole_putc(char c)
{
	unsigned int i;
	unsigned int datasz = LK2ND_PCONSOLE_SIZE - sizeof(struct pram_buf);
	static int lk2nd_pconsole_mapped;

	if (!lk2nd_pconsole_mapped) {
		lk2nd_pconsole_mapped = 1;
		/* msm8952 的平台映射只覆盖 0x80000000 起 90MB；
		 * 把 ramoops 4 个区映射进页表（arm_mmu_init 不清 tt，早填的槽位开 MMU 后仍有效） */
		for (i = 0; i < sizeof(lk2nd_pconsole_bases) / sizeof(lk2nd_pconsole_bases[0]); i++)
			arm_mmu_map_section(lk2nd_pconsole_bases[i], lk2nd_pconsole_bases[i],
					    MMU_MEMORY_TYPE_NORMAL_WRITE_BACK_ALLOCATE | MMU_MEMORY_AP_READ_WRITE);
	}

	for (i = 0; i < sizeof(lk2nd_pconsole_bases) / sizeof(lk2nd_pconsole_bases[0]); i++) {
		struct pram_buf *b = (struct pram_buf *)lk2nd_pconsole_bases[i];
		unsigned char *data = (unsigned char *)(b + 1);
		unsigned int pos;

		if (!lk2nd_pconsole_inited) {
			if (b->sig != LK2ND_PCONSOLE_SIG || b->size > datasz) {
				b->sig = LK2ND_PCONSOLE_SIG;
				b->start = 0;
				b->size = 0;
			}
		}

		pos = (b->start + b->size) % datasz;
		data[pos] = (unsigned char)c;
		if (b->size < datasz)
			b->size++;
		else
			b->start = (b->start + 1) % datasz;
	}
	lk2nd_pconsole_inited = 1;
}
