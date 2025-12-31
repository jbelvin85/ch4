#define STB_VORBIS_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include "stb_vorbis.h"

/* Placeholder stub that currently does not decode OGG; returns 0 on failure. */
int stb_vorbis_decode_filename(const char *filename, int *channels, int *sample_rate, short **output){
    (void)filename; (void)channels; (void)sample_rate; (void)output;
    return 0;
}
