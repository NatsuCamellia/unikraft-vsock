gcc -O2 loader.c -o loader -lbpf
gcc -O2 m_loader.c -o m_loader -lbpf
clang -O2 -g -target bpf -I/usr/include/aarch64-linux-gnu -c my_sockmap.bpf.c -o my_sockmap.bpf.o

