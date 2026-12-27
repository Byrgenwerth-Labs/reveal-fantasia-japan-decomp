// packet.c -- ring buffer for DMA packets

#include "common.h"

dma_packets p_packets;

/*
================
init_packet

Clears the DMA packet buffer. Always returns TRUE.
================
*/
BOOL init_packet(void)
{
    memset(&p_packets, 0, sizeof(p_packets));
    return TRUE;
}

/*
================
reset_packet

Rewinds the DMA packet buffer to the start
================
*/
void reset_packet(void)
{
    p_packets.next_packet = 0;
    p_packets.last_packet = -1;
}

/*
================
get_packet

Reserves num_qwords quadwords in the DMA packet buffer and returns a pointer to them.
Wraps back to the start of the buffer when the space left is not enough.
================
*/
void *get_packet(INT32 num_qwords)
{
    dma_packets *p = &p_packets;
    void *packet;    // our name

    if (p->next_packet + num_qwords > 8192) {
        p->next_packet = 0;
    }

    p->last_packet = p->next_packet;
    packet = &p->packets[p->next_packet];
    p->next_packet += num_qwords;
    return packet;
}

/*
================
set_packet_next

Changes the length of the last reservation from get_packet to num_qwords quadwords.
The packet pointer is unused.
================
*/
void set_packet_next(void *packet, INT32 num_qwords)
{
    dma_packets *p = &p_packets;

    p->next_packet = p->last_packet + num_qwords;
}
