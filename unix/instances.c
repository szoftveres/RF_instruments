#include "adcdac.h"
#include "instances.h"
#include "os/globals.h"  // config instance
#include "os/keyword.h"  // cmd_params_t
#include <string.h> // memcpy
#include <stdio.h> // EOF
#include "os/hal_plat.h" // malloc free
#include "pcmstream/modem.h" // modem

//static const char* invalid_val = "Invalid value \'%i\'\n";
static const char* name_expected = "Name expected\n";


int cmd_dacsink (cmd_context_s* ctxt) {
	return dacsink_setup(ctxt->in);
}


int cmd_adcsrc (cmd_context_s* ctxt) {
    int fs;
    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, "fs needed\n");
        return 0;
    }
    fs = ctxt->params->n;
    obj_consume(&(ctxt->params));

    return adcsrc_setup(ctxt->out, fs);
}



int cmd_ofdm_tx (cmd_context_s* ctxt) {
    ofdm_pkt_t p;

    char* data[] = {"Kellemes es Boldog Karacsonyt kivan onnek a Vodafone",
                    "Best CRC Polynomials are not always the best",
                    "Here at Hackaday we love floppy disks.",
                    "====----====----====----====----"

                    };

    while (1) {
        int n = 0;
        for (int i = 0; i != 4; i++) {
            ofdm_packetize(&p, data[i], strlen(data[i])+1);
            n += strlen(data[i])+1;
            ofdm_txpkt(&p);
        }
        printf_f(STDERR, "%i bytes\n", n);
    }
    return 1;
}


int cmd_ofdm_rx (cmd_context_s* ctxt) {
    ofdm_pkt_t p;
    int level;
    char* data;

    while (1) {
        memset(&p, 0x00, sizeof(ofdm_pkt_t));
        if (ofdm_rxpkt(&p, &level) < 0) {
            continue;
        }
        if (ofdm_depacketize(&p, (void**)&data) >= 0) {
        	printf_f(STDOUT, "%s, level:%i\n", data, level);
            break;
        }
    }

    return 1;
}



int cmd_bpsk_tx (cmd_context_s* ctxt) {
    bpsk_pkt_t p;

    char* data[] = {"Kellemes es Boldog Karacsonyt kivan onnek a Vodafone",
                    "Best CRC Polynomials are not always the best",
                    "Here at Hackaday we love floppy disks.",
                    "====----====----====----====----"

                    };

    while (1) {
        int n = 0;
        for (int i = 0; i != 4; i++) {
            bpsk_packetize(&p, data[i], strlen(data[i])+1);
            n += strlen(data[i])+1;
            bpsk_txpkt(&p);
        }
        printf_f(STDERR, "%i bytes\n", n);
    }

    return 1;
}

int cmd_bpsk_rx (cmd_context_s* ctxt) {
    bpsk_pkt_t p;
    char* data;
    int level;

    while (1) {
        memset(&p, 0x00, sizeof(ofdm_pkt_t));
        if (bpsk_rxpkt(&p, &level) < 0) {
            continue;
        }
        if (bpsk_depacketize(&p, (void**)&data) >= 0) {
        	printf_f(STDOUT, "%s, level:%i\n", data, level);
            break;
        }
    }

    return 1;
}


int cmd_grptest (cmd_context_s* ctxt) {
    obj_add_num(&(ctxt->ret), 1);
    obj_add_str(&(ctxt->ret), "two");
    obj_add_num(&(ctxt->ret), 3);
    return 1;
}

#include "os/connection.h"  // cmd_params_t


int cmd_init (cmd_context_s* ctxt) {
    int fdin;
    int fdout;

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_STR) {
        printf_f(STDERR, name_expected);
        return 0;
    }

    fdout = open_f(fs, ctxt->params->str, 0);
    obj_consume(&(ctxt->params));
    if (fdout < 0) {
        printf_f(STDERR, "src open fail\n");
        return 0;
    }

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_STR) {
        printf_f(STDERR, name_expected);
        close_f(fs, fdout);
        return 0;
    }

    fdin = open_f(fs, ctxt->params->str, 0);
    obj_consume(&(ctxt->params));

    if (fdin < 0) {
        printf_f(STDERR, "dst open fail\n");
        close_f(fs, fdin);
        return 0;
    }

    connection_t* c = connection_create(fdin, fdout, 5);

    int rc = connection_initiate(c);

    connection_destroy(c);

    close_f(fs, fdout);
    close_f(fs, fdin);
    return rc;
}



int cmd_listen (cmd_context_s* ctxt) {
    int fdin;
    int fdout;

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_STR) {
        printf_f(STDERR, name_expected);
        return 0;
    }

    fdin = open_f(fs, ctxt->params->str, 0);
    obj_consume(&(ctxt->params));
    if (fdin < 0) {
        printf_f(STDERR, "src open fail\n");
        return 0;
    }

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_STR) {
        printf_f(STDERR, name_expected);
        close_f(fs, fdin);
        return 0;
    }

    fdout = open_f(fs, ctxt->params->str, 0);
    obj_consume(&(ctxt->params));

    if (fdout < 0) {
        printf_f(STDERR, "dst open fail\n");
        close_f(fs, fdout);
        return 0;
    }

    printf_f(STDERR, "here\n");
    connection_t* c = connection_create(fdin, fdout, 5);

    int rc = connection_listen(c);

    connection_destroy(c);

    close_f(fs, fdout);
    close_f(fs, fdin);
    return rc;
}

int setup_persona_commands (void) {

	keyword_add("listen", "\"in\", \"out\"", cmd_listen);
	keyword_add("init", "\"out\", \"in\"", cmd_init);


	keyword_add("grptest", "- test", cmd_grptest);
	keyword_add("brx", "- test", cmd_bpsk_rx);
	keyword_add("btx", "- test", cmd_bpsk_tx);
	keyword_add("orx", "- test", cmd_ofdm_rx);
	keyword_add("otx", "- test", cmd_ofdm_tx);
	keyword_add("dacsnk", "->DAC", cmd_dacsink);
	keyword_add("adcsrc", "ADC [fs]->", cmd_adcsrc);

	return 0;
}

