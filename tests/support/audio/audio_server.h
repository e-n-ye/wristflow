#ifndef TEST_AUDIO_SERVER_H
#define TEST_AUDIO_SERVER_H

#include <stdint.h>

enum { AUDIO_TYPE_ALARM, AUDIO_TX, AUDIO_DEVICE_SPEAKER };
typedef void *audio_client_t;
typedef struct {
    uint32_t write_bits_per_sample, write_channnel_num, write_samplerate, write_cache_size;
} audio_parameter_t;
audio_client_t audio_open2(int, int, audio_parameter_t *, void *, void *, int);
int audio_server_set_private_volume(int, uint8_t);
int audio_write(audio_client_t, uint8_t *, uint32_t);
int audio_close(audio_client_t);

#endif
