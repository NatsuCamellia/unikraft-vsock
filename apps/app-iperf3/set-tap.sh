#!/bin/sh
ip tuntap add dev tap0 mode tap
ip link set dev tap0 up
ip addr add 172.44.0.1/24 dev tap0
dnsmasq -d -i tap0 --bind-dynamic --dhcp-range=172.44.0.2,172.44.0.2,255.255.255.0,12h &

