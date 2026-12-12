#include "connection.h"
#include "hal_plat.h"  // t_malloc
#include "globals.h"  // fs
#include <string.h>  // mmeset



connection_t* connection_create (int fi, int fo, int retries) {
    connection_t *this = (connection_t*)t_malloc(sizeof(connection_t));
    if (!this) {
        return this;
    }
    memset(this, 0x00, sizeof(connection_t));
    this->fi = fi;
    this->fo = fo;
    this->status = CONN_RESET;
    this->retries = retries;
    return this;
}


void connection_destroy (connection_t* instance) {
    if (instance) {
        t_free(instance);
    }
}


int connection_receivepkt (connection_t* c, int retries) {
    int rc;

    while (retries) {
        if (watch_read_f(fs, c->fi, 2000) > 0) {
            break;
        }
        retries--;
        if (!retries) {
            return 0;
        }
    }

    rc = read_f_all(fs, c->fi, (char*)&(c->remote.hdr), sizeof(netpkthdr_t));
    if (rc != sizeof(netpkthdr_t)) {
        return 0;
    }

    int payload = c->remote.hdr.payload_len;
    if (payload) {
        rc = read_f_all(fs, c->fi, (char*)&(c->remote.payload), payload);
        if (rc != payload) {
            return 0;
        }
    }

    return 1;
}


int connection_sync_ack (connection_t* c) {
    return ((c->remote.hdr.flags & PKT_FLAG_ACK) &&
            (c->remote.hdr.acknum == c->lcl.hdr.seqnum));
}


int connection_send_single_ack (connection_t* c) {
    c->lcl.hdr.seqnum += 1;
    c->lcl.hdr.acknum = c->remote.hdr.seqnum;
    c->lcl.hdr.flags = (PKT_FLAG_ACK);
    c->lcl.hdr.payload_len = 0;
    int len = sizeof(netpkthdr_t) + c->lcl.hdr.payload_len;
    return  (write_f_all(fs, c->fo, (char*)&(c->lcl), len) == len);
}


int connection_sendpkt_till_ack (connection_t* c) {

    int retries = c->retries;
    c->lcl.hdr.seqnum += 1;
    do {
        int len = sizeof(netpkthdr_t) + c->lcl.hdr.payload_len;
        if (write_f_all(fs, c->fo, (char*)&(c->lcl), len) != len) {
            return 0;
        }
        if (connection_receivepkt(c, c->retries)) {
            if (connection_sync_ack(c)) {
                break;
            }
        }
        retries--;
        if (!retries) {
            return 0;
        }
    } while (retries);

    return 1;
}


int connection_statemachine (connection_t* c) {
    int rc = 0;
    switch (c->status) {
      case CONN_RESET: // Listen -> Check if this is an initiation
        if (c->remote.hdr.flags & PKT_FLAG_SYN) {
            c->lcl.hdr.acknum = c->remote.hdr.seqnum;
            c->lcl.hdr.flags = PKT_FLAG_ACK | PKT_FLAG_SYN;
            c->lcl.hdr.payload_len = 0;
            if (!connection_sendpkt_till_ack(c)) {
                break;
            }
            console_printf("[%s], established", __FUNCTION__);
            c->status = CONN_ESTABLISHED;
            rc = 1;
        }
      break;
      case CONN_SYN:  // Initiate
        if (c->remote.hdr.flags & PKT_FLAG_SYN) {
            c->status = CONN_ESTABLISHED;
            console_printf("[%s], established, sending ack", __FUNCTION__);
            connection_send_single_ack(c);
            rc = 1;
        }
      break;
      default: break;
    }
    return rc;
}


int connection_initiate (connection_t* c) {

    if (c->status != CONN_RESET) {
        return 0;
    }

    c->lcl.hdr.flags = (PKT_FLAG_SYN);
    c->lcl.hdr.payload_len = 0;

    if (!connection_sendpkt_till_ack(c)) {
        return 0;
    }
    console_printf("[%s], send init", __FUNCTION__);

    c->status = CONN_SYN;
    if (!connection_statemachine(c)) {
        c->status = CONN_RESET;
        return 0;
    }

    return 1;
}


int connection_listen (connection_t* c) {

    if (c->status != CONN_RESET) {
        return 0;
    }

    console_printf("[%s], listen..", __FUNCTION__);
    if (!connection_receivepkt(c, 0)) {
        return 0;
    }
    console_printf("[%s], init received", __FUNCTION__);

    return connection_statemachine(c);
}



