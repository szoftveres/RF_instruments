#include "pcmstream.h"
#include "../os/globals.h"
#include "dsp_func.h"
#include "../os/integer_maths.h"
#include "../os/keyword.h"
#include "../os/hal_plat.h" // t_malloc, t_free

#include <string.h>

char* name_expected = "Filename expected\n";
char* expr_expected = "Expression expected\n";

int wav_read_header (fs_broker_t* fs, int fd, int* samplerate, int* channels, int* bytespersample, int* samples) {
	riff_header_t riff;

	if (read_f_all(fs, fd, (char*)&riff, sizeof(riff_header_t)) < (int)sizeof(riff_header_t)) {
		printf_f(STDERR, "read fail\n");
		return 0;
	}

	if (memcmp(riff.riff_header, "RIFF", 4)) {
		printf_f(STDERR, "RIFF header\n");
		return 0;
	}
	if (memcmp(riff.wave.wave_header, "WAVE", 4)) {
		printf_f(STDERR, "WAVE header\n");
		return 0;
	}
	if (memcmp(riff.wave.fmt_header, "fmt ", 4)) {
		printf_f(STDERR, "fmt header\n");
		return 0;
	}
	if (riff.wave.fmt_chunk_size != 16) {
		printf_f(STDERR, "chunk size:%i\n", riff.wave.fmt_chunk_size);
		return 0;
	}
	if (riff.wave.audio_format != 1) {
		printf_f(STDERR, "audio format:%i\n", riff.wave.audio_format);
		return 0;
	}

	*samplerate = riff.wave.sample_rate;
	*channels = riff.wave.num_channels;
	*bytespersample = riff.wave.sample_alignment;
	*samples = riff.wave.data_bytes / riff.wave.sample_alignment;

	return 1;
}


int wav_write_header (fs_broker_t* fs, int fd, int samplerate, int channels, int bytespersample, int samples) {
	riff_header_t riff;

	memcpy(riff.riff_header, "RIFF", 4);
	riff.wav_size = (bytespersample * samples) + sizeof(wave_header_t);

	memcpy(riff.wave.wave_header, "WAVE", 4);

	memcpy(riff.wave.fmt_header, "fmt ", 4);
	riff.wave.fmt_chunk_size = 16;
	riff.wave.audio_format = 1;
	riff.wave.num_channels = channels;
	riff.wave.sample_rate = samplerate;
	riff.wave.byte_rate = bytespersample * samplerate;
	riff.wave.sample_alignment = bytespersample;
	riff.wave.bit_depth = (bytespersample / channels) * 8;

	memcpy(riff.wave.data_header, "data", 4);
	riff.wave.data_bytes = bytespersample * samples;

	if (write_f_all(fs, fd, (char*)&riff, sizeof(riff_header_t)) < 0) {
		printf_f(STDERR, "write fail\n");
		return 0;
	}

	return 1;
}

/* ========================*/
/* PCM audio WAV file sink */


typedef struct wavsink_context_s {
	uint16_t samplerate;
	fs_broker_t *fs;
	int fd;
	int samples;
	fifo_t* in_stream;
} wavsink_context_t;


task_rc_t wavsink_task (void* context) {
	uint16_t sample;
	wavsink_context_t *c = (wavsink_context_t*)context;

	if (!c->in_stream->writers) {
		return TASK_RC_END;
	}

	if (fifo_pop(c->in_stream, &sample)) {
		int16_t fmt_sample = (int16_t)(((int)sample) - 32768);
		if (!c->samplerate) {
			c->samplerate = sample;
			return TASK_RC_YIELD;
		}
		write_f_all(c->fs, c->fd, (char*)&fmt_sample, sizeof(int16_t));
		c->samples += 1;
	}

	return TASK_RC_YIELD;
}


void wavsink_celanup (void* context) {
	wavsink_context_t *c = (wavsink_context_t*)context;
	c->in_stream->readers--;
	rewind_f(c->fs, c->fd);
	wav_write_header(c->fs, c->fd, (int)c->samplerate, 1, 2, c->samples);
	close_f(c->fs, c->fd);
	t_free(context);
}


int wavsink_setup (fifo_t* in_stream, int fd) {
	if (!in_stream) {
		close_f(fs, fd);
		return 0;
	}
	wavsink_context_t* context = (wavsink_context_t*)t_malloc(sizeof(wavsink_context_t));
	context->in_stream = in_stream;
	context->in_stream->readers++;
	context->samplerate = 0;
	context->samples = 0;
	context->fs = fs;
	context->fd = fd;

	wav_write_header(context->fs, context->fd, (int)context->samplerate, 1, 2, context->samples);

	scheduler_install_task(scheduler, wavsink_task, wavsink_celanup, context);

	return 1;
}


/* ==========================*/
/* PCM audio DAC output sink */

typedef struct pcmsnk_context_s {

	int fs;
	int pending_sample;
	uint16_t pcmsample;
	fifo_t* in_stream;
	fifo_t* out_stream;

	task_rc_t (*consumer_fn) (void*, uint16_t);
	task_rc_t (*producer_fn) (void*, uint16_t*);
	void (*cleanup) (void*);
	void* function_context;
} pcmsnk_context_t;



/* ============================= */
/* Generic decimating FIR filter */

typedef struct firstream_context_s {
	int stuck_sample;
	uint16_t sample;

	int *buf;
	int bp;

	int *tap;
	int taps;
	int norm; // sum of taps, for normalization

	int dec; // decimation factor

	uint16_t samplerate;
	fifo_t* in_stream;
	fifo_t* out_stream;
} firstream_context_t;



task_rc_t firstream_task (void* context) {
	firstream_context_t *c = (firstream_context_t*)context;

	if (c->stuck_sample) {
		if (!c->out_stream->readers) {
			return TASK_RC_END;
		}
		if (!fifo_push(c->out_stream, &(c->sample))) {
			return TASK_RC_YIELD;
		}
		c->stuck_sample = 0;
	}

	if (!c->in_stream->writers) {
		if (!fifo_isempty(c->out_stream)) {
			return TASK_RC_YIELD; // Wait for all the samples to go out
		}
		return TASK_RC_END;
	}

	if (fifo_pop(c->in_stream, &(c->sample))) {
		if (!c->samplerate) {
			c->samplerate = c->sample;
			c->sample /= c->dec;
			c->bp = 0;
			c->stuck_sample = 1; // Communicating the output sample rate
			return TASK_RC_AGAIN;
		}

		int sample = ((int)c->sample) - 32768; // back to signed int

		c->buf[c->bp++] = sample;
		if (c->bp < c->taps) {
			return TASK_RC_AGAIN;
		}
		sample = fir_work(c->buf, c->tap, c->taps, c->dec) / c->norm;
		c->bp -= c->dec;

		c->sample = (uint16_t)(sample + 32768); // back to unsigned int

		if (!c->out_stream->readers) {
			return TASK_RC_END;
		}
		if (fifo_push(c->out_stream, &(c->sample))) {
			return TASK_RC_AGAIN;
		}
		c->stuck_sample = 1;
	}

	return TASK_RC_YIELD;
}


void firstream_celanup (void* context) {
	firstream_context_t *c = (firstream_context_t*)context;
	c->in_stream->readers--;
	c->out_stream->writers--;
	t_free(c->buf);
	t_free(c->tap);
	t_free(c);
}


int decfir_setup (fifo_t* in_stream, fifo_t* out_stream, int n, int bf) {
	if (!in_stream || !out_stream) {
		return 0;
	}
	firstream_context_t* context = (firstream_context_t*)t_malloc(sizeof(firstream_context_t));
	context->stuck_sample = 0;
	context->in_stream = in_stream;
	context->in_stream->readers++;
	context->out_stream = out_stream;
	context->out_stream->writers++;
	context->samplerate = 0;

	context->dec = n;
	context->taps = fir_ntaps(n, bf);
    context->tap = fir_create_taps(n, bf);
	context->norm = fir_normf(context->tap, context->taps);
	printf_f(STDERR, "df: taps=%i\n", context->taps);

	context->buf = (int*)t_malloc(context->taps * sizeof(int));
	memset(context->buf, 0x00, context->taps * sizeof(int));

	scheduler_install_task(scheduler, firstream_task, firstream_celanup, context);

	return 1;
}


/* ====================*/
/* PCM audio NULL sink */


typedef struct nullsink_context_s {
	int samples;
	uint16_t samplerate;
	fifo_t* in_stream;
	uint16_t min;
	uint16_t max;
} nullsink_context_t;


task_rc_t nullsink_task (void* context) {
	uint16_t sample;
	nullsink_context_t *c = (nullsink_context_t*)context;

	if (!c->in_stream->writers) {
		return TASK_RC_END;
	}

	if (fifo_pop(c->in_stream, &sample)) {
		if (!c->samplerate) {
			c->samplerate = sample;
			return TASK_RC_YIELD;
		}
		c->samples += 1;
		if (sample < c->min) {
			c->min = sample;
		}
		if (sample > c->max) {
			c->max = sample;
		}
	}

	return TASK_RC_YIELD;
}


void nullsink_celanup (void* context) {
	nullsink_context_t *c = (nullsink_context_t*)context;
	c->in_stream->readers--;
	int ampl = (c->max - c->min) / 10;
	int pwr = ampl * ampl;
	printf_f(STDERR, "fs:%i samples:%i, min:%i, max:%i, peak:-%idB\n",
			         c->samplerate, c->samples, c->min, c->max, ampldb(pwr, 42949673) / 2);
	t_free(context);
}


int nullsink_setup (fifo_t* in_stream) {
	if (!in_stream) {
		return 0;
	}
	nullsink_context_t* context = (nullsink_context_t*)t_malloc(sizeof(nullsink_context_t));
	context->in_stream = in_stream;
	context->in_stream->readers++;
	context->samplerate = 0;
	context->samples = 0;
	context->min = 65535;
	context->max = 0;

	scheduler_install_task(scheduler, nullsink_task, nullsink_celanup, context);

	return 1;
}

/* ====================*/
/* Freq sink */

typedef struct freqsink_context_s {
	int samples;
	int samples2;
	int fc;
	int i;
	int q;
	dds_t *mixer;
	uint16_t samplerate;
	fifo_t* in_stream;
	uint16_t min;
	uint16_t max;
} freqsink_context_t;


task_rc_t freqsink_task (void* context) {
	uint16_t sample;
	freqsink_context_t *c = (freqsink_context_t*)context;

	if (!c->in_stream->writers) {
		return TASK_RC_END;
	}

	if (c->samples <= 0) {
		return TASK_RC_END;
	}

	if (fifo_pop(c->in_stream, &sample)) {
		int i_a;
		int q_a;

		if (!c->samplerate) {
			c->samplerate = sample;
			c->mixer = dds_create((int)(c->samplerate), c->fc, sinewave);
			return TASK_RC_YIELD;
		}

		c->samples -= 1;
		if (sample < c->min) {
			c->min = sample;
		}
		if (sample > c->max) {
			c->max = sample;
		}

		dds_next_sample(c->mixer, &i_a, &q_a);

		int wsample = (int)sample * raised_cos_window(c->samples, c->samples2) / MAGNITUDE_CONST;

		c->i += wsample * i_a / MAGNITUDE_CONST;
		c->q += wsample * q_a / MAGNITUDE_CONST;

	}

	return TASK_RC_YIELD;
}


void freqsink_celanup (void* context) {
	freqsink_context_t *c = (freqsink_context_t*)context;
	int pwr;
	if (c->mixer) {
		dds_destroy(c->mixer);
	}
	c->in_stream->readers--;
	c->i /= c->samples2;
	c->q /= c->samples2;

	pwr = ((c->i * c->i) + (c->q * c->q)) / 100;
	printf_f(STDERR, "fs:%i min:%i, max:%i, i:%d, q:%d, -%ddB\n",
			         c->samplerate, c->min, c->max, c->i, c->q, ampldb(pwr, 1073741824/100) / 2);
	t_free(context);
}


int freqsink_setup (fifo_t* in_stream, int fc, int samples) {
	if (!in_stream) {
		return 0;
	}
	freqsink_context_t* context = (freqsink_context_t*)t_malloc(sizeof(freqsink_context_t));
	context->in_stream = in_stream;
	context->in_stream->readers++;
	context->samplerate = 0;
	context->samples = samples;
	context->samples2 = samples;
	context->min = 65535;
	context->max = 0;
	context->mixer = NULL;
	context->fc = fc;
	context->i = 0;
	context->q = 0;

	scheduler_install_task(scheduler, freqsink_task, freqsink_celanup, context);

	return 1;
}


/* ========================== */
/* Generic PCM audio source */

typedef struct pcmsrc_context_s {

	int fs_in;
	int fs_out;
	int pending_sample_out;
	int pending_sample_in;
	uint16_t sample_in;
	uint16_t sample_out;
	fifo_t* in_stream;
	fifo_t* out_stream;

	task_rc_t (*consumer_fn) (void*, uint16_t);
	task_rc_t (*producer_fn) (void*, uint16_t*);
	void (*cleanup) (void*);
	void* function_context;
} pcmsrc_context_t;



task_rc_t pcmsrc_task_flush_out (pcmsrc_context_t* c) {
	if (!c->out_stream) {
		return TASK_RC_END;
	}
	if (!c->out_stream->readers) {
		return TASK_RC_END;
	}
	if (!fifo_isempty(c->out_stream)) {
		return TASK_RC_YIELD; // Wait for all the samples to go out
	}
	return TASK_RC_END;
}


task_rc_t pcmsrc_task (void* context) {
	task_rc_t worker_rc;
	pcmsrc_context_t *c = (pcmsrc_context_t*)context;


	while (c->in_stream && c->consumer_fn) {
		if (c->pending_sample_in) {
			if (!c->fs_in) {
				c->fs_in = (int)c->sample_in;
				c->pending_sample_in = 0;
				continue; // The first incoming data is the sample rate
			}
			worker_rc = c->consumer_fn(c->function_context, c->sample_in);
			if (worker_rc == TASK_RC_END) {
				return pcmsrc_task_flush_out(c); // Done, flush the output and exit
			}
			if (worker_rc == TASK_RC_YIELD) {
				break;  // Could not consume/process the sample, let's try to push out
			}
			c->pending_sample_in = 0;
		}
		if (!fifo_pop(c->in_stream, &(c->sample_in))) {
			break;  // Could not pull in new sample, let's try to push out
		}
		c->pending_sample_in = 1;
	}

	while (c->out_stream && c->producer_fn) {
		if (c->pending_sample_out) {
			if (!c->out_stream->readers) {
				break; // Reader detached, exit
			}
			if (!fifo_push(c->out_stream, &(c->sample_out))) {
				return TASK_RC_YIELD; // output full, maybe next time
			}
			c->pending_sample_out = 0; // sample went out successfully
		}
		worker_rc = c->producer_fn(c->function_context, &(c->sample_out));
		if (worker_rc == TASK_RC_END) {
			break; // Done, flush the output and exit
		}
		if (worker_rc == TASK_RC_YIELD) { // no new sample
			return TASK_RC_YIELD;
		}
		c->pending_sample_out = 1; // Send the new sample out at the next cycle
	}

	return pcmsrc_task_flush_out(c);
}


void pcmsrc_celanup (void* context) {
	pcmsrc_context_t *c = (pcmsrc_context_t*)context;
	if (c->in_stream) {
		c->in_stream->readers--;
	}
	if (c->out_stream) {
		c->out_stream->writers--;
	}
	if (c->function_context) {
		if (c->cleanup) {
			c->cleanup(c->function_context);
		}
		t_free(c->function_context);
	}
	t_free(context);
}


int pcmsrc_setup (fifo_t* out_stream, int fs, task_rc_t (*fn) (void*, uint16_t*), void (*cleanup) (void*), void* function_context) {
	if (!out_stream) {
		return 0;
	}

	pcmsrc_context_t* context = (pcmsrc_context_t*)t_malloc(sizeof(pcmsrc_context_t));
	if (!context) {
		// XXX error msg, cleanup
		return 0;
	}

	context->pending_sample_in = 0;
	context->pending_sample_out = 0;
	context->fs_out = fs;

	context->in_stream = NULL;
	context->consumer_fn = NULL;

	context->out_stream = out_stream;
	context->out_stream->writers++;
	context->producer_fn = fn;

	context->cleanup = cleanup;
	context->function_context = function_context;

	uint16_t u16samplerate = (uint16_t)fs;
	fifo_push(context->out_stream, &u16samplerate);

	scheduler_install_task(scheduler, pcmsrc_task, pcmsrc_celanup, context);

	return 1;
}




int cmd_wavfilesnk (cmd_context_s* ctxt) {
	int fd;

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_STR) {
		printf_f(STDERR, name_expected);
		return 0;
	}

	fd = open_f(fs, ctxt->params->str, FS_O_CREAT | FS_O_TRUNC);
	obj_consume(&(ctxt->params));
	if (fd < 0) {
		printf_f(STDERR, "open fail\n");
		return 0;
	}

	return wavsink_setup(ctxt->in, fd);
}


int cmd_nullsink (cmd_context_s* ctxt) {
	return nullsink_setup(ctxt->in);
}

int cmd_decfir (cmd_context_s* ctxt) {
	int dec;
	int bf = 1;

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "dec needed\n");
		return 0;
	}
	dec = ctxt->params->n;
	obj_consume(&(ctxt->params));

	if ((dec < 2) || (dec > 64)) {
		printf_f(STDERR, "dec out of range %i\n", dec);
		return 0;
	}
	if (get_data_obj_type(ctxt->params) == OBJ_TYPE_NUM) {
		bf = ctxt->params->n;
		obj_consume(&(ctxt->params));
	}

	if ((bf < 1) || ((bf * dec) > 1024)) {
		printf_f(STDERR, "bf out of range %i\n", bf);
		return 0;
	}
	return decfir_setup(ctxt->in, ctxt->out, dec, bf);
}


/*-----------------------------------------*/

typedef struct noise_pcm_src_s {
	int samples;
} noise_pcm_src_t;


task_rc_t noise_sample_producer (void* c, uint16_t* sample_out) {
	noise_pcm_src_t *lc = (noise_pcm_src_t*)c;
	if (!(lc->samples)) {
		return TASK_RC_END;
	}
	lc->samples -= 1;
	*sample_out = (uint16_t)(rnd_getter() % 65536);
	return TASK_RC_AGAIN;
}


int cmd_noise (cmd_context_s* ctxt) {
	int fs;
	int samples;
	noise_pcm_src_t* c;

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "fs needed\n");
		return 0;
	}
	fs = ctxt->params->n;
	obj_consume(&(ctxt->params));

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "samples needed\n");
		return 0;
	}
	samples = ctxt->params->n;
	obj_consume(&(ctxt->params));

	c = (noise_pcm_src_t*)t_malloc(sizeof(noise_pcm_src_t));
	if (!c) {
		return 0;
	}
	c->samples = samples;
	return pcmsrc_setup(ctxt->out, fs, noise_sample_producer, NULL, c);
}

/*-----------------------------------------*/

typedef struct sine_pcm_src_s {
	int samples;
	dds_t *dds;
} sine_pcm_src_t;


task_rc_t sine_sample_producer (void* c, uint16_t* sample_out) {
	sine_pcm_src_t *lc = (sine_pcm_src_t*)c;
	int i;
	int q;
	if (!(lc->samples)) {
		return TASK_RC_END;
	}
	lc->samples -= 1;
	dds_next_sample(lc->dds, &i, &q);
	i *= (32768 / MAGNITUDE_CONST);
	i += 32768;
	*sample_out = (uint16_t)i;
	return TASK_RC_AGAIN;
}

void sine_producer_cleanup (void* c)  {
	sine_pcm_src_t *lc = (sine_pcm_src_t*)c;
	dds_destroy(lc->dds);
}

int cmd_cwsrc (cmd_context_s* ctxt) {
	int fs;
	int fc;
	int samples;
	sine_pcm_src_t* c;

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "fs needed\n");
		return 0;
	}
	fs = ctxt->params->n;
	obj_consume(&(ctxt->params));

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "frequency needed\n");
		return 0;
	}
	fc = ctxt->params->n;
	obj_consume(&(ctxt->params));

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "samples needed\n");
		return 0;
	}
	samples = ctxt->params->n;
	obj_consume(&(ctxt->params));

	c = (sine_pcm_src_t*)t_malloc(sizeof(sine_pcm_src_t));
	if (!c) {
		return 0;
	}
	c->samples = samples;
	c->dds = dds_create(fs,fc, sinewave); // Check is done in the worker
	return pcmsrc_setup(ctxt->out, fs, sine_sample_producer, sine_producer_cleanup, c);
}

/*-----------------------------------------*/

typedef struct wavsrc_context_s {
	fs_broker_t* fs;
	int fd;
	int samples;
	int channels;
	int bytespersample;
} wavsrc_context_t;


task_rc_t wav_pcm_producer (void* c, uint16_t* sample_out)  {
	uint32_t sample; // should be sufficient
	wavsrc_context_t *lc = (wavsrc_context_t*)c;

	if (!lc->samples) {
		return TASK_RC_END;
	}
	void *channel_within_sample = &sample;
	int final_sample = 0;
	int bytesperchannelsample = lc->bytespersample / lc->channels;

	if (read_f_all(lc->fs, lc->fd, (char*)&sample, lc->bytespersample) < lc->bytespersample) {
		//printf_f(ctxt->ferr, "read fail\n");
		return TASK_RC_END;
	}
	lc->samples -=1;

	for (int ct = 0; ct != lc->channels; ct++) {
		switch (bytesperchannelsample) {
		case 1:
			final_sample += (int)*((int8_t*)channel_within_sample);
			channel_within_sample += sizeof(int8_t);
			break;
		case 2:
			final_sample += (int)*((int16_t*)channel_within_sample);
			channel_within_sample += sizeof(int16_t);
			break;
		default:
			//printf_f(ctxt->ferr, "invalid bpcs %i\n", bytesperchannelsample);
			return TASK_RC_END;
		}
	}

	switch (bytesperchannelsample) {
	case 1:
		final_sample *= 256; // 8 bit >> 16 bit
		break;
	}
	final_sample /= lc->channels;

	*sample_out = (uint16_t)(final_sample + 32768); // signed -> unsigned
	return TASK_RC_AGAIN;
}


void wav_pcm_producer_cleanup (void* c)  {
	wavsrc_context_t *lc = (wavsrc_context_t*)c;
	close_f(lc->fs, lc->fd);
}


int cmd_wavfilesrc (cmd_context_s* ctxt) {
	int fd;
	int samplerate;

	if (!ctxt->out) {
		return 0;
	}

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_STR) {
		printf_f(STDERR, name_expected);
		return 0;
	}

	fd = open_f(fs, ctxt->params->str, FS_O_READONLY);
	obj_consume(&(ctxt->params));
	if (fd < 0) {
		printf_f(STDERR, "open fail\n");
		return 0;
	}

	wavsrc_context_t* c = (wavsrc_context_t*)t_malloc(sizeof(wavsrc_context_t));
	if (!c) {
		close_f(fs, fd);
		return 0;
	}
	c->fs = fs;
	c->fd = fd;

	wav_read_header(c->fs, c->fd, &samplerate, &(c->channels), &(c->bytespersample), &(c->samples));
	int time = c->samples / samplerate;

	printf_f(STDERR, "fs:%i, ch:%i, bits:%i, samples:%i, length: %i:%02i\n",
			samplerate, c->channels, 8 * (c->bytespersample / c->channels), c->samples, time / 60, time % 60);

	if (c->bytespersample > (int)sizeof(uint32_t)) {
		printf_f(STDERR, "unsupported bps:%i\n", c->bytespersample);
		wav_pcm_producer_cleanup(c);
		t_free(c);
		return 0;
	}

	return pcmsrc_setup(ctxt->out, samplerate, wav_pcm_producer, wav_pcm_producer_cleanup, c);
}


int cmd_freqsink (cmd_context_s* ctxt) {
	int fc;
	int samples;

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "fc needed\n");
		return 0;
	}
	fc = ctxt->params->n;
	obj_consume(&(ctxt->params));

	if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
		printf_f(STDERR, "samples needed\n");
		return 0;
	}
	samples = ctxt->params->n;
	obj_consume(&(ctxt->params));

	return freqsink_setup(ctxt->in, fc, samples);
}


int sine_func (cmd_context_s* ctxt) {
    int n;
    int samples;

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, expr_expected);
        return 0;
    }
    n = ctxt->params->n;
    obj_consume(&(ctxt->params));

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, expr_expected);
        return 0;
    }
    samples = ctxt->params->n;
    obj_consume(&(ctxt->params));

    obj_add_num(&(ctxt->ret), sin_func(n, samples));
    return 1;
}

int cosine_func (cmd_context_s* ctxt) {
    int n;
    int samples;

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, expr_expected);
        return 0;
    }
    n = ctxt->params->n;
    obj_consume(&(ctxt->params));

    if (get_data_obj_type(ctxt->params) != OBJ_TYPE_NUM) {
        printf_f(STDERR, expr_expected);
        return 0;
    }
    samples = ctxt->params->n;
    obj_consume(&(ctxt->params));

    obj_add_num(&(ctxt->ret), cos_func(n, samples));
    return 1;
}




void pcmstream_cmds_setup (void) {
    // Some utils ==============================
    keyword_add("sin", "(n, cycles)", sine_func);
    keyword_add("cos", "(n, cycles)", cosine_func);

    // DSP chain ===============================
    keyword_add("noise", "[fs] [samples]->", cmd_noise);
    keyword_add("cwsrc", "[fs] [freq] [samples]->", cmd_cwsrc);
    keyword_add("nullsnk", "->NULL", cmd_nullsink);
    keyword_add("freqsnk", "[fc] [samples]->NULL", cmd_freqsink);
    keyword_add("df", "->decimating filter [n] <[bf]>->", cmd_decfir);
    keyword_add("wavfilesnk", "\"file\" ->WAV", cmd_wavfilesnk);
    keyword_add("wavfilesrc", "\"file\" WAV->", cmd_wavfilesrc);
}

