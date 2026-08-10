#ifndef METAL_INSPECTOR_H
#define METAL_INSPECTOR_H

#include "metal_detector.h"

//Input width and height then values and then get output prediction and possible source
int ms_inspect_text(
    const char *input,
    ms_detection_result_t *result
);

#endif
