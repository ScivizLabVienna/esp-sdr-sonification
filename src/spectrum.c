#include "spectrum.h"
#include <math.h>
#include <string.h>
#define PI 3.14159265358979323846f
static float wr[FFT_N/2],wi[FFT_N/2],window[FFT_N],r[FFT_N],j[FFT_N],wsum;
void spectrum_init(void){
 wsum=0; for(unsigned k=0;k<FFT_N;k++){window[k]=0.5f-0.5f*cosf(2*PI*k/(FFT_N-1));wsum+=window[k];}
 for(unsigned k=0;k<FFT_N/2;k++){wr[k]=cosf(-2*PI*k/FFT_N);wi[k]=sinf(-2*PI*k/FFT_N);}
}
void spectrum(const float i[FFT_N],const float q[FFT_N],uint8_t out[BANDS]){
 unsigned rev=0; for(unsigned k=0;k<FFT_N;k++){r[rev]=i[k]*window[k];j[rev]=q[k]*window[k];unsigned bit=FFT_N>>1;while(bit&&(rev&bit)){rev^=bit;bit>>=1;}rev^=bit;}
 for(unsigned len=2;len<=FFT_N;len*=2){unsigned half=len/2;for(unsigned base=0;base<FFT_N;base+=len)for(unsigned k=0;k<half;k++){
 unsigned a=base+k,b=a+half,t=k*FFT_N/len;float u=r[b]*wr[t]-j[b]*wi[t],v=r[b]*wi[t]+j[b]*wr[t];r[b]=r[a]-u;j[b]=j[a]-v;r[a]+=u;j[a]+=v;}}
 for(unsigned b=0;b<BANDS;b++){float peak=0;for(unsigned k=0;k<FFT_N/BANDS;k++){unsigned idx=(b*(FFT_N/BANDS)+k+FFT_N/2)%FFT_N;float p=r[idx]*r[idx]+j[idx]*j[idx];if(p>peak)peak=p;}
 float db=10*log10f(fmaxf(peak/(wsum*wsum),1e-10f));float v=(db+100)*2.55f;out[b]=(uint8_t)lroundf(fminf(255,fmaxf(0,v)));}
}
void synth_iq(unsigned frame,float i[FFT_N],float q[FFT_N]){int k=(int)(frame%192)-96;for(unsigned n=0;n<FFT_N;n++){float a=2*PI*k*n/FFT_N,b=2*PI*48*n/FFT_N;i[n]=0.4f*cosf(a)+0.12f*cosf(b);q[n]=0.4f*sinf(a)+0.12f*sinf(b);}}
void packet(uint8_t dst[CHUNK],const uint8_t bands[BANDS],uint8_t seq,uint8_t part,uint8_t live){dst[0]=2;dst[1]=seq;dst[2]=part;dst[3]=live?1:0;memcpy(dst+4,bands+part*16,16);}
