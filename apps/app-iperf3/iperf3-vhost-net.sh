set -x

KERNEL=./build/app-iperf3_qemu-arm64
SMP=1
MEM=8192
# Server, IPv4
ARGS="-s -4"

qemu-system-aarch64 \
	-M virt \
	-cpu max \
	-smp $SMP \
	-m $MEM \
	-enable-kvm \
	-kernel $KERNEL \
	-append "-- ${ARGS}" \
	-nographic \
	-device virtio-net-pci,netdev=net0 \
	-netdev tap,ifname=tap0,br=br0,id=net0,script=no,downscript=no,vhost=on

