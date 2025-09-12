#include "sham.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// Buffer for out-of-order packets
struct buffer_entry {
    struct sham_packet pkt;
    int used;
};

void receive_file(int sockfd, struct sockaddr_in *client_addr, socklen_t addr_len, FILE *fp) {
    uint32_t expected_seq = 1;
    struct buffer_entry buffer[MAX_WINDOW];
    memset(buffer, 0, sizeof(buffer));

    while (1) {
        struct sham_packet pkt;
        struct sockaddr_in from;
        socklen_t from_len = sizeof(from);

        int n = recvfrom(sockfd, &pkt, sizeof(pkt), 0,
                         (struct sockaddr *)&from, &from_len);
        if (n <= 0) continue;

        if (pkt.header.flags & DATA) {
            printf("[RECEIVER] Got packet SEQ=%u (len=%d)\n",
                   pkt.header.seq_num, pkt.data_len);

            // --- In-order packet ---
            if (pkt.header.seq_num == expected_seq) {
                fwrite(pkt.data, 1, pkt.data_len, fp);
                expected_seq += pkt.data_len;

                // Flush any buffered packets in order
                int advanced;
                do {
                    advanced = 0;
                    for (int i = 0; i < MAX_WINDOW; i++) {
                        if (buffer[i].used &&
                            buffer[i].pkt.header.seq_num == expected_seq) {
                            fwrite(buffer[i].pkt.data, 1,
                                   buffer[i].pkt.data_len, fp);
                            expected_seq += buffer[i].pkt.data_len;
                            buffer[i].used = 0;
                            advanced = 1;
                        }
                    }
                } while (advanced);

            } else if (pkt.header.seq_num > expected_seq) {
                // --- Out-of-order: buffer it ---
                int placed = 0;
                for (int i = 0; i < MAX_WINDOW; i++) {
                    if (!buffer[i].used) {
                        buffer[i].pkt = pkt;
                        buffer[i].used = 1;
                        placed = 1;
                        break;
                    }
                }
                if (!placed) {
                    printf("[RECEIVER] Buffer full, dropping packet SEQ=%u\n",
                           pkt.header.seq_num);
                }
            }

            // --- Always ACK the highest in-order byte received ---
            struct sham_packet ack;
            memset(&ack, 0, sizeof(ack));
            ack.header.flags = ACK;
            ack.header.ack_num = expected_seq;

            sendto(sockfd, &ack, sizeof(ack), 0,
                   (struct sockaddr *)client_addr, addr_len);
            printf("[RECEIVER] Sent cumulative ACK=%u\n", ack.header.ack_num);
        }

        // --- End condition: last packet smaller than MAX_PAYLOAD ---
        if (pkt.header.flags & DATA && pkt.data_len < MAX_DATA_SIZE) {
            printf("[RECEIVER] Final packet received\n");
            break;
        }
    }
}
