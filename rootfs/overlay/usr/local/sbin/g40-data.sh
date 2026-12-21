#!/bin/sh
# G40 modem data service (QMAP over BAM-DMUX + rmnet0).
# Runs g40-data --daemon (DPM OpenPort -> WDA raw-ip/qmap -> bind_mux_data_port
# -> bind_subscription(1) -> StartNetwork(apn) -> rmnet0 config -> keep alive).
# Exits (non-zero) when the call drops; systemd restarts the unit.
set -u

APN="${G40_APN:-cmnet}"
BIN="${G40_DATA_BIN:-/usr/local/sbin/g40-data}"

# 1. modem must be online (a previous stop / CFUN=0 leaves it "shutting-down")
for i in $(seq 1 30); do
	MODE=$(qmicli -d qrtr://0 -p --dms-get-operating-mode 2>/dev/null | sed -n "s/.*Mode: '\([^']*\)'.*/\1/p" | head -1)
	case "$MODE" in
	online) break ;;
	shutting-down|persistent-low-power|low-power)
		qmicli -d qrtr://0 -p --dms-set-operating-mode=online >/dev/null 2>&1 || true ;;
	esac
	sleep 1
done

# 2. SIM must be "ready"; at boot UIM often stops at "detected" and needs the
#    primary-GW provisioning session activated (same fix as qmi_auto_activate.sh)
for i in $(seq 1 30); do
	CS=$(qmicli -d qrtr://0 -p --uim-get-card-status 2>/dev/null || true)
	case "$CS" in
	*"Application state: 'ready'"*) break ;;
	esac
	if [ -x /usr/local/sbin/qmi_auto_activate.sh ]; then
		/usr/local/sbin/qmi_auto_activate.sh --once >/dev/null 2>&1 || true
	fi
	sleep 2
done

# 3. wait for network registration + PS attach
for i in $(seq 1 90); do
	OUT=$(qmicli -d qrtr://0 -p --nas-get-serving-system 2>/dev/null || true)
	case "$OUT" in
	*"Registration state: 'registered'"*) break ;;
	esac
	sleep 2
done

exec "$BIN" --daemon --bind-sub 1 --qmap --no-profile --apn "$APN" --no-auto
