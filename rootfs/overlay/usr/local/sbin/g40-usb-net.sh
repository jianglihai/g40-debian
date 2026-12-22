#!/bin/sh
# Share the G40 uplink (wlan0 from NetworkManager or wwan0 from the modem)
# with the USB RNDIS host at 192.168.42.0/24:
#   - NAT: masquerade everything from the RNDIS subnet that does not leave
#     through rndis0 itself (so it follows whichever uplink is up)
#   - forwarding is enabled by 10-usb0.network (IPForward=ipv4)
#   - DNS: dnsmasq listens on 192.168.42.1 and forwards to /etc/resolv.conf
#     (written by NetworkManager); systemd-networkd's DHCP server hands out
#     DNS=192.168.42.1.
set -u

RNDIS_NET=192.168.42.0/24


up() {
	sysctl -w net.ipv4.ip_forward=1 >/dev/null 2>&1 || true

	if command -v nft >/dev/null 2>&1; then
		# always rebuild the table so restarts do not stack duplicate rules
		nft delete table ip g40nat 2>/dev/null || true
		nft add table ip g40nat || return 1
		nft 'add chain ip g40nat postrouting { type nat hook postrouting priority srcnat; policy accept; }' || return 1
		nft add rule ip g40nat postrouting ip saddr $RNDIS_NET oifname != "rndis0" masquerade || return 1
		nft add rule ip g40nat postrouting counter 2>/dev/null || true
	else
		echo "g40-usb-net: nft not found" >&2
		return 1
	fi

	# Make sure dnsmasq is running (it may have been started before NM
	# connected; dnsmasq follows /etc/resolv.conf through SIGHUP/rescan).
	systemctl start g40-usb-dns.service 2>/dev/null || true
	return 0
}

down() {
	command -v nft >/dev/null 2>&1 && nft delete table ip g40nat 2>/dev/null || true
	return 0
}

case "${1:-up}" in
up) up ;;
down) down ;;
*) echo "usage: $0 up|down" >&2; exit 1 ;;
esac
