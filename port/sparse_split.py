#!/usr/bin/env python3
"""Split a raw disk image into Android sparse images (<= max part bytes each)
so that lk2nd fastboot (max-download-size ~511MiB) can flash it in parts.

Each part is a complete sparse image covering the whole partition: blocks
before its slice are CHUNK_TYPE_DONT_CARE (skipped by lk2nd, just advances
total_blocks), blocks in the slice are RAW chunks (only non-zero data is
included; zero runs become DONT_CARE), trailing blocks are DONT_CARE.

Usage:
  sparse_split.py <raw.img> <partition_size_bytes> <out_prefix> [max_part_mb]

Outputs: <out_prefix>.part1.img, .part2.img, ...
Flash in order:
  fastboot flash <partition> out.part1.img
  fastboot flash <partition> out.part2.img
  ...
"""
import os
import struct
import sys

BLK = 4096
MAGIC = 0xED26FF3A
CHUNK_RAW = 0xCAC1
CHUNK_FILL = 0xCAC2
CHUNK_DONT_CARE = 0xCAC3


def chunk_header(ctype, nblocks, total_sz):
    return struct.pack("<HHII", ctype, 0, nblocks, total_sz)


def sparse_header(blk_sz, total_blks, total_chunks):
    return struct.pack("<IHHHHIIII", MAGIC, 1, 0, 28, 12, blk_sz,
                       total_blks, total_chunks, 0)


def main():
    raw_path = sys.argv[1]
    part_size = int(sys.argv[2])
    out_prefix = sys.argv[3]
    max_part = int(sys.argv[4]) if len(sys.argv) > 4 else 400
    max_bytes = max_part * 1024 * 1024

    total_blocks = part_size // BLK
    data = open(raw_path, "rb").read()
    data_blocks = (len(data) + BLK - 1) // BLK
    if data_blocks > total_blocks:
        raise SystemExit("image larger than partition: %d > %d blocks" %
                         (data_blocks, total_blocks))

    # Pad data to block size
    if len(data) % BLK:
        data += b"\x00" * (BLK - len(data) % BLK)

    # Build run list of (kind, start_block, nblocks) for the image content.
    #
    # IMPORTANT: zero blocks MUST be written back as CHUNK_TYPE_FILL(0), NOT
    # CHUNK_TYPE_DONT_CARE.  lk2nd's fastboot sparse handler only advances
    # total_blocks for DONT_CARE and does not touch the eMMC.  When the image
    # shrinks (resize2fs -M) or a block group's bitmap becomes all-zero, the
    # stale bytes from the previously flashed rootfs (old directory blocks,
    # old bitmaps, old journal) remain in place; the kernel then reads a block
    # bitmap that disagrees with its group descriptor, aborts the journal and
    # remounts the root filesystem read-only.  FILL(0) actually erases the
    # region so the new, sparse filesystem is consistent on disk.
    runs = []
    i = 0
    while i < data_blocks:
        blk = data[i * BLK:(i + 1) * BLK]
        if blk == b"\x00" * BLK:
            j = i + 1
            while j < data_blocks and data[j * BLK:(j + 1) * BLK] == b"\x00" * BLK:
                j += 1
            runs.append((CHUNK_FILL, i, j - i))
            i = j
        else:
            j = i + 1
            while j < data_blocks and data[j * BLK:(j + 1) * BLK] != b"\x00" * BLK:
                j += 1
            runs.append((CHUNK_RAW, i, j - i))
            i = j

    parts = []
    idx = 0
    while idx < len(runs):
        # Collect runs for this part until RAW payload exceeds budget.
        part_runs = []
        payload = 0
        while idx < len(runs):
            kind, start, n = runs[idx]
            size = n * BLK if kind == CHUNK_RAW else 0
            if part_runs and payload + size > max_bytes:
                break
            part_runs.append((kind, start, n))
            payload += size
            idx += 1
        parts.append(part_runs)

    for pno, part_runs in enumerate(parts, 1):
        chunks = []
        pos = 0
        for kind, start, n in part_runs:
            if start > pos:
                chunks.append((CHUNK_DONT_CARE, start - pos, None))
            if kind == CHUNK_RAW:
                chunks.append((CHUNK_RAW, n, data[start * BLK:(start + n) * BLK]))
            elif kind == CHUNK_FILL:
                chunks.append((CHUNK_FILL, n, None))
            else:
                chunks.append((CHUNK_DONT_CARE, n, None))
            pos = start + n
        if pos < total_blocks:
            chunks.append((CHUNK_DONT_CARE, total_blocks - pos, None))

        out = bytearray()
        out += sparse_header(BLK, total_blocks, len(chunks))
        for kind, n, payload in chunks:
            if kind == CHUNK_RAW:
                out += chunk_header(CHUNK_RAW, n, 12 + len(payload))
                out += payload
            elif kind == CHUNK_FILL:
                out += chunk_header(CHUNK_FILL, n, 12 + 4)
                out += struct.pack("<I", 0)
            else:
                out += chunk_header(CHUNK_DONT_CARE, n, 12)
        path = "%s.part%d.img" % (out_prefix, pno)
        with open(path, "wb") as f:
            f.write(out)
        print("%s: %d bytes (%d chunks, %d blocks)" %
              (path, len(out), len(chunks), total_blocks))


if __name__ == "__main__":
    main()
