set -x

KERNEL=./build/app-iperf3_qemu-arm64

qemu-system-aarch64 \
	-M virt,gic-version=3 \
	-cpu host \
	-enable-kvm \
	-smp 2 \
	-m 512M \
	-M confidential-guest-support=rme0 \
	-object rme-guest,id=rme0,measurement-algorithm=sha512 \
	-nodefaults \
	-chardev stdio,mux=on,id=hvc0,signal=off \
	-serial chardev:hvc0 \
	-kernel $KERNEL \
	-append '-s' \
	-device virtio-net-pci,netdev=net0,romfile='',disable-modern=on,disable-legacy=off,iommu_platform=off \
	-netdev user,id=net0,hostfwd=tcp::5201-:5201 \
	</dev/hvc1 >/dev/hvc1
