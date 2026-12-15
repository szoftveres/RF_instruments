#include "instances.h"
#include "os/globals.h"  // config instance
#include "os/keyword.h"  // cmd_params_t
#include "os/hal_plat.h" // malloc free
#include "cpuutils.h" // malloc free

static const char* not_a_number = "Not a number\n";

int in_func (cmd_context_s* ctxt) {
    int addr;

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, not_a_number);
        return 0;
    }
    addr = ctxt->params->n;
    obj_consume(&(ctxt->params));

    obj_add_num(&(ctxt->ret), inb(addr));
    return 1;
}


int out_func (cmd_context_s* ctxt) {
    int addr;
    int b;

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, not_a_number);
        return 0;
    }
    addr = ctxt->params->n;
    obj_consume(&(ctxt->params));

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, not_a_number);
        return 0;
    }
    b = ctxt->params->n;
    obj_consume(&(ctxt->params));

    outb(addr, b);
    return 1;
}


int setup_persona_commands (void) {
    keyword_add("in", "(addr) - peek", in_func);
	keyword_add("out", "<addr> <data> - poke", out_func);
	return 0;
}

