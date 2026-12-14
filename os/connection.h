#ifndef __NET_H__
#define __NET_H__

#include <stdint.h>  // uint_t


typedef struct __attribute__((packed)) netpkthdr_s {
    uint8_t     seqnum;
    uint8_t     acknum;
    uint8_t     payload_len;
    uint8_t     flags;
} netpkthdr_t;


typedef struct netpkt_s {
    netpkthdr_t     hdr;
    char            payload[60];
} netpkt_t;


#define PKT_FLAG_SYN  (0x01)
#define PKT_FLAG_ACK  (0x02)
#define PKT_FLAG_FIN  (0x04)
#define PKT_FLAG_RST  (0x08)
#define PKT_FLAG_PSH  (0x10)

/**/

#define PENDING_ACK     (0x01)

typedef enum conn_status_e {
    CONN_RESET = 0,
    CONN_SYN,
    CONN_ESTABLISHED,
    CONN_FIN
} conn_status_t;


typedef struct connection_s {
    conn_status_t   status;
    int             flags;
    int             fi;
    int             fo;
    netpkt_t        lcl;
    netpkt_t        remote;
    int             retries;
} connection_t;


connection_t* connection_create (int fi, int fo, int retries);
void connection_destroy (connection_t* instance);

int connection_initiate (connection_t* c);
int connection_listen (connection_t* c);


#endif
