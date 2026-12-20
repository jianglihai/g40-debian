#!/bin/sh
# Boot the modem DSP (Hexagon MSS) through the remoteproc sysfs interface.
# The mainline qcom_q6v5_mss driver registers the remoteproc with
# auto_boot=false, so userspace has to write "start" to its state file.
for i in $(seq 1 30); do
	for st in /sys/class/remoteproc/remoteproc*/state; do
		[ -f "$st" ] || continue
		cur=$(cat "$st" 2>/dev/null)
		if [ "$cur" != "running" ]; then
			echo start > "$st" 2>/dev/null || true
		fi
		echo "g40-modem-start: $st -> $(cat "$st" 2>/dev/null)"
		exit 0
	done
	sleep 1
done
echo "g40-modem-start: no remoteproc device found" >&2
exit 1
