/* Minimal header-only kissfft (real FFT) adapted for this project. Public domain-ish. */
#ifndef KISSFFT_H
#define KISSFFT_H
#include <math.h>
#include <stdlib.h>

typedef struct { float r; float i; } kiss_fft_cpx;
typedef struct {
    int nfft;
    kiss_fft_cpx *twiddles;
} kiss_fft_cfg;

static kiss_fft_cfg* kiss_fft_alloc(int nfft) {
    kiss_fft_cfg* cfg = (kiss_fft_cfg*)malloc(sizeof(kiss_fft_cfg));
    cfg->nfft = nfft;
    cfg->twiddles = (kiss_fft_cpx*)malloc(sizeof(kiss_fft_cpx)*nfft);
    for(int i=0;i<nfft;i++){
        double phase = -2*M_PI*i/nfft;
        cfg->twiddles[i].r = (float)cos(phase);
        cfg->twiddles[i].i = (float)sin(phase);
    }
    return cfg;
}
static void kiss_fft_free(kiss_fft_cfg* cfg){
    if(!cfg) return;
    free(cfg->twiddles);
    free(cfg);
}
static void kiss_fft_stride(kiss_fft_cfg* cfg,const kiss_fft_cpx* fin,kiss_fft_cpx* fout,int stride){
    int n = cfg->nfft;
    if(n==1){ *fout=*fin; return; }
    int m = n/2;
    kiss_fft_stride(cfg,fin,fout,stride*2);
    kiss_fft_stride(cfg,fin+stride,fout+m,stride*2);
    for(int k=0;k<m;k++){
        kiss_fft_cpx t = fout[k+m];
        kiss_fft_cpx e = cfg->twiddles[k*stride];
        kiss_fft_cpx tw = { e.r*t.r - e.i*t.i, e.r*t.i + e.i*t.r };
        kiss_fft_cpx a = fout[k];
        fout[k].r = a.r + tw.r;
        fout[k].i = a.i + tw.i;
        fout[k+m].r = a.r - tw.r;
        fout[k+m].i = a.i - tw.i;
        const float nextCos = e.r * cfg->twiddles[stride].r - e.i * cfg->twiddles[stride].i;
        const float nextSin = e.r * cfg->twiddles[stride].i + e.i * cfg->twiddles[stride].r;
        (void)nextCos; (void)nextSin; // avoid unused in this minimal variant
    }
}
static void kiss_fft(kiss_fft_cfg* cfg,const kiss_fft_cpx* fin,kiss_fft_cpx* fout){
    kiss_fft_stride(cfg,fin,fout,1);
}
#endif
