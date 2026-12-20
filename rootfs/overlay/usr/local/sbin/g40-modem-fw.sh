#!/bin/sh
# Copy the stock modem firmware (mba.mbn, modem.mdt, modem.bNN + the modem_pr
# mcfg config tree) from the modem partition (mmcblk0p1, vfat, "image/")
# into /lib/firmware so the mainline qcom_q6v5_mss driver can load it with
# the default names and tqftpserv can serve modem_pr configs to the modem.
set -u
DEV=/dev/mmcblk0p1
MNT=/run/g40-modem-fw
OUT=/lib/firmware

mkdir -p "$OUT" "$MNT"

# already copied on a previous boot?
if [ -f "$OUT/modem.mdt" ] && [ -f "$OUT/mba.mbn" ] && [ -f "$OUT/modem.b00" ] \
   && [ -d "$OUT/modem_pr/mcfg/configs" ]; then
	exit 0
fi

mount -t vfat -o ro "$DEV" "$MNT" 2>/dev/null || {
	echo "g40-modem-fw: cannot mount $DEV" >&2
	exit 1
}

n=0
SRC=""
for d in "$MNT/image" "$MNT/IMAGE"; do
	[ -d "$d" ] || continue
	SRC="$d"
	for f in "$d"/*; do
		[ -f "$f" ] || continue
		base=$(basename "$f" | tr 'A-Z' 'a-z')
		case "$base" in
			mba.mbn|modem.mdt|modem.b[0-9][0-9])
				cp -f "$f" "$OUT/$base" && n=$((n + 1))
				;;
		esac
	done
	[ "$n" -gt 0 ] && break
done

# modem_pr (mcfg configs) is fetched by the modem through tqftpserv
if [ -n "$SRC" ] && [ -d "$SRC/modem_pr" ]; then
	mkdir -p "$OUT/modem_pr"
	cp -rf "$SRC/modem_pr/." "$OUT/modem_pr/" 2>/dev/null || true
	# vfat exposes a duplicate 8.3 alias for oem_hw_m.txt that cp drops;
	# copy it explicitly if missing.
	if [ ! -f "$OUT/modem_pr/mcfg/configs/mcfg_hw/oem_hw_m.txt" ] && \
	   [ -f "$SRC/modem_pr/mcfg/configs/mcfg_hw/oem_hw_m.txt" ]; then
		cat "$SRC/modem_pr/mcfg/configs/mcfg_hw/oem_hw_m.txt" \
			> "$OUT/modem_pr/mcfg/configs/mcfg_hw/oem_hw_m.txt"
	fi
	n=$((n + 1))
fi

sync
umount "$MNT" 2>/dev/null || true
rmdir "$MNT" 2>/dev/null || true
echo "g40-modem-fw: copied $n files from $DEV to $OUT"
[ "$n" -gt 0 ]
