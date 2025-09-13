/* sham.h */
#ifndef SHAM_H
#define SHAM_H

#include <stdint.h>


#define SYN 0x1
#define ACK 0x2
#define FIN 0x4


struct sham_header {
    uint32_t seq_num;     
    uint32_t ack_num;    
    uint16_t flags;       
    uint16_t window_size; 
} __attribute__((packed)); 


#define SHAM_HDR_LEN (sizeof(struct sham_header))

#endif