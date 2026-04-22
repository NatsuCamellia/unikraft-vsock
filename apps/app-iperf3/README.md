# iperf3 for Unikraft

This project ports **iperf3 3.19.1** to Unikraft.

## Usage

Configure and build:

```bash
cd app-iperf3/

# This will create a minimal root filesystem
# that contains the necessary /tmp folder
# required by iperf3
chmod +x ./create_rootfs.sh
./create_rootfs.sh

UK_DEFCONFIG=<(cat ./_defconfig | sed 's:<<PWD>>:'`pwd`':') make -B defconfig

make -j`nproc`
```

Run (on ARM CCA platform):

```bash
./realm-iperf3.sh
```
