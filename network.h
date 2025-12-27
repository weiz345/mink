#ifndef NETWORK_H
#define NETWORK_H

// Type definitions (no stdlib available)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;
typedef unsigned int size_t;

#define MAX_PACKET_SIZE 1500
#define NULL ((void*)0)

struct packet {
    uint8_t data[MAX_PACKET_SIZE];
    size_t length;
    uint32_t src_ip;
};

int init_network(void);  // Returns 1 if successful, 0 if failed
struct packet* receive_packet(void);

#endif

