#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <linux/vm_sockets.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/select.h>

#define CHECK_ERR(condition, msg) \
    if (condition) { \
        perror(msg); \
        exit(EXIT_FAILURE); \
    }

int main() {
    signal(SIGCHLD, SIG_IGN);

    int tcp_listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(tcp_listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in tcp_addr = { .sin_family = AF_INET, .sin_port = htons(5202) };
    tcp_addr.sin_addr.s_addr = INADDR_ANY;
    
    CHECK_ERR(bind(tcp_listen_fd, (struct sockaddr *)&tcp_addr, sizeof(tcp_addr)) < 0, "Bind 失敗");
    CHECK_ERR(listen(tcp_listen_fd, 5) < 0, "Listen 失敗");

    printf("等待 iperf3 client 連線 TCP 5202 (Splice 零拷貝測試版)...\n");

    int conn_count = 0;

    while (1) {
        int tcp_client_fd = accept(tcp_listen_fd, NULL, NULL);
        if (tcp_client_fd < 0) continue;
        conn_count++;

        if (fork() == 0) {
            close(tcp_listen_fd);

            int vsock_fd = socket(AF_VSOCK, SOCK_STREAM, 0);
            struct sockaddr_vm svm = { .svm_family = AF_VSOCK, .svm_cid = 3, .svm_port = 5201 };
            
            CHECK_ERR(connect(vsock_fd, (struct sockaddr *)&svm, sizeof(svm)) < 0, "VSOCK 連線失敗");

            // 撐大兩端 Buffer 幫助加速
            int buf_size = 1024 * 1024 * 16;
            setsockopt(tcp_client_fd, SOL_SOCKET, SO_RCVBUF, &buf_size, sizeof(buf_size));
            setsockopt(tcp_client_fd, SOL_SOCKET, SO_SNDBUF, &buf_size, sizeof(buf_size));
            setsockopt(vsock_fd, SOL_SOCKET, SO_RCVBUF, &buf_size, sizeof(buf_size));
            setsockopt(vsock_fd, SOL_SOCKET, SO_SNDBUF, &buf_size, sizeof(buf_size));

            if (conn_count % 2 == 0) {
                printf("[Splice] Data Channel (連線 %d) 啟動 Kernel 水管！\n", conn_count);
                
                // 建立 Kernel 內部的單向水管
                int pipe_t2v[2], pipe_v2t[2];
                pipe(pipe_t2v);
                pipe(pipe_v2t);

                fd_set read_fds;
                int max_fd = (tcp_client_fd > vsock_fd) ? tcp_client_fd : vsock_fd;

                while (1) {
                    FD_ZERO(&read_fds);
                    FD_SET(tcp_client_fd, &read_fds);
                    FD_SET(vsock_fd, &read_fds);

                    if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) break;

                    if (FD_ISSET(tcp_client_fd, &read_fds)) {
                        // 零拷貝：TCP -> Pipe -> VSOCK
                        int n = splice(tcp_client_fd, NULL, pipe_t2v[1], NULL, 1048576, SPLICE_F_MOVE | SPLICE_F_NONBLOCK);
                        if (n <= 0) break;
                        splice(pipe_t2v[0], NULL, vsock_fd, NULL, n, SPLICE_F_MOVE | SPLICE_F_MORE);
                    }
                    if (FD_ISSET(vsock_fd, &read_fds)) {
                        // 零拷貝：VSOCK -> Pipe -> TCP
                        int n = splice(vsock_fd, NULL, pipe_v2t[1], NULL, 1048576, SPLICE_F_MOVE | SPLICE_F_NONBLOCK);
                        if (n <= 0) break;
                        splice(pipe_v2t[0], NULL, tcp_client_fd, NULL, n, SPLICE_F_MOVE | SPLICE_F_MORE);
                    }
                }
                exit(0);
            } else {
                printf("[UserSpace] Control Channel (連線 %d) 建立\n", conn_count);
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
        }
        close(tcp_client_fd);
    }
    return 0;
}
