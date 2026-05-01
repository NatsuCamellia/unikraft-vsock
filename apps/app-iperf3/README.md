# iperf3 for Unikraft

This project ports **iperf3 3.19.1** to Unikraft.

## Usage

Configure and build:

```bash
cd app-iperf3/

./defconfig.sh
./create_rootfs.sh
make -j`nproc`
```

Run:

```bash
./iperf3.sh
```
