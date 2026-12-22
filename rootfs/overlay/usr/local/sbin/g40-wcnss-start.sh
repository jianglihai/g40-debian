#!/bin/sh
# Start the WCNSS (Pronto WiFi) remoteproc.
#
# The G40 IRIS chip must be clocked in the 48 MHz XO mode (PMU XO_MODE_48);
# the mainline qcom_wcnss_iris "qcom,wcn3620" compatible programs 19.2 MHz,
# which makes the firmware cold-boot calibration hang and the dog watchdog
# reset the DSP every ~62 s.  Set the force_xo48 module parameter until DTS
# switches to the "qcom,wcn3660b" compatible.
#
# The mainline qcom_wcnss_pil driver has auto_boot=false, so userspace has to
# write "start" to its remoteproc state file.
set -u

P=/sys/module/qcom_wcnss_pil/parameters/force_xo48
[ -w "$P" ] && echo 1 > "$P" 2>/dev/null

for i in $(seq 1 30); do
	for st in /sys/class/remoteproc/remoteproc*/state; do
		[ -f "$st" ] || continue
		d=$(dirname "$st")
		# find the remoteproc belonging to wcnss (a204000.remoteproc)
		case "$(readlink -f "$d")" in
		*a204000.remoteproc*) ;;
		*) continue ;;
		esac
		cur=$(cat "$st" 2>/dev/null)
		if [ "$cur" != "running" ]; then
			echo start > "$st" 2>/dev/null || true
		fi
		echo "g40-wcnss-start: $st -> $(cat "$st" 2>/dev/null)"
		exit 0
	done
	sleep 1
done
echo "g40-wcnss-start: no wcnss remoteproc device found" >&2
exit 1
