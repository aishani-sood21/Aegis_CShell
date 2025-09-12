#ifndef SHAM_H
#define SHAM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdint.h>


#define SYN 0x1
#define ACK 0x2
#define FIN 0x4
#define DATA 0x8

#define MAX_DATA_SIZE 1024
#define MAX_WINDOW 5
#define TIMEOUT_MS 500

// Custom SHAM header
struct sham_header {
    uint32_t seq_num;
    uint32_t ack_num;
    uint16_t flags;
    uint16_t window_size;
};

// Packet = Header + Data
struct sham_packet {
    struct sham_header header;
    char data[MAX_DATA_SIZE];
    char data_len; // Actual length of data
};

void send_file(int sockfd, struct sockaddr_in *server_addr, socklen_t addr_len, FILE *fp);
void receive_file(int sockfd, struct sockaddr_in *client_addr, socklen_t addr_len, FILE *fp);
long current_millis();

void make_data_packet(struct sham_packet *pkt, uint32_t seq_num, char *data, int len);

#endif
