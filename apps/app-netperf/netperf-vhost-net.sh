set -x

KERNEL=./build/app-netperf_qemu-arm64
SMP=1
MEM=8192
# Server, IPv4
ARGS="-D -f -4"

/home/cqwang/.local/bin/qemu-system-aarch64 \
	-M virt,gic-version=3 \
	-cpu max \
	-enable-kvm \
	-smp $SMP \
	-m $MEM \
	-kernel $KERNEL \
	-append "-- ${ARGS}" \
	-nographic \
	-device virtio-net-pci,netdev=net0 \
	-netdev tap,ifname=tap0,br=br0,id=net0,script=no,downscript=no,vhost=on

