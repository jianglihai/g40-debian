#!/bin/sh
# GlocalMe G40 USB gadget: config 1 = RNDIS (Windows), config 2 = ECM (Linux)
# Bound to the chipidea UDC on the QM215 USB HS controller.
set -eu

G=/sys/kernel/config/usb_gadget/g40
UDC_DIR=/sys/class/udc

start() {
	if [ -d "$G" ]; then
		return 0
	fi
	if ! mountpoint -q /sys/kernel/config 2>/dev/null; then
		mount -t configfs none /sys/kernel/config
	fi

	mkdir -p "$G"
	echo 0x1d6b > "$G/idVendor"
	echo 0x0104 > "$G/idProduct"
	echo 0x0100 > "$G/bcdDevice"
	echo 0x0200 > "$G/bcdUSB"

	mkdir -p "$G/strings/0x409"
	echo "G40DEBIAN0001" > "$G/strings/0x409/serialnumber"
	echo "GlocalMe" > "$G/strings/0x409/manufacturer"
	echo "G40 Debian" > "$G/strings/0x409/product"

	mkdir -p "$G/configs/c.1/strings/0x409"
	echo "RNDIS" > "$G/configs/c.1/strings/0x409/configuration"
	mkdir -p "$G/configs/c.2/strings/0x409"
	echo "ECM" > "$G/configs/c.2/strings/0x409/configuration"

	mkdir -p "$G/functions/rndis.usb0"
	mkdir -p "$G/functions/ecm.usb0"

	# Microsoft OS descriptors so Windows binds the RNDIS driver automatically
	echo 1 > "$G/os_desc/use"
	echo 0xcd > "$G/os_desc/b_vendor_code"
	echo "MSFT100" > "$G/os_desc/qw_sign"
	echo "RNDIS" > "$G/functions/rndis.usb0/os_desc/interface.rndis/compatible_id"
	echo "5162001" > "$G/functions/rndis.usb0/os_desc/interface.rndis/sub_compatible_id"
	ln -sfn "$G/configs/c.1" "$G/os_desc/c.1"

	ln -sfn "$G/functions/rndis.usb0" "$G/configs/c.1/rndis.usb0"
	ln -sfn "$G/functions/ecm.usb0" "$G/configs/c.2/ecm.usb0"

	udc="$(ls "$UDC_DIR" 2>/dev/null | head -n 1)"
	if [ -n "$udc" ]; then
		echo "$udc" > "$G/UDC"
	fi
}

stop() {
	if [ ! -d "$G" ]; then
		return 0
	fi
	echo "" > "$G/UDC" 2>/dev/null || true
	rm -f "$G/configs/c.1/rndis.usb0" "$G/configs/c.2/ecm.usb0" "$G/os_desc/c.1"
	rmdir "$G/functions/rndis.usb0/os_desc/interface.rndis" 2>/dev/null || true
	rmdir "$G/functions/rndis.usb0/os_desc" 2>/dev/null || true
	rmdir "$G/functions/rndis.usb0" "$G/functions/ecm.usb0" 2>/dev/null || true
	rmdir "$G/configs/c.1/strings/0x409" "$G/configs/c.2/strings/0x409" 2>/dev/null || true
	rmdir "$G/configs/c.1" "$G/configs/c.2" 2>/dev/null || true
	rmdir "$G/strings/0x409" 2>/dev/null || true
	rmdir "$G" 2>/dev/null || true
}

case "${1:-start}" in
	start) start ;;
	stop) stop ;;
	*) echo "usage: $0 start|stop" >&2; exit 1 ;;
esac
