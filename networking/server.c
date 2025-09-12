#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/time.h>
#include "sham.h"
#include <stdarg.h>
#include <time.h>

FILE *log_file = NULL;

void init_log(const char *role) {
    if (getenv("RUDP_LOG") && strcmp(getenv("RUDP_LOG"), "1") == 0) {
        if (strcmp(role, "server") == 0) log_file = fopen("server_log.txt", "w");
        if (!log_file) { perror("fopen log file"); exit(1); }
    }
}

void log_event(const char *format, ...) {
    if (!log_file) return;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    time_t curtime = tv.tv_sec;
    char time_buffer[30];
    strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", localtime(&curtime));
    fprintf(log_file, "[%s.%06ld] [LOG] ", time_buffer, tv.tv_usec);

    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);

    fprintf(log_file, "\n");
    fflush(log_file);
}

void close_log() {
    if (log_file) { fclose(log_file); log_file = NULL; }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: ./server <port> [--chat] [loss_rate]\n");
        exit(1);
    }

    init_log("server");

    int port = atoi(argv[1]);
    int chat_mode = 0;
    if (argc >= 3 && strcmp(argv[2], "--chat") == 0) chat_mode = 1;

    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    struct sham_packet packet;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) { perror("socket"); exit(1); }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) { perror("bind"); close(sockfd); exit(1); }

    printf("[SERVER] Listening on port %d\n", port);

    // --- Handshake ---
    recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)&client_addr, &addr_len);
    if (packet.header.flags & SYN) {
        log_event("RCV SYN SEQ=%u", packet.header.seq_num);
        struct sham_packet synack;
        memset(&synack, 0, sizeof(synack));
        synack.header.flags = SYN | ACK;
        synack.header.seq_num = 2000;
        synack.header.ack_num = packet.header.seq_num + 1;

        sendto(sockfd, &synack, sizeof(synack), 0, (struct sockaddr*)&client_addr, addr_len);
        log_event("SND SYN-ACK SEQ=%u ACK=%u", synack.header.seq_num, synack.header.ack_num);

        recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)&client_addr, &addr_len);
        if ((packet.header.flags & ACK) && packet.header.ack_num == synack.header.seq_num + 1)
            log_event("RCV ACK FOR SYN");
    }

    // --- Data phase ---
    if (!chat_mode) {
        FILE *fp = fopen("received_output.bin", "wb");
        if (!fp) { perror("fopen"); exit(1); }
        receive_file(sockfd, &client_addr, addr_len, fp); // Inside receive_file, you can add DATA/ACK logging
        fclose(fp);
        printf("[SERVER] File transfer complete\n");
    } else {
        printf("[SERVER] Entering chat mode\n");
        fd_set fds;
        char buf[1024];
        int running = 1;

        while (running) {
            FD_ZERO(&fds);
            FD_SET(0, &fds);
            FD_SET(sockfd, &fds);
            int maxfd = sockfd > 0 ? sockfd : 0;
            select(maxfd + 1, &fds, NULL, NULL, NULL);

            if (FD_ISSET(0, &fds)) {
                memset(buf, 0, sizeof(buf));
                if (fgets(buf, sizeof(buf), stdin) == NULL) break;

                if (strncmp(buf, "/quit", 5) == 0) { running = 0; break; }

                struct sham_packet msg;
                make_data_packet(&msg, 0, buf, strlen(buf));
                sendto(sockfd, &msg, sizeof(msg), 0, (struct sockaddr*)&client_addr, addr_len);
                log_event("SND DATA SEQ=%u LEN=%zu", msg.header.seq_num, strlen(buf));
            }

            if (FD_ISSET(sockfd, &fds)) {
                struct sham_packet msg;
                recvfrom(sockfd, &msg, sizeof(msg), 0, (struct sockaddr*)&client_addr, &addr_len);

                if (msg.header.flags & DATA) {
                    printf("[CLIENT]: %s", msg.data);
                    log_event("RCV DATA SEQ=%u LEN=%zu", msg.header.seq_num, strlen(msg.data));
                } else if (msg.header.flags & FIN) {
                    log_event("RCV FIN SEQ=%u", msg.header.seq_num);

                    struct sham_packet ack;
                    memset(&ack, 0, sizeof(ack));
                    ack.header.flags = ACK;
                    ack.header.seq_num = 3000;
                    ack.header.ack_num = msg.header.seq_num + 1;
                    sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)&client_addr, addr_len);
                    log_event("SND ACK FOR FIN");

                    struct sham_packet fin;
                    memset(&fin, 0, sizeof(fin));
                    fin.header.flags = FIN;
                    fin.header.seq_num = 4000;
                    sendto(sockfd, &fin, sizeof(fin), 0, (struct sockaddr*)&client_addr, addr_len);
                    log_event("SND FIN SEQ=%u", fin.header.seq_num);

                    recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)&client_addr, &addr_len);
                    if (packet.header.flags & ACK) log_event("RCV ACK=%u", packet.header.ack_num);

                    running = 0;
                }
            }
        }
    }

    close(sockfd);
    close_log();
    return 0;
}
