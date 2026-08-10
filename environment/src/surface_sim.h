#ifndef SURFACE_SIM_H
#define SURFACE_SIM_H

#include <stdint.h>

#define MS_MAX_DEFECTS 32

typedef enum {
    MS_DEFECT_SCRATCH = 1,
    MS_DEFECT_PIT = 2,
    MS_DEFECT_INCLUSION = 3,
    MS_DEFECT_CRACK = 4
} ms_defect_type_t;

typedef struct {
    int type;
    int x;
    int y;
    int width;
    int height;
    float severity;
} ms_defect_t;

typedef struct {
    int width;
    int height;
    float *pixels;

    int defect_count;
    ms_defect_t defects[MS_MAX_DEFECTS];

    uint64_t seed;
    int illumination_mode;
    float noise_sigma;
} ms_surface_t;

//Creates a deterministic synthetic metal surface.
int ms_surface_generate(
    ms_surface_t *surface,
    int width,
    int height,
    uint64_t seed,
    int illumination_mode,
    float noise_sigma,
    int defect_count
);

// Adds one defect to an already allocated/generated surface. 
int ms_surface_add_defect(
    ms_surface_t *surface,
    int type,
    int x,
    int y,
    int width,
    int height,
    float severity
);

// Release the pixel buffer owned by the surface. 
void ms_surface_free(ms_surface_t *surface);

//Return the pixel value at x,y, or 0 for an out-of-range coordinate. 
float ms_surface_get(const ms_surface_t *surface, int x, int y);

//Fill an existing surface with a deterministic smooth base texture. 
void ms_surface_fill_base(ms_surface_t *surface, uint64_t seed);

// Apply a deterministic illumination field. 
void ms_surface_apply_illumination(ms_surface_t *surface, int illumination_mode);

//Apply deterministic Gaussian-like noise.
void ms_surface_apply_noise(ms_surface_t *surface, float sigma, uint64_t seed);

#endif
