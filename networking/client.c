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
        if (strcmp(role, "client") == 0) log_file = fopen("client_log.txt", "w");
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
    if (argc < 3) {
        printf("Usage: ./client <server_ip> <server_port> <input_file> <output_file_name> [loss_rate]\n");
        printf("   or: ./client <server_ip> <server_port> --chat [loss_rate]\n");
        exit(1);
    }

    init_log("client");

    char* server_ip = argv[1];
    int port = atoi(argv[2]);
    int chat_mode = 0;
    if (argc >= 4 && strcmp(argv[3], "--chat") == 0) chat_mode = 1;

    int sockfd;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);
    struct sham_packet packet;
    fd_set fds;
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) { perror("socket"); exit(1); }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

    // --- 3-way Handshake ---
    struct sham_packet syn;
    memset(&syn, 0, sizeof(syn));
    syn.header.flags = SYN;
    syn.header.seq_num = 1000;

    sendto(sockfd, &syn, sizeof(syn), 0, (struct sockaddr *)&server_addr, addr_len);
    log_event("SND SYN SEQ=%u", syn.header.seq_num);

    recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&server_addr, &addr_len);
    if ((packet.header.flags & SYN) && (packet.header.flags & ACK)) {
        log_event("RCV SYN SEQ=%u", packet.header.seq_num);
        log_event("RCV SYN-ACK SEQ=%u ACK=%u", packet.header.seq_num, packet.header.ack_num);

        struct sham_packet ack;
        memset(&ack, 0, sizeof(ack));
        ack.header.flags = ACK;
        ack.header.seq_num = syn.header.seq_num + 1;
        ack.header.ack_num = packet.header.seq_num + 1;
        sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr *)&server_addr, addr_len);
        log_event("SND ACK FOR SYN");
    }

    int running = 1;

    // --- Data phase ---
    if (!chat_mode) {
        FILE *fp = fopen(argv[3], "rb");
        if (!fp) { perror("fopen"); exit(1); }
        send_file(sockfd, &server_addr, addr_len, fp); // add DATA/ACK logging inside send_file
        fclose(fp);
        printf("[CLIENT] File transfer complete\n");
        running = 0;
    } else {
        printf("[CLIENT] Entering chat mode (/quit to exit)\n");
        fd_set fds;
        char buf[1024];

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
                sendto(sockfd, &msg, sizeof(msg), 0, (struct sockaddr*)&server_addr, addr_len);
                log_event("SND DATA SEQ=%u LEN=%zu", msg.header.seq_num, strlen(buf));
            }

            if (FD_ISSET(sockfd, &fds)) {
                struct sham_packet msg;
                recvfrom(sockfd, &msg, sizeof(msg), 0, (struct sockaddr*)&server_addr, &addr_len);

                if (msg.header.flags & DATA) {
                    printf("[SERVER]: %s", msg.data);
                    log_event("RCV DATA SEQ=%u LEN=%zu", msg.header.seq_num, strlen(msg.data));
                } else if (msg.header.flags & FIN) {
                    log_event("RCV FIN SEQ=%u", msg.header.seq_num);

                    // ACK the server FIN
                    struct sham_packet ack;
                    memset(&ack, 0, sizeof(ack));
                    ack.header.flags = ACK;
                    ack.header.seq_num = 5000;
                    ack.header.ack_num = msg.header.seq_num + 1;
                    sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)&server_addr, addr_len);
                    log_event("SND ACK FOR FIN");

                    running = 0;
                }
            }
        }
    }

    // --- 4-way termination ---
    struct sham_packet fin;
    memset(&fin, 0, sizeof(fin));
    fin.header.flags = FIN;
    fin.header.seq_num = 6000;
    sendto(sockfd, &fin, sizeof(fin), 0, (struct sockaddr*)&server_addr, addr_len);
    log_event("SND FIN SEQ=%u", fin.header.seq_num);

    int terminated = 0;
    struct timeval timeout;
    while (!terminated) {
        FD_ZERO(&fds);
        FD_SET(sockfd, &fds);
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;

        int ret = select(sockfd + 1, &fds, NULL, NULL, &timeout);
        if (ret > 0 && FD_ISSET(sockfd, &fds)) {
            recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)&server_addr, &addr_len);

            if (packet.header.flags & ACK) log_event("RCV ACK=%u", packet.header.ack_num);
            if (packet.header.flags & FIN) {
                log_event("RCV FIN SEQ=%u", packet.header.seq_num);

                struct sham_packet final_ack;
                memset(&final_ack, 0, sizeof(final_ack));
                final_ack.header.flags = ACK;
                final_ack.header.seq_num = fin.header.seq_num + 1;
                final_ack.header.ack_num = packet.header.seq_num + 1;
                sendto(sockfd, &final_ack, sizeof(final_ack), 0, (struct sockaddr*)&server_addr, addr_len);
                log_event("SND ACK FOR FIN -> Connection closed");
                terminated = 1;
            }
        } else {
            // Timeout -> retransmit FIN
            sendto(sockfd, &fin, sizeof(fin), 0, (struct sockaddr*)&server_addr, addr_len);
            log_event("TIMEOUT SEQ=%u", fin.header.seq_num);
        }
    }

    close(sockfd);
    close_log();
    return 0;
}
