#include "surface_sim.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>


/*This is a surface simulator code that is used instead of generating images or using real photographs for 
  training the program. Its only used for tests.
*/

static uint64_t ms_rng_next(uint64_t *state)
{
    /* This is a small deterministic xorshift generator; */
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *state = x;
    return x;
}

//Generate a random number between 0 and 1
static float ms_uniform(uint64_t *state)
{
    return (float)((ms_rng_next(state) >> 11) * (1.0 / 9007199254740992.0));
}

//Use the uniform random number to generate a gaussian random number
static float ms_normal(uint64_t *state)
{
    float u1 = ms_uniform(state);
    float u2 = ms_uniform(state);

    if (u1 < 1e-7f)
        u1 = 1e-7f;

    return sqrtf(-2.0f * logf(u1)) * cosf(6.28318530718f * u2);
}


//Create the normal/background appearance of the metal surface before illumination, noise, and defects are added.
void ms_surface_fill_base(ms_surface_t *surface, uint64_t seed)
{
    uint64_t state = seed ? seed : 1;

    for (int y = 0; y < surface->height; ++y) {
        for (int x = 0; x < surface->width; ++x) {
            float fx = (float)x / (float)(surface->width > 1 ? surface->width - 1 : 1);
            float fy = (float)y / (float)(surface->height > 1 ? surface->height - 1 : 1);
            float texture =
                100.0f
                + 2.0f * sinf(fx * 11.0f + 0.7f * sinf(fy * 5.0f))
                + 1.5f * cosf(fy * 13.0f)
                + 0.8f * sinf((fx + fy) * 27.0f);

            texture += 0.7f * (ms_uniform(&state) - 0.5f);

            surface->pixels[y * surface->width + x] = texture;
        }
    }
}

//Apply illumination to the surface
void ms_surface_apply_illumination(ms_surface_t *surface, int illumination_mode)
{
    int w = surface->width;
    int h = surface->height;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float fx = (float)x / (float)(w > 1 ? w - 1 : 1);
            float fy = (float)y / (float)(h > 1 ? h - 1 : 1);
            float factor = 1.0f;

            switch (illumination_mode) {
            case 0:
                factor = 1.0f;
                break;

            case 1:
                /* Horizontal gradient. */
                factor = 0.72f + 0.56f * fx;
                break;

            case 2:
                /* Vertical gradient. */
                factor = 0.72f + 0.56f * fy;
                break;

            case 3: {
                /* Bright center / darker edges. */
                float dx = fx - 0.5f;
                float dy = fy - 0.5f;
                float r2 = dx * dx + dy * dy;
                factor = 1.18f - 0.65f * r2;
                break;
            }

            case 4:
                /* Diagonal illumination plus a mild hotspot. */
                factor = 0.70f + 0.58f * (0.5f * fx + 0.5f * fy);
                factor += 0.12f * expf(-35.0f *
                    ((fx - 0.25f) * (fx - 0.25f) +
                     (fy - 0.72f) * (fy - 0.72f)));
                break;

            default:
                factor = 1.0f;
                break;
            }

            surface->pixels[y * w + x] *= factor;
        }
    }
}

//Apply random noise with provided seed to the surface
void ms_surface_apply_noise(ms_surface_t *surface, float sigma, uint64_t seed)
{
    if (sigma <= 0.0f)
        return;

    uint64_t state = seed ? seed : 1;

    for (int i = 0; i < surface->width * surface->height; ++i)
        surface->pixels[i] += sigma * ms_normal(&state);
}

//Apply a defect
static void apply_defect(ms_surface_t *s, const ms_defect_t *d)
{
    int x0 = d->x;
    int y0 = d->y;
    int x1 = d->x + d->width;
    int y1 = d->y + d->height;

    if (d->type == MS_DEFECT_SCRATCH || d->type == MS_DEFECT_CRACK) {
        float slope = d->height > 1 ? (float)d->width / (float)d->height : 1.0f;

        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                if (x < 0 || y < 0 || x >= s->width || y >= s->height)
                    continue;

                float center = x0 + slope * (float)(y - y0);
                float distance = fabsf((float)x - center);
                float thickness = d->type == MS_DEFECT_CRACK ? 1.5f : 2.5f;

                if (distance <= thickness) {
                    float depth = d->severity *
                        (1.0f - distance / (thickness + 1e-6f));
                    s->pixels[y * s->width + x] -= depth;
                }
            }
        }
    } else if (d->type == MS_DEFECT_PIT || d->type == MS_DEFECT_INCLUSION) {
        float cx = d->x + 0.5f * d->width;
        float cy = d->y + 0.5f * d->height;
        float rx = 0.5f * (d->width > 0 ? d->width : 1);
        float ry = 0.5f * (d->height > 0 ? d->height : 1);

        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                if (x < 0 || y < 0 || x >= s->width || y >= s->height)
                    continue;

                float dx = ((float)x - cx) / rx;
                float dy = ((float)y - cy) / ry;
                float r2 = dx * dx + dy * dy;

                if (r2 <= 1.0f) {
                    float profile = 1.0f - r2;

                    if (d->type == MS_DEFECT_PIT)
                        s->pixels[y * s->width + x] -= d->severity * profile;
                    else
                        s->pixels[y * s->width + x] += d->severity * profile;
                }
            }
        }
    }
}

//Add a defect to the surface
int ms_surface_add_defect(
    ms_surface_t *surface,
    int type,
    int x,
    int y,
    int width,
    int height,
    float severity)
{
    if (!surface || surface->defect_count >= MS_MAX_DEFECTS)
        return -1;

    ms_defect_t *d = &surface->defects[surface->defect_count++];
    d->type = type;
    d->x = x;
    d->y = y;
    d->width = width;
    d->height = height;
    d->severity = severity;

    apply_defect(surface, d);
    return 0;
}


//Generate a surface and place a requested number of defects
int ms_surface_generate(
    ms_surface_t *surface,
    int width,
    int height,
    uint64_t seed,
    int illumination_mode,
    float noise_sigma,
    int defect_count)
{
    if (!surface || width <= 0 || height <= 0 || width > 4096 || height > 4096)
        return -1;

    memset(surface, 0, sizeof(*surface));

    surface->width = width;
    surface->height = height;
    surface->seed = seed;
    surface->illumination_mode = illumination_mode;
    surface->noise_sigma = noise_sigma;

    surface->pixels = (float *)calloc((size_t)width * (size_t)height, sizeof(float));
    if (!surface->pixels)
        return -2;

    ms_surface_fill_base(surface, seed);
    ms_surface_apply_illumination(surface, illumination_mode);
    ms_surface_apply_noise(surface, noise_sigma, seed ^ 0x9e3779b97f4a7c15ULL);

    uint64_t state = seed ^ 0xd1b54a32d192ed03ULL;
    int max_dim = width < height ? width : height;

    for (int i = 0; i < defect_count; ++i) {
        int type = 1 + (int)(ms_rng_next(&state) % 4);
        int min_size = max_dim >= 32 ? 3 : 2;
        int max_size = max_dim >= 80 ? max_dim / 7 : max_dim / 4;
        if (max_size < min_size) max_size = min_size;

        int dw = min_size + (int)(ms_rng_next(&state) % (uint64_t)(max_size - min_size + 1));
        int dh = min_size + (int)(ms_rng_next(&state) % (uint64_t)(max_size - min_size + 1));

        if (type == MS_DEFECT_SCRATCH || type == MS_DEFECT_CRACK) {
            dw = max_dim >= 80 ? max_dim / 5 : max_dim / 3;
            dh = min_size + (int)(ms_rng_next(&state) % (uint64_t)(max_size - min_size + 1));
        }

        int x = (int)(ms_rng_next(&state) % (uint64_t)(width > dw ? width - dw : 1));
        int y = (int)(ms_rng_next(&state) % (uint64_t)(height > dh ? height - dh : 1));

        float severity;
        if (type == MS_DEFECT_INCLUSION)
            severity = 12.0f + 10.0f * ms_uniform(&state);
        else if (type == MS_DEFECT_CRACK)
            severity = 18.0f + 14.0f * ms_uniform(&state);
        else
            severity = 10.0f + 14.0f * ms_uniform(&state);

        ms_surface_add_defect(surface, type, x, y, dw, dh, severity);
    }

    return 0;
}

//Get the surface
float ms_surface_get(const ms_surface_t *surface, int x, int y)
{
    if (!surface || !surface->pixels ||
        x < 0 || y < 0 || x >= surface->width || y >= surface->height)
        return 0.0f;

    return surface->pixels[y * surface->width + x];
}

//Free memory used
void ms_surface_free(ms_surface_t *surface)
{
    if (!surface)
        return;

    free(surface->pixels);
    memset(surface, 0, sizeof(*surface));
}
