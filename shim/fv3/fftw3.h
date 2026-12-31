#pragma once
// not used: only the reverb parts of freeverb3 that need no FFT are compiled
typedef struct fftwf_plan_s* fftwf_plan; typedef float fftwf_complex[2]; typedef struct fftw_plan_s* fftw_plan; typedef double fftw_complex[2]; typedef struct fftwl_plan_s* fftwl_plan; typedef long double fftwl_complex[2];
