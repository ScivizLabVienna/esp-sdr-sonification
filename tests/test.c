#include "spectrum.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static float i[FFT_N],q[FFT_N];static uint8_t b[BANDS];
static void tone(int k,float amp){for(int n=0;n<FFT_N;n++){float a=6.28318530718f*k*n/FFT_N;i[n]=amp*cosf(a);q[n]=amp*sinf(a);}}
int main(void){spectrum_init();spectrum(i,q,b);for(int k=0;k<BANDS;k++)assert(b[k]==0);
 for(int k=-127;k<128;k+=4){tone(k,.5f);spectrum(i,q,b);unsigned ix=(k+128)/4;assert(b[ix]>=238&&b[ix]<=242);for(unsigned n=0;n<BANDS;n++)assert(b[n]<=b[ix]);}
 tone(21,.5f);spectrum(i,q,b);int loud=b[37];tone(21,.05f);spectrum(i,q,b);assert(loud-b[37]>=50&&loud-b[37]<=52);
 uint8_t p[20];for(int n=0;n<64;n++)b[n]=n;for(int n=0;n<4;n++){packet(p,b,255,n,0);assert(p[0]==2&&p[1]==255&&p[2]==n&&p[3]==0);assert(!memcmp(p+4,b+n*16,16));}packet(p,b,0,0,1);assert(p[3]==1);
 for(unsigned n=0;n<2000;n++){synth_iq(n,i,q);spectrum(i,q,b);assert(b[((int)(n%192)-96+128)/4]>225);}
 puts("PASS: silence, 64 signed FFT peak positions, 20 dB amplitude change, packet layout, 2000 synthetic frames");return 0;}