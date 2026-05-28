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
	-device vhost-vsock-device,bus=virtio-mmio-bus.0,guest-cid=3

