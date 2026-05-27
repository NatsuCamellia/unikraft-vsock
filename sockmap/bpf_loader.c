#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <linux/vm_sockets.h>
#include <arpa/inet.h>
#include <bpf/bpf.h>
#include <bpf/libbpf.h>
#include <sys/select.h>
#include <signal.h>
#include <fcntl.h>

#define CHECK_ERR(condition, msg) \
    if (condition) { \
        perror(msg); \
        exit(EXIT_FAILURE); \
    }

int main() {
    signal(SIGCHLD, SIG_IGN); // 避免殭屍程序

    // ==========================================
    // 階段一：載入 eBPF
    // ==========================================
    struct bpf_object *obj = bpf_object__open_file("my_sockmap.bpf.o", NULL);
    CHECK_ERR(!obj, "無法開啟 BPF");
    CHECK_ERR(bpf_object__load(obj), "無法載入 BPF");
    
    int map_fd = bpf_object__find_map_fd_by_name(obj, "sock_map");
    int verdict_fd = bpf_program__fd(bpf_object__find_program_by_name(obj, "bpf_prog_verdict"));
    
    // 掛載單純的 Verdict 鉤子，全面解放 Ingress 零拷貝
    CHECK_ERR(bpf_prog_attach(verdict_fd, map_fd, BPF_SK_SKB_VERDICT, 0), "掛載 Verdict 失敗");
    printf("[OK] eBPF sk_skb 零拷貝引擎載入成功！\n");

    // ==========================================
    // 階段二：建立監聽
    // ==========================================
    int tcp_listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(tcp_listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in tcp_addr = { .sin_family = AF_INET, .sin_port = htons(5202) };
    tcp_addr.sin_addr.s_addr = INADDR_ANY;
    
    CHECK_ERR(bind(tcp_listen_fd, (struct sockaddr *)&tcp_addr, sizeof(tcp_addr)) < 0, "Bind 失敗");
    CHECK_ERR(listen(tcp_listen_fd, 5) < 0, "Listen 失敗");

    printf("等待 iperf3 client 連線 TCP 5202...\n");

    int conn_count = 0;

    // ==========================================
    // 階段三：連線調度核心
    // ==========================================
    while (1) {
        int tcp_client_fd = accept(tcp_listen_fd, NULL, NULL);
        if (tcp_client_fd < 0) continue;
        conn_count++;

        if (fork() == 0) {
            close(tcp_listen_fd);

            int vsock_fd = socket(AF_VSOCK, SOCK_STREAM, 0);
            struct sockaddr_vm svm = { .svm_family = AF_VSOCK, .svm_cid = 3, .svm_port = 5201 };
            
            if (connect(vsock_fd, (struct sockaddr *)&svm, sizeof(svm)) < 0) {
                fprintf(stderr, "\n[錯誤] VSOCK 連線失敗！Unikraft 可能已崩潰，請重啟虛擬機。\n");
                exit(1);
            }
            int buf_size = 1024 * 1024 * 16; // 16MB
            setsockopt(vsock_fd, SOL_SOCKET, SO_RCVBUF, &buf_size, sizeof(buf_size));
            setsockopt(vsock_fd, SOL_SOCKET, SO_SNDBUF, &buf_size, sizeof(buf_size));
            // ==========================================
            // 情況 A：Data Channel (高速公路，核心接管)
            // ==========================================
            if (conn_count % 2 == 0) {
                // 1. 強制轉換為 O_NONBLOCK，允許我們進行安全抽乾
                fcntl(tcp_client_fd, F_SETFL, fcntl(tcp_client_fd, F_GETFL) | O_NONBLOCK);
                fcntl(vsock_fd, F_SETFL, fcntl(vsock_fd, F_GETFL) | O_NONBLOCK);

                // 2. 寫入 BPF Map
                int key_tcp = 0, key_vsock = 1;
                bpf_map_update_elem(map_fd, &key_tcp, &tcp_client_fd, BPF_ANY);
                bpf_map_update_elem(map_fd, &key_vsock, &vsock_fd, BPF_ANY);
                printf("[BPF] Data Channel (連線 %d) 成功接軌 Kernel BPF 通道！\n", conn_count);

                // 3. 【開源智慧】User-Space 瞬間抽乾緩衝區，搬運任何提早抵達的 Cookie
                char drain_buf[4096];
                int n;
                while ((n = read(tcp_client_fd, drain_buf, sizeof(drain_buf))) > 0) {
                    write(vsock_fd, drain_buf, n);
                }
                while ((n = read(vsock_fd, drain_buf, sizeof(drain_buf))) > 0) {
                    write(tcp_client_fd, drain_buf, n);
                }

                // 4. User-Space 大功告成，永久冬眠！絕不在背景阻礙 BPF 運作
                printf("[BPF] User-space 搬運工安全退場，核心全面接管飆速。\n");
                pause();
                exit(0);
            }

            // ==========================================
            // 情況 B：Control Channel (留在 User-Space 慢慢走)
            // ==========================================
            printf("[UserSpace] Control Channel (連線 %d) 建立，啟動常規轉發\n", conn_count);
            fd_set read_fds;
            char buf[8192];
            int max_fd = (tcp_client_fd > vsock_fd) ? tcp_client_fd : vsock_fd;

            while (1) {
                FD_ZERO(&read_fds);
                FD_SET(tcp_client_fd, &read_fds);
                FD_SET(vsock_fd, &read_fds);

                if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) break;

                if (FD_ISSET(tcp_client_fd, &read_fds)) {
                    int n = read(tcp_client_fd, buf, sizeof(buf));
                    if (n <= 0) break;
                    write(vsock_fd, buf, n); 
                }
                if (FD_ISSET(vsock_fd, &read_fds)) {
                    int n = read(vsock_fd, buf, sizeof(buf));
                    if (n <= 0) break;
                    write(tcp_client_fd, buf, n);
                }
            }
            exit(0); 
        }
        close(tcp_client_fd);
    }
    return 0;
}
