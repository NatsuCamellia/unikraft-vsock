we have two kind of loader, 
- the other is the splice, it uses the `splice()` syscall and follow the original function call path of the packets(also in the kernel space instead of the user space), so the performance is ok but not the best.

use `./compile_loader_sockmap.sh` to compile loader (you can choose whatever loader to use) and the sockmap(u don't need this if you choose splice_loader.c as your loader).
