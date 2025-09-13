/* client.c - CORRECTED VERSION */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/time.h>

#include "sham.h"

#define CHUNK_SIZE 1024
#define SND_WINDOW_PACKETS 10 
#define RTO_MS 500 

static double LOSS_RATE = 0.0;
static FILE *logf = NULL;
static int logging_active = 0;


static void log_write(const char *fmt, ...);

static void open_log_if_needed() {
    if (getenv("RUDP_LOG") && strcmp(getenv("RUDP_LOG"), "1") == 0) {
        if (!logging_active) {
            logging_active = 1;
            logf = fopen("client_log.txt", "w");
        }
    }
}

static void close_log() {
    if (logf) {
        fclose(logf);
        logf = NULL;
    }
}

static void log_write(const char *fmt, ...) {
    if (!logging_active) return;
    if (!logf) open_log_if_needed();
    if (!logf) return;
    
    struct timeval tv;
    gettimeofday(&tv, NULL);
    char time_buffer[30];
    strftime(time_buffer, 30, "%Y-%m-%d %H:%M:%S", localtime(&tv.tv_sec));

    fprintf(logf, "[%s.%06ld] [LOG] ", time_buffer, (long)tv.tv_usec);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(logf, fmt, ap);
    va_end(ap);
    fprintf(logf, "\n");
    fflush(logf);
}

static uint64_t now_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static int parse_client_args(int argc, char **argv, int *chat_mode,
                             char **server_ip, int *server_port,
                             char **input_file, char **output_name) {
    if (argc < 4) return -1;
    *server_ip = argv[1];
    *server_port = atoi(argv[2]);
    *chat_mode = 0;
    *input_file = NULL;
    *output_name = NULL;

    int has_chat = 0;
    for(int i=3; i < argc; ++i) if(strcmp(argv[i], "--chat")==0) has_chat = 1;

    if (has_chat) {
        *chat_mode = 1;
        if (argc > 4) LOSS_RATE = atof(argv[4]);
    } else {
        if (argc < 5) return -1;
        *input_file = argv[3];
        *output_name = argv[4];
        if (argc >= 6) LOSS_RATE = atof(argv[5]);
    }
    return 0;
}


struct inflight_packet {
    uint32_t seq;
    size_t len;
    unsigned char data[SHAM_HDR_LEN + CHUNK_SIZE];
    size_t packet_len;
    int is_acked;
    uint64_t sent_time_ms;
};

int main(int argc, char **argv) {
    srand(time(NULL));
    open_log_if_needed();

    char *server_ip, *input_file, *output_name;
    int chat_mode, server_port;
    if (parse_client_args(argc, argv, &chat_mode, &server_ip, &server_port, &input_file, &output_name) < 0) {
        fprintf(stderr, "Usage:\n  File: %s <ip> <port> <in_file> <out_file> [loss]\n  Chat: %s <ip> <port> --chat [loss]\n", argv[0], argv[0]);
        return 1;
    }
    
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in srv_addr = {0};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_port = htons(server_port);
    inet_pton(AF_INET, server_ip, &srv_addr.sin_addr);

    uint32_t client_isn = rand();
    struct sham_header outh = {0};
    outh.seq_num = htonl(client_isn);
    outh.flags = htons(SYN);
    sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
    log_write("SND SYN SEQ=%u", client_isn);

   
    struct timeval tv;
    tv.tv_sec = 2; 
    tv.tv_usec = 0;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));

    unsigned char rbuf[SHAM_HDR_LEN + CHUNK_SIZE];
    ssize_t n = recvfrom(sock, rbuf, sizeof(rbuf), 0, NULL, NULL);
    if (n < 0) {
        perror("recvfrom (SYN-ACK)");
        fprintf(stderr, "Client: Handshake timeout.\n");
        return 1;
    }
    
    struct sham_header inh;
    memcpy(&inh, rbuf, SHAM_HDR_LEN);
    if ((ntohs(inh.flags) & (SYN | ACK)) != (SYN | ACK) || ntohl(inh.ack_num) != client_isn + 1) {
        fprintf(stderr, "Client: Bad SYN-ACK received.\n");
        return 1;
    }
    uint32_t server_isn = ntohl(inh.seq_num);
    log_write("RCV SYN-ACK SEQ=%u ACK=%u", server_isn, ntohl(inh.ack_num));
    
    outh.seq_num = htonl(client_isn + 1);
    outh.ack_num = htonl(server_isn + 1);
    outh.flags = htons(ACK);
    sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
    log_write("SND ACK SEQ=%u ACK=%u", client_isn + 1, server_isn + 1);
    

    tv.tv_sec = 0; tv.tv_usec = 0;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));

    if (chat_mode) {
        fprintf(stderr, "Chat mode not fully implemented in this correction.\n");
    } else {
        FILE *f = fopen(input_file, "rb");
        if (!f) {
            perror("fopen");
            return 1;
        }

        struct inflight_packet window[SND_WINDOW_PACKETS] = {0};
        uint32_t next_seq_num = client_isn + 1;
        uint32_t last_byte_acked = client_isn;
        uint32_t receiver_window_size = 10 * CHUNK_SIZE; 
        int file_done = 0;

        while(1) {

            for (int i = 0; i < SND_WINDOW_PACKETS; ++i) {
                if (window[i].packet_len == 0 && !file_done) {
                    
        
                    uint32_t bytes_in_flight = (next_seq_num - 1) - last_byte_acked;
                    if (bytes_in_flight >= receiver_window_size) {
                        break; 
                    }

                    char payload[CHUNK_SIZE];
                    size_t len;
                    

                    if (next_seq_num == client_isn + 1) {
                        len = snprintf(payload, sizeof(payload), "FNAME:%s", output_name);
                    } else {
                        len = fread(payload, 1, CHUNK_SIZE, f);
                    }

                    if (len == 0) {
                        file_done = 1;
                        break;
                    }

                    window[i].seq = next_seq_num;
                    window[i].len = len;
                    window[i].is_acked = 0;

                    struct sham_header dh = {0};
                    dh.seq_num = htonl(window[i].seq);
                    memcpy(window[i].data, &dh, SHAM_HDR_LEN);
                    memcpy(window[i].data + SHAM_HDR_LEN, payload, len);
                    window[i].packet_len = SHAM_HDR_LEN + len;

                    sendto(sock, window[i].data, window[i].packet_len, 0, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
                    window[i].sent_time_ms = now_ms();
                    log_write("SND DATA SEQ=%u LEN=%zu", window[i].seq, window[i].len);
                    next_seq_num += len;
                }
            }
            
           
            fd_set read_fds;
            FD_ZERO(&read_fds);
            FD_SET(sock, &read_fds);
            tv.tv_sec = 0;
            tv.tv_usec = 10000; // 10ms
            
            if (select(sock + 1, &read_fds, NULL, NULL, &tv) > 0) {
                n = recvfrom(sock, rbuf, sizeof(rbuf), 0, NULL, NULL);
                if (n >= (ssize_t)SHAM_HDR_LEN) {
                    memcpy(&inh, rbuf, SHAM_HDR_LEN);
                    if (ntohs(inh.flags) & ACK) {
                        uint32_t ack_num = ntohl(inh.ack_num);
                        log_write("RCV ACK=%u", ack_num);
                        last_byte_acked = ack_num - 1;
                        
                       
                        for(int i=0; i < SND_WINDOW_PACKETS; ++i){
                            if(window[i].packet_len > 0 && !window[i].is_acked){
                                if(window[i].seq + window[i].len <= ack_num){
                                    window[i].is_acked = 1;
                                    window[i].packet_len = 0; 
                                }
                            }
                        }
                       
                        uint16_t new_win = ntohs(inh.window_size);
                        if(receiver_window_size != new_win){
                           receiver_window_size = new_win;
                           log_write("FLOW WIN UPDATE=%u", receiver_window_size);
                        }
                    }
                }
            }


            uint64_t current_time = now_ms();
            for (int i = 0; i < SND_WINDOW_PACKETS; ++i) {
                if (window[i].packet_len > 0 && !window[i].is_acked) {
                    if (current_time - window[i].sent_time_ms > RTO_MS) {
                        log_write("TIMEOUT SEQ=%u", window[i].seq);
                        sendto(sock, window[i].data, window[i].packet_len, 0, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
                        window[i].sent_time_ms = current_time;
                        log_write("RETX DATA SEQ=%u LEN=%zu", window[i].seq, window[i].len);
                    }
                }
            }

     
            int all_sent_and_acked = file_done;
            if(file_done){
                 for (int i = 0; i < SND_WINDOW_PACKETS; ++i) {
                     if(window[i].packet_len > 0) all_sent_and_acked = 0;
                 }
            }
            if(all_sent_and_acked) break;
        }
        
        fclose(f);

      
        outh.seq_num = htonl(next_seq_num);
        outh.flags = htons(FIN);
        sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
        log_write("SND FIN SEQ=%u", next_seq_num);

        
        recvfrom(sock, rbuf, sizeof(rbuf), 0, NULL, NULL); 

        recvfrom(sock, rbuf, sizeof(rbuf), 0, NULL, NULL); 
        memcpy(&inh, rbuf, SHAM_HDR_LEN);
        log_write("RCV FIN SEQ=%u", ntohl(inh.seq_num));

        outh.ack_num = htonl(ntohl(inh.seq_num) + 1);
        outh.flags = htons(ACK);
        sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&srv_addr, sizeof(srv_addr));
        log_write("SND ACK=%u", ntohl(outh.ack_num));
    }
    
    close(sock);
    close_log();

    return 0;
}