#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_SOCKMAP);
    __uint(max_entries, 2);
    __type(key, int);
    __type(value, int);
} sock_map SEC(".maps");

SEC("sk_skb")
int bpf_prog_verdict(struct __sk_buff *skb) {
    // 只要封包的目的地是 Host 監聽的 5202 Port，就代表是從 Host iperf3 client 來的
    if (skb->local_port == 5202) {
        // 直接重導向給 Key 1 (Unikraft VSOCK) 的發送端
        return bpf_sk_redirect_map(skb, &sock_map, 1, 0);
    } else {
        // 否則，就是從 Unikraft VSOCK 回傳的資料，直接重導向給 Key 0 (Host TCP)
        return bpf_sk_redirect_map(skb, &sock_map, 0, 0);
    }
}

char _license[] SEC("license") = "GPL";
