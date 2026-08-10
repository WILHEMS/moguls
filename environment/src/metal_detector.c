#include "metal_detector.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define BASELINE_THRESHOLD 9.0f
#define MIN_COMPONENT_AREA 2
#define MAX_COMPONENT_AREA 20000

//This program finds the defects

static float surface_mean(const ms_surface_t *s)
{
    double sum = 0.0;
    size_t n = (size_t)s->width * (size_t)s->height;

    for (size_t i = 0; i < n; ++i)
        sum += s->pixels[i];

    return n ? (float)(sum / (double)n) : 0.0f;
}

static float surface_stddev(const ms_surface_t *s, float mean)
{
    double sum = 0.0;
    size_t n = (size_t)s->width * (size_t)s->height;

    for (size_t i = 0; i < n; ++i) {
        double d = (double)s->pixels[i] - mean;
        sum += d * d;
    }

    return n ? (float)sqrt(sum / (double)n) : 0.0f;
}

static int is_defect_pixel(float value, float mean, float stddev)
{
    (void)stddev;

    //  This is a deliberately simple baseline
     
    return value < mean - BASELINE_THRESHOLD;
}

static int component_passes_filter(int area)
{
    return area >= MIN_COMPONENT_AREA && area <= MAX_COMPONENT_AREA;
}

int ms_detect_defects(
    const ms_surface_t *surface,
    ms_detection_result_t *result)
{
    if (!surface || !surface->pixels || !result)
        return -1;

    memset(result, 0, sizeof(*result));

    int w = surface->width;
    int h = surface->height;
    size_t n = (size_t)w * (size_t)h;

    unsigned char *mask = (unsigned char *)calloc(n, 1);
    int *queue = (int *)malloc(n * sizeof(int));
    unsigned char *visited = (unsigned char *)calloc(n, 1);

    if (!mask || !queue || !visited) {
        free(mask);
        free(queue);
        free(visited);
        return -2;
    }

    float mean = surface_mean(surface);
    float stddev = surface_stddev(surface, mean);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float v = surface->pixels[y * w + x];
            mask[y * w + x] = (unsigned char)is_defect_pixel(v, mean, stddev);
        }
    }

    /*
     * A Simple 4-connected component extraction that intentionally does not merge nearby pieces and does not perform multi-scale
     * morphology.
     */
    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    for (int y0 = 0; y0 < h; ++y0) {
        for (int x0 = 0; x0 < w; ++x0) {
            int start = y0 * w + x0;

            if (!mask[start] || visited[start])
                continue;

            int head = 0;
            int tail = 0;
            queue[tail++] = start;
            visited[start] = 1;

            int minx = x0, maxx = x0;
            int miny = y0, maxy = y0;
            int area = 0;
            float score_sum = 0.0f;

            while (head < tail) {
                int p = queue[head++];
                int px = p % w;
                int py = p / w;

                ++area;

                float depth = mean - surface->pixels[p];
                if (depth > 0.0f)
                    score_sum += depth;

                if (px < minx) minx = px;
                if (px > maxx) maxx = px;
                if (py < miny) miny = py;
                if (py > maxy) maxy = py;

                for (int k = 0; k < 4; ++k) {
                    int nx = px + dx[k];
                    int ny = py + dy[k];

                    if (nx < 0 || ny < 0 || nx >= w || ny >= h)
                        continue;

                    int np = ny * w + nx;

                    if (mask[np] && !visited[np]) {
                        visited[np] = 1;
                        queue[tail++] = np;
                    }
                }
            }

            if (!component_passes_filter(area))
                continue;

            if (result->detection_count >= MS_MAX_DETECTIONS)
                continue;

            ms_detection_t *d = &result->detections[result->detection_count++];

            d->x = minx;
            d->y = miny;
            d->width = maxx - minx + 1;
            d->height = maxy - miny + 1;
            d->score = area > 0 ? score_sum / (float)area : 0.0f;
        }
    }

    free(mask);
    free(queue);
    free(visited);

    return 0;
}
