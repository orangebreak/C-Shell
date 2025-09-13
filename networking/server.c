/* server.c - FINAL CORRECTED VERSION */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/time.h>
#include <stdarg.h>
#include <openssl/evp.h>
#include <sys/select.h> // Needed for select()

#include "sham.h"

#define CHUNK_SIZE 1024
#define RECV_WINDOW_PACKETS 10
#define RECV_BUFFER_BYTES (RECV_WINDOW_PACKETS * CHUNK_SIZE)

static double LOSS_RATE = 0.0;
static FILE *logf = NULL;
static int logging_active = 0;

// Function prototypes
static void log_write(const char *fmt, ...);

static void open_log_if_needed() {
    if (getenv("RUDP_LOG") && strcmp(getenv("RUDP_LOG"), "1") == 0) {
        if (!logging_active) {
            logging_active = 1;
            logf = fopen("server_log.txt", "w"); // Use "w" to clear log on start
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

static int parse_args(int argc, char **argv, int *port, int *chat_mode) {
    if (argc < 2) return -1;
    *port = atoi(argv[1]);
    *chat_mode = 0;
    for (int i = 2; i < argc; ++i) {
        if (strcmp(argv[i], "--chat") == 0) *chat_mode = 1;
        else {
            LOSS_RATE = atof(argv[i]);
            if (LOSS_RATE < 0.0) LOSS_RATE = 0.0;
            if (LOSS_RATE > 1.0) LOSS_RATE = 1.0;
        }
    }
    return 0;
}

struct buffered_pkt {
    uint32_t seq;
    size_t len;
    unsigned char data[CHUNK_SIZE];
    int used;
};

static int should_drop_incoming() {
    if (LOSS_RATE == 0.0) return 0;
    return ((double)rand() / RAND_MAX) < LOSS_RATE;
}

void print_md5(const char *filename) {
    unsigned char md5sum[EVP_MAX_MD_SIZE];
    unsigned int md5_len;
    char hex[EVP_MAX_MD_SIZE * 2 + 1];

    EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    if (!mdctx) {
        perror("EVP_MD_CTX_new");
        return;
    }

    if (1 != EVP_DigestInit_ex(mdctx, EVP_md5(), NULL)) {
        perror("EVP_DigestInit_ex");
        EVP_MD_CTX_free(mdctx);
        return;
    }

    FILE *rf = fopen(filename, "rb");
    if (rf) {
        unsigned char buf[4096];
        size_t rbytes;
        while ((rbytes = fread(buf, 1, sizeof(buf), rf)) > 0) {
            if (1 != EVP_DigestUpdate(mdctx, buf, rbytes)) {
                perror("EVP_DigestUpdate");
                fclose(rf);
                EVP_MD_CTX_free(mdctx);
                return;
            }
        }
        fclose(rf);
    }
    
    if (1 != EVP_DigestFinal_ex(mdctx, md5sum, &md5_len)) {
        perror("EVP_DigestFinal_ex");
        EVP_MD_CTX_free(mdctx);
        return;
    }

    EVP_MD_CTX_free(mdctx);

    for (unsigned int i = 0; i < md5_len; i++) {
        sprintf(hex + i * 2, "%02x", md5sum[i]);
    }
    hex[md5_len * 2] = '\0';

    printf("MD5: %s\n", hex);
}


int main(int argc, char **argv) {
    srand(time(NULL));
    open_log_if_needed();

    int port, chat_mode;
    if (parse_args(argc, argv, &port, &chat_mode) < 0) {
        fprintf(stderr, "Usage: %s <port> [--chat] [loss_rate]\n", argv[0]);
        return 1;
    }

    fprintf(stderr, "Server starting on 127.0.0.1:%d mode=%s loss=%.3f\n", 
            port, chat_mode ? "CHAT" : "FILE", LOSS_RATE);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in srv_addr = {0}, cli_addr = {0};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_addr.s_addr = INADDR_ANY;
    srv_addr.sin_port = htons(port);
    if (bind(sock, (struct sockaddr *)&srv_addr, sizeof(srv_addr)) < 0) {
        perror("bind");
        close(sock);
        return 1;
    }

    unsigned char buf[SHAM_HDR_LEN + CHUNK_SIZE];
    socklen_t cli_len = sizeof(cli_addr);

    // --- Robust Handshake ---
    ssize_t n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&cli_addr, &cli_len);
    if (n < (ssize_t)SHAM_HDR_LEN) {
        fprintf(stderr, "Server: Handshake failed, packet too small.\n");
        return 1;
    }

    struct sham_header inh;
    memcpy(&inh, buf, SHAM_HDR_LEN);
    if ((ntohs(inh.flags) & SYN) == 0) {
        fprintf(stderr, "Server: Expected SYN packet.\n");
        return 1;
    }
    
    uint32_t client_isn = ntohl(inh.seq_num);
    log_write("RCV SYN SEQ=%u", client_isn);

    uint32_t server_isn = rand();
    struct sham_header outh = {0};
    outh.seq_num = htonl(server_isn);
    outh.ack_num = htonl(client_isn + 1);
    outh.flags = htons(SYN | ACK);
    outh.window_size = htons(RECV_BUFFER_BYTES);
    sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&cli_addr, cli_len);
    log_write("SND SYN-ACK SEQ=%u ACK=%u", server_isn, client_isn + 1);

    n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&cli_addr, &cli_len);
    if (n < (ssize_t)SHAM_HDR_LEN) {
        fprintf(stderr, "Server: Handshake failed, no final ACK.\n");
        return 1;
    }
    memcpy(&inh, buf, SHAM_HDR_LEN);
    if (!(ntohs(inh.flags) & ACK) || ntohl(inh.ack_num) != server_isn + 1) {
        fprintf(stderr, "Server: Handshake failed, incorrect final ACK.\n");
        return 1;
    }
    log_write("RCV ACK FOR SYN");

    uint32_t expected_seq = client_isn + 1;

    if (chat_mode) {
       fprintf(stderr, "Chat mode not fully implemented in this correction.\n");
    } else {
     
        struct buffered_pkt bufs[RECV_WINDOW_PACKETS] = {0};
        size_t buffered_bytes = 0;
        char out_fname[256] = "received_file"; // Default
        FILE *outf = NULL;
        int finished = 0;

        while (!finished) {
            n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&cli_addr, &cli_len);
            if (n < 0) continue;

            struct sham_header rh;
            memcpy(&rh, buf, SHAM_HDR_LEN);
            uint32_t pkt_seq = ntohl(rh.seq_num);
            uint16_t flags = ntohs(rh.flags);
            size_t payload_len = n - SHAM_HDR_LEN;

            if (flags & FIN) {
                log_write("RCV FIN SEQ=%u", pkt_seq);
                outh.ack_num = htonl(pkt_seq + 1);
                outh.flags = htons(ACK);
                sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&cli_addr, cli_len);
                log_write("SND ACK FOR FIN");
                
                outh.flags = htons(FIN);
                sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&cli_addr, cli_len);
                log_write("SND FIN SEQ=%u", server_isn + 1);
                finished = 1;
                break;
            }

            if (payload_len > 0) {
                 if (should_drop_incoming()) {
                    log_write("DROP DATA SEQ=%u", pkt_seq);
                    continue;
                }
                log_write("RCV DATA SEQ=%u LEN=%zu", pkt_seq, payload_len);
                
                if (outf == NULL) {
                    char* payload = (char*)buf + SHAM_HDR_LEN;
                    if (pkt_seq == expected_seq && strncmp(payload, "FNAME:", 6) == 0) {

                        strncpy(out_fname, payload + 6, sizeof(out_fname) - 1);
                        out_fname[sizeof(out_fname) - 1] = '\0';
                        outf = fopen(out_fname, "wb");
                        if (!outf) {
                            perror("fopen");
                            return 1;
                        }
                     
                        expected_seq += payload_len; 
                    }
                } else {
                    if (pkt_seq == expected_seq) {
                        fwrite(buf + SHAM_HDR_LEN, 1, payload_len, outf);
                        expected_seq += payload_len;

                        int processed_from_buffer = 1;
                        while(processed_from_buffer){
                            processed_from_buffer = 0;
                            for(int i = 0; i < RECV_WINDOW_PACKETS; ++i){
                                if(bufs[i].used && bufs[i].seq == expected_seq){
                                    fwrite(bufs[i].data, 1, bufs[i].len, outf);
                                    expected_seq += bufs[i].len;
                                    buffered_bytes -= bufs[i].len;
                                    bufs[i].used = 0;
                                    processed_from_buffer = 1;

                                    break; 
                                }
                            }
                        }
                    } 
                    else if (pkt_seq > expected_seq && pkt_seq < expected_seq + RECV_BUFFER_BYTES) {
                        int already_buffered = 0;
                        for(int i=0; i<RECV_WINDOW_PACKETS; ++i) if(bufs[i].used && bufs[i].seq == pkt_seq) already_buffered=1;
                        
                        if(!already_buffered){
                            for(int i = 0; i < RECV_WINDOW_PACKETS; ++i){
                                if(!bufs[i].used){
                                    bufs[i].used = 1;
                                    bufs[i].seq = pkt_seq;
                                    bufs[i].len = payload_len;
                                    memcpy(bufs[i].data, buf + SHAM_HDR_LEN, payload_len);
                                    buffered_bytes += payload_len;
                                    break;
                                }
                            }
                        }
                    }
                }
            }


            uint16_t win_avail = (RECV_BUFFER_BYTES > buffered_bytes) ? (RECV_BUFFER_BYTES - buffered_bytes) : 0;
            outh.ack_num = htonl(expected_seq);
            outh.flags = htons(ACK);
            outh.window_size = htons(win_avail);
            sendto(sock, &outh, SHAM_HDR_LEN, 0, (struct sockaddr *)&cli_addr, cli_len);
            log_write("SND ACK=%u WIN=%u", expected_seq, win_avail);
        }

        if (outf) fclose(outf);
        print_md5(out_fname);
    }
    
    close(sock);
    close_log();
    return 0;
}