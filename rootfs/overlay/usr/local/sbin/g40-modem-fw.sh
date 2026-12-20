#!/bin/sh
# Copy the stock modem firmware (mba.mbn, modem.mdt, modem.bNN) from the
# modem partition (mmcblk0p1, vfat, "image/" directory) into /lib/firmware so
# the mainline qcom_q6v5_mss driver can load it with the default names.
set -u
DEV=/dev/mmcblk0p1
MNT=/run/g40-modem-fw
OUT=/lib/firmware

mkdir -p "$OUT" "$MNT"

# already copied on a previous boot?
if [ -f "$OUT/modem.mdt" ] && [ -f "$OUT/mba.mbn" ] && [ -f "$OUT/modem.b00" ]; then
	exit 0
fi

mount -t vfat -o ro "$DEV" "$MNT" 2>/dev/null || {
	echo "g40-modem-fw: cannot mount $DEV" >&2
	exit 1
}

n=0
for d in "$MNT/image" "$MNT/IMAGE"; do
	[ -d "$d" ] || continue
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

sync
umount "$MNT" 2>/dev/null || true
rmdir "$MNT" 2>/dev/null || true
echo "g40-modem-fw: copied $n files from $DEV to $OUT"
[ "$n" -gt 0 ]
