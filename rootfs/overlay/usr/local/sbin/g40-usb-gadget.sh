#!/bin/sh
# GlocalMe G40 USB gadget (chipidea UDC, QM215):
#   single config c.1 = RNDIS + ADB (FunctionFS)
# Windows picks c.1 (only config); Linux also selects c.1 and binds rndis_host
# to the RNDIS interface plus adb to the FunctionFS interface.
# A single config keeps ffs.adb bound exactly once: adbd's monitor errors on
# a second FUNCTIONFS_BIND event, so the same ffs function must not be linked
# into two configs (both are bound on UDC write).
# ADB is FunctionFS (functions/ffs.adb); adbd writes its descriptors to
# /dev/usb-ffs/adb/ep0, so the UDC must only be bound after ffs.adb is ready.
#
# Subcommands:
#   setup     create gadget + functions + FunctionFS mount (UDC not bound yet)
#   activate  wait for ffs.adb ready==1, then bind the UDC
#   watch     re-bind the UDC after a host disconnect unbound it (daemon loop)
#   start     setup + activate (compat)
#   stop      unbind UDC, unlink functions, unmount FunctionFS, remove gadget
set -eu

G=/sys/kernel/config/usb_gadget/g40
UDC_DIR=/sys/class/udc
FFS_DIR=/dev/usb-ffs/adb

mount_configfs() {
	if ! grep -q " /sys/kernel/config configfs " /proc/mounts; then
		mount -t configfs none /sys/kernel/config
	fi
}

ffs_mounted() {
	grep -q " $FFS_DIR functionfs " /proc/mounts
}

mount_ffs() {
	mkdir -p "$FFS_DIR"
	if ! ffs_mounted; then
		mount -t functionfs adb "$FFS_DIR"
	fi
}

umount_ffs() {
	if ffs_mounted; then
		umount "$FFS_DIR" 2>/dev/null || true
	fi
	rmdir "$FFS_DIR" 2>/dev/null || true
}

setup() {
	mount_configfs
	# idempotent: gadget already built (UDC may already be bound, so the
	# function attributes must not be rewritten -> refcnt != 0 -> EBUSY)
	if [ -L "$G/configs/c.1/rndis.usb0" ]; then
		if [ -L "$G/configs/c.1/ffs.adb" ]; then
			mount_ffs
		fi
		return 0
	fi

	mkdir -p "$G"
	# Google VID/PID: matched by adb's built-in vendor list and udev rules
	echo 0x18d1 > "$G/idVendor"
	echo 0x0100 > "$G/idProduct"
	echo 0x0100 > "$G/bcdDevice"
	echo 0x0200 > "$G/bcdUSB"
	# bDeviceClass = 0 (per-interface): adb libusb skips non-zero device class
	echo 0 > "$G/bDeviceClass"

	mkdir -p "$G/strings/0x409"
	echo "G40-6f62f4c7" > "$G/strings/0x409/serialnumber"
	echo "GlocalMe" > "$G/strings/0x409/manufacturer"
	echo "G40 Debian" > "$G/strings/0x409/product"

	mkdir -p "$G/configs/c.1/strings/0x409"
	echo "RNDIS + ADB" > "$G/configs/c.1/strings/0x409/configuration"

	mkdir -p "$G/functions/rndis.usb0"
	mkdir -p "$G/functions/ffs.adb"

	# stable netdev name + MACs (must be written before linking: refcnt == 0)
	echo "rndis%d" > "$G/functions/rndis.usb0/ifname"
	echo "02:1d:6b:00:00:01" > "$G/functions/rndis.usb0/dev_addr"
	echo "02:1d:6b:00:00:02" > "$G/functions/rndis.usb0/host_addr"

	# Microsoft OS descriptors so Windows binds RNDIS and WinUSB (ADB) itself
	echo 1 > "$G/os_desc/use"
	echo 0xcd > "$G/os_desc/b_vendor_code"
	echo "MSFT100" > "$G/os_desc/qw_sign"
	echo "RNDIS" > "$G/functions/rndis.usb0/os_desc/interface.rndis/compatible_id"
	echo "5162001" > "$G/functions/rndis.usb0/os_desc/interface.rndis/sub_compatible_id"
	ln -sfn "$G/configs/c.1" "$G/os_desc/c.1"

	ln -sfn "$G/functions/rndis.usb0" "$G/configs/c.1/rndis.usb0"
	ln -sfn "$G/functions/ffs.adb" "$G/configs/c.1/ffs.adb"

	mount_ffs
}

# Serialize UDC bind/unbind between the systemd units (adbd ExecStartPost and
# g40-usb-gadget-activate.service can race at boot; without the lock the loser
# would get EBUSY on the UDC write and wrongly take the RNDIS-only fallback).
LOCK=/run/g40-usb-gadget.lock
have_flock=0
command -v flock >/dev/null 2>&1 && have_flock=1

# with_lock CMD... : run CMD with the gadget lock held (flock from util-linux,
# which is Essential on Debian; degrade to no locking if it is absent).
with_lock() {
	if [ "$have_flock" = 1 ]; then
		(
			flock 9
			"$@"
		) 9>"$LOCK"
	else
		"$@"
	fi
}

activate() {
	with_lock activate_locked
}

activate_locked() {
	if [ ! -d "$G" ]; then
		echo "g40-usb-gadget: gadget is not set up" >&2
		return 1
	fi
	udc="$(ls "$UDC_DIR" 2>/dev/null | head -n 1)"
	if [ -z "$udc" ]; then
		echo "g40-usb-gadget: no UDC in $UDC_DIR" >&2
		return 1
	fi
	if [ -n "$(tr -d '\n' < "$G/UDC" 2>/dev/null || true)" ]; then
		return 0
	fi
	i=0
	while [ "$i" -lt 200 ]; do
		if [ -n "$(tr -d '\n' < "$G/UDC" 2>/dev/null || true)" ]; then
			return 0
		fi
		if [ "$(tr -d '\n' < "$G/functions/ffs.adb/ready" 2>/dev/null || true)" = "1" ]; then
			if echo "$udc" > "$G/UDC" 2>/dev/null; then
				return 0
			fi
		fi
		i=$((i + 1))
		sleep 0.05
	done
	# adbd did not publish descriptors (missing/failed): keep the network
	# working by dropping the ffs function and binding RNDIS-only.
	# The config can only be modified while the UDC is unbound (udc_name set
	# makes config_usb_cfg_link/unlink fail with -EINVAL), hence the explicit
	# unbind first (silent when it never got bound).
	echo "g40-usb-gadget: ffs.adb not ready after 10s, binding RNDIS-only" >&2
	echo "" > "$G/UDC" 2>/dev/null || true
	rm -f "$G/configs/c.1/ffs.adb"
	umount_ffs
	rmdir "$G/functions/ffs.adb" 2>/dev/null || true
	echo "$udc" > "$G/UDC" 2>/dev/null || true
	return 0
}

# adbd closes ep0 whenever the host disconnects (or its monitor times out);
# ffs_closed() then calls unregister_gadget_item() and the UDC gets unbound.
# This daemon loop re-binds the UDC as soon as adbd has (re)published its
# descriptors.  It never exits: the gadget can be torn down and rebuilt by an
# adbd restart (ExecStopPost stop / ExecStartPre setup), and the loop simply
# keeps watching (and is harmless when the gadget is absent or RNDIS-only).
# read_file FILE : read the first line of FILE into REPLY (no fork; dash read
# builtin handles files without a trailing newline).  Empty on error.
read_file() {
	REPLY=
	IFS= read -r REPLY < "$1" 2>/dev/null || true
}

watch_tick() {
	# low-fork checks: only touch the UDC when it is unbound.
	[ -d "$G" ] || return 0
	[ -L "$G/configs/c.1/ffs.adb" ] || return 0
	read_file "$G/UDC"
	[ -z "$REPLY" ] || return 0
	read_file "$G/functions/ffs.adb/ready"
	[ "$REPLY" = "1" ] || return 0
	udc="$(ls "$UDC_DIR" 2>/dev/null | head -n 1)"
	if [ -n "$udc" ]; then
		echo "$udc" > "$G/UDC" 2>/dev/null || true
	fi
}

# On FUNCTIONFS_DISABLE/UNBIND (host disconnect, UDC unbind) adbd 34.0.5 wedges:
# StartMonitor() breaks out, StopWorker() then spins forever because
# pthread_kill() on the already-exited joinable worker keeps returning 0, so
# ~UsbFfsConnection blocks in monitor_thread_.join(), ep0 is never closed and
# the ffs function never resets -> ADB stays offline even after the UDC is
# re-bound.  Detect the wedged monitor thread (it sleeps in nanosleep inside
# StopWorker instead of polling) and restart adbd: adbd's ExecStopPost/Pre
# rebuild the gadget and ExecStartPost re-binds the UDC.
adbd_wedged() {
	# find adbd without forking: read /proc/<pid>/comm
	p=
	for d in /proc/[0-9]*; do
		read_file "$d/comm"
		[ "$REPLY" = "adbd" ] || continue
		p="${d#/proc/}"
		break
	done
	[ -n "$p" ] || return 1
	for t in /proc/"$p"/task/*; do
		read_file "$t/comm"
		[ "$REPLY" = "UsbFfs-monitor" ] || continue
		read_file "$t/wchan"
		case "$REPLY" in
			hrtimer*) return 0 ;;
		esac
	done
	return 1
}

watch() {
	wedged=0
	tick=0
	while :; do
		# fast path: only take the lock (subshell + flock) when the UDC looks
		# unbound and adbd has published descriptors, i.e. when watch_tick
		# could actually write to the UDC.
		if [ -L "$G/configs/c.1/ffs.adb" ]; then
			read_file "$G/UDC"
			if [ -z "$REPLY" ]; then
				read_file "$G/functions/ffs.adb/ready"
				if [ "$REPLY" = "1" ]; then
					with_lock watch_tick
				fi
			fi
			# Wedge check every 2 ticks (~2s), 3 hits -> restart after ~6s.
			tick=$((tick + 1))
			if [ $((tick % 2)) -eq 0 ]; then
				if adbd_wedged; then
					wedged=$((wedged + 1))
				else
					wedged=0
				fi
				if [ "$wedged" -ge 3 ]; then
					wedged=0
					echo "g40-usb-gadget: adbd USB monitor stuck after disconnect, restarting adbd" >&2
					systemctl restart adbd 2>/dev/null || true
				fi
			fi
		else
			wedged=0
		fi
		sleep 1
	done
}

stop_locked() {
	if [ ! -d "$G" ]; then
		return 0
	fi
	echo "" > "$G/UDC" 2>/dev/null || true
	rm -f "$G/configs/c.1/ffs.adb" "$G/configs/c.1/rndis.usb0" "$G/os_desc/c.1"
	umount_ffs
	rmdir "$G/functions/rndis.usb0/os_desc/interface.rndis" 2>/dev/null || true
	rmdir "$G/functions/rndis.usb0/os_desc" 2>/dev/null || true
	rmdir "$G/functions/ffs.adb" "$G/functions/rndis.usb0" 2>/dev/null || true
	rmdir "$G/configs/c.1/strings/0x409" 2>/dev/null || true
	rmdir "$G/configs/c.1" 2>/dev/null || true
	rmdir "$G/strings/0x409" 2>/dev/null || true
	rmdir "$G" 2>/dev/null || true
}

stop() {
	with_lock stop_locked
}

case "${1:-start}" in
	start) setup; activate ;;
	setup) setup ;;
	activate) activate ;;
	watch) watch ;;
	stop) stop ;;
	*) echo "usage: $0 setup|activate|watch|start|stop" >&2; exit 1 ;;
esac
