// SPDX-License-Identifier: BSD-3-Clause
/*
 * lk2nd 诊断：把 LK 控制台输出环形写入原厂 ramoops 的 console 区。
 * 原厂 DT: reserved-memory/ramoops@91400000 但 reg=0x91000000,0x400000 (内核 dmesg 证实)
 *   布局(各1MiB): dump(record) | console | ftrace | pmsg
 *   console 区(0x91000000+0x100000=0x91100000)头部 = persistent_ram_buffer:
 *     { sig='DBGC'(0x43474244), start(最旧字节下标), size(有效字节数), data[] }
 * Android 内核 pstore 在下次启动时会从这里读出 console-ramoops-0，
 * 因此 lk2nd 挂死/复位后可在安卓侧 /sys/fs/pstore 读到 lk2nd 日志。
 */
#include <debug.h>

#define LK2ND_PCONSOLE_BASE   0x91000000UL
#define LK2ND_PCONSOLE_OFF    0x100000UL   /* dump 区之后 = console 区 */
#define LK2ND_PCONSOLE_SIZE   0x100000UL   /* console-size */
#define LK2ND_PCONSOLE_SIG    0x43474244U  /* 'DBGC' */

struct pram_buf {
	unsigned int sig;
	unsigned int start;
	unsigned int size;
};

static int lk2nd_pconsole_inited;

void lk2nd_pconsole_putc(char c)
{
	struct pram_buf *b = (struct pram_buf *)(LK2ND_PCONSOLE_BASE + LK2ND_PCONSOLE_OFF);
	unsigned char *data = (unsigned char *)(b + 1);
	unsigned int datasz = LK2ND_PCONSOLE_SIZE - sizeof(struct pram_buf);
	unsigned int pos;

	if (!lk2nd_pconsole_inited) {
		lk2nd_pconsole_inited = 1;
		if (b->sig != LK2ND_PCONSOLE_SIG) {
			b->sig = LK2ND_PCONSOLE_SIG;
			b->start = 0;
			b->size = 0;
		}
		if (b->size > datasz) {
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
