#ifndef SPECTRUM_H
#define SPECTRUM_H
#include <stdint.h>
#define FFT_N 256
#define BANDS 64
#define CHUNK 20
void spectrum_init(void);
void spectrum(const float i[FFT_N],const float q[FFT_N],uint8_t out[BANDS]);
void synth_iq(unsigned frame,float i[FFT_N],float q[FFT_N]);
void packet(uint8_t dst[CHUNK],const uint8_t bands[BANDS],uint8_t seq,uint8_t part,uint8_t live);
#endif
