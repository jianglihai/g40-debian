#!/bin/sh
# Copy the stock firmware from the Android partitions into /lib/firmware:
#  - modem  (mmcblk0p1, vfat, "image/"): mba.mbn, modem.mdt, modem.bNN,
#           modem_pr/ (mcfg configs fetched by the modem through tqftpserv)
#           and wcnss.mdt/wcnss.bNN (WCN3620 WiFi firmware)
#  - vendor (mmcblk0p34, ext4): wlan/prima/WCNSS_qcom_wlan_nv.bin (per-device
#           WiFi calibration), WCNSS_wlan_dictionary.dat and
#           etc/wifi/WCNSS_qcom_cfg.ini
# The mainline qcom_q6v5_mss and qcom_wcnss_pil drivers load the files with
# their default names from /lib/firmware.
set -u
DEV=/dev/mmcblk0p1
VENDEV=/dev/mmcblk0p34
MNT=/run/g40-modem-fw
VMNT=/run/g40-vendor-fw
OUT=/lib/firmware

mkdir -p "$OUT" "$MNT" "$VMNT"

need=0
[ -f "$OUT/modem.mdt" ] && [ -f "$OUT/mba.mbn" ] && [ -f "$OUT/modem.b00" ] \
   && [ -d "$OUT/modem_pr/mcfg/configs" ] || need=1
[ -f "$OUT/wcnss.mdt" ] && [ -f "$OUT/wcnss.b00" ] \
   && [ -f "$OUT/wlan/prima/WCNSS_qcom_wlan_nv.bin" ] || need=1
if [ "$need" -eq 0 ]; then
	exit 0
fi

n=0
SRC=""

if [ ! -f "$OUT/modem.mdt" ] || [ ! -f "$OUT/wcnss.mdt" ] || \
   [ ! -d "$OUT/modem_pr/mcfg/configs" ]; then
	mount -t vfat -o ro "$DEV" "$MNT" 2>/dev/null || {
		echo "g40-modem-fw: cannot mount $DEV" >&2
		exit 1
	}
	for d in "$MNT/image" "$MNT/IMAGE"; do
		[ -d "$d" ] || continue
		SRC="$d"
		for f in "$d"/*; do
			[ -f "$f" ] || continue
			base=$(basename "$f" | tr 'A-Z' 'a-z')
			case "$base" in
				mba.mbn|modem.mdt|modem.b[0-9][0-9]|wcnss.mdt|wcnss.b[0-9][0-9])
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
fi

# WiFi calibration data lives on the vendor partition (ext4)
if [ ! -f "$OUT/wlan/prima/WCNSS_qcom_wlan_nv.bin" ]; then
	mount -t ext4 -o ro "$VENDEV" "$VMNT" 2>/dev/null || \
		mount -t ext4 -o ro -o ro,noload "$VENDEV" "$VMNT" 2>/dev/null || true
	if [ -f "$VMNT/firmware/wlan/prima/WCNSS_qcom_wlan_nv.bin" ]; then
		mkdir -p "$OUT/wlan/prima"
		cp -f "$VMNT/firmware/wlan/prima/WCNSS_qcom_wlan_nv.bin" "$OUT/wlan/prima/" \
			&& n=$((n + 1))
		[ -f "$VMNT/firmware/wlan/prima/WCNSS_wlan_dictionary.dat" ] && \
			cp -f "$VMNT/firmware/wlan/prima/WCNSS_wlan_dictionary.dat" "$OUT/wlan/prima/" \
			&& n=$((n + 1))
		[ -f "$VMNT/etc/wifi/WCNSS_qcom_cfg.ini" ] && \
			cp -f "$VMNT/etc/wifi/WCNSS_qcom_cfg.ini" "$OUT/wlan/prima/" \
			&& n=$((n + 1))
		sync
		umount "$VMNT" 2>/dev/null || true
		rmdir "$VMNT" 2>/dev/null || true
	else
		umount "$VMNT" 2>/dev/null || true
		rmdir "$VMNT" 2>/dev/null || true
		echo "g40-modem-fw: WARN no WiFi NV on $VENDEV" >&2
	fi
fi

echo "g40-modem-fw: copied $n files to $OUT"
[ "$n" -gt 0 ]
