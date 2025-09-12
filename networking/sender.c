#include "sham.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>

// Each window entry keeps a packet, send time, and ack state
struct send_window_entry {
    struct sham_packet pkt;
    long send_time;
    int acked;
};

void send_file(int sockfd, struct sockaddr_in *server_addr, socklen_t addr_len, FILE *fp) {
    struct send_window_entry window[MAX_WINDOW];
    memset(window, 0, sizeof(window));

    uint32_t base_seq = 1;     // first unacked byte
    uint32_t next_seq = 1;     // next byte to send
    int window_count = 0;

    char buffer[MAX_DATA_SIZE];
    int bytes;

    while (1) {
        // --- Fill window if space available ---
        while (window_count < MAX_WINDOW &&
               (bytes = fread(buffer, 1, MAX_DATA_SIZE, fp)) > 0) {

            make_data_packet(&window[window_count].pkt, next_seq, buffer, bytes);
            sendto(sockfd, &window[window_count].pkt, sizeof(struct sham_packet), 0,
                   (struct sockaddr *)server_addr, addr_len);

            printf("[SENDER] Sent packet SEQ=%u (len=%d)\n", next_seq, bytes);

            window[window_count].send_time = current_millis();
            window[window_count].acked = 0;

            next_seq += bytes;
            window_count++;
        }

        // --- Process incoming ACKs (cumulative) ---
        struct sham_packet ack_pkt;
        struct sockaddr_in from;
        socklen_t from_len = sizeof(from);

        int n = recvfrom(sockfd, &ack_pkt, sizeof(ack_pkt), MSG_DONTWAIT,
                         (struct sockaddr *)&from, &from_len);

        if (n > 0 && (ack_pkt.header.flags & ACK)) {
            printf("[SENDER] Received cumulative ACK=%u\n", ack_pkt.header.ack_num);

            int shift = 0;
            for (int i = 0; i < window_count; i++) {
                uint32_t pkt_end = window[i].pkt.header.seq_num + window[i].pkt.data_len;
                if (pkt_end < ack_pkt.header.ack_num) {
                    shift++;
                } else break;
            }

            if (shift > 0) {
                memmove(window, window + shift, (window_count - shift) * sizeof(window[0]));
                window_count -= shift;
                base_seq = ack_pkt.header.ack_num;
            }
        }

        // --- Retransmit timed-out packets ---
        long now = current_millis();
        for (int i = 0; i < window_count; i++) {
            if (!window[i].acked && now - window[i].send_time > TIMEOUT_MS) {
                sendto(sockfd, &window[i].pkt, sizeof(struct sham_packet), 0,
                       (struct sockaddr *)server_addr, addr_len);
                window[i].send_time = now;
                printf("[SENDER] Timeout -> Retransmit SEQ=%u\n", window[i].pkt.header.seq_num);
            }
        }

        // --- Exit condition ---
        if (window_count == 0 && feof(fp)) {
            printf("[SENDER] File transfer complete\n");
            break;
        }
    }
}
