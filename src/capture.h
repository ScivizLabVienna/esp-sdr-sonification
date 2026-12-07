#ifndef CAPTURE_H
#define CAPTURE_H
#include "spectrum.h"
/* Success requires a bounded RX-only capture AND restored radio ownership.
 * Error must leave the radio restored, otherwise reset safely. */
int capture_snapshot(float i[FFT_N],float q[FFT_N]);
#endif
