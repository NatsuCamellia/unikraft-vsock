set -x

KERNEL=./build/app-iperf3_qemu-arm64
SMP=1
MEM=8192
# Server, IPv4
ARGS="-s -4"

/tmp2/vsock-net/qemu/build/qemu-system-aarch64 \
	-M virt \
	-cpu max \
	-smp $SMP \
	-m $MEM \
	-enable-kvm \
	-kernel $KERNEL \
	-append "-- ${ARGS}" \
	-nographic \
	-device vhost-vsock-device,bus=virtio-mmio-bus.0,guest-cid=3

