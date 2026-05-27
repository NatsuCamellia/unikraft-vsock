we have two kind of loader, 
- one is bpf, it uses bpf to fast transmit packet data, but the the performace of the receiver is much worse than the sender, which causes lot of packets loss.
- the other is the splice, it uses the `splice()` syscall and follow the original function call path of the packets(also in the kernel space instead of the user space), so the performance is ok but not the best.

use `./compile_loader_sockmap.sh` to compile loader (you can choose whatever loader to use) and the sockmap(u don't need this if you choose splice_loader.c as your loader).
