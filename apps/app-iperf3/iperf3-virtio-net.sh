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
	-netdev user,id=net0,hostfwd=tcp::5201-:5201

