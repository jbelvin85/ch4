#pragma once
/* Minimal stb_vorbis declaration subset for decode_filename API. */
#ifdef __cplusplus
extern "C" {
#endif
int stb_vorbis_decode_filename(const char *filename, int *channels, int *sample_rate, short **output);
#ifdef __cplusplus
}
#endif
