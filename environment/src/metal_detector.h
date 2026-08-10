#ifndef METAL_DETECTOR_H
#define METAL_DETECTOR_H

#include "surface_sim.h"

#define MS_MAX_DETECTIONS 64

typedef struct {
    int x;
    int y;
    int width;
    int height;
    float score;
} ms_detection_t;

typedef struct {
    int detection_count;
    ms_detection_t detections[MS_MAX_DETECTIONS];
} ms_detection_result_t;


// Baseline inspection pipeline. which is intentionally imperfect
int ms_detect_defects(
    const ms_surface_t *surface,
    ms_detection_result_t *result
);

#endif
