#include "sham.h"
#include <string.h>
#include <sys/time.h>

// Return current time in milliseconds
long current_millis() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000);
}

// Create a DATA packet
void make_data_packet(struct sham_packet *pkt, uint32_t seq_num, char *data, int len) {
    memset(pkt, 0, sizeof(*pkt));
    pkt->header.flags = DATA;
    pkt->header.seq_num = seq_num;
    pkt->header.ack_num = 0;
    memcpy(pkt->data, data, len);
    pkt->data_len = len;
}
