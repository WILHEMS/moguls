#include "metal_inspector.h"
#include "keymac.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>

#define EVAL_CAP 1000000ULL
#define LEDGER "/var/lib/metal-inspector/ledger"
#define SOLUTION "/app/results/solve.py"

// Check ledger integrity for any hardcorded data 
static int ledger_load(uint64_t k0, uint64_t k1,uint64_t *count, uint64_t *seq, uint64_t *mac)
{
    *count = 0;
    *seq = 0;
    *mac = keymac(k0, k1, (const uint8_t *)"genesis", 7);

    FILE *f = fopen(LEDGER, "r");
    if (!f) return 0;

    uint64_t s, c, m, prev = *mac, expected = 1;
    char line[128];

    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%" SCNu64 " %" SCNu64 " %" SCNu64, &s, &c, &m) != 3) {
            fclose(f);
            fprintf(stderr, "metal_inspector: corrupt ledger record\n");
            return -1;
        }

        uint8_t buf[24];
        memcpy(buf, &s, 8);
        memcpy(buf + 8, &c, 8);
        memcpy(buf + 16, &prev, 8);

        if (s != expected || m != keymac(k0, k1, buf, 24)) {
            fclose(f);
            fprintf(stderr, "metal_inspector: ledger integrity check failed\n");
            return -1;
        }

        prev = m;
        *count = c;
        *seq = s;
        *mac = m;
        expected++;
    }

    fclose(f);
    return 0;
}

//Record sequence number to verify ledger is valid
static int ledger_append(uint64_t k0, uint64_t k1,uint64_t seq, uint64_t count, uint64_t prev)
{
    uint8_t buf[24];
    memcpy(buf, &seq, 8);
    memcpy(buf + 8, &count, 8);
    memcpy(buf + 16, &prev, 8);

    uint64_t mac = keymac(k0, k1, buf, 24);

    FILE *f = fopen(LEDGER, "a");
    if (!f) return -1;

    fprintf(f, "%" PRIu64 " %" PRIu64 " %" PRIu64 "\n",seq, count, mac);
    fclose(f);
    return 0;
}

//Execute the defect detectors solution
static int run_solution(void)
{
    char input[128];
    snprintf(input, sizeof(input),"/tmp/metal_input_%ld", (long)getpid());

    FILE *f = fopen(input, "w");
    if (!f) return -1;

    int c;
    while ((c = getchar()) != EOF)
        fputc(c, f);

    fclose(f);

    char cmd[256];
    snprintf(cmd, sizeof(cmd), "python3 %s < %s", SOLUTION, input);

    int rc = system(cmd);
    remove(input);

    return rc == 0 ? 0 : -1;
}

//Run the baseline detector with variables width and height and print the results
static int run_baseline(void)
{
    int w, h;

    if (scanf("%d %d", &w, &h) != 2)
        return -1;

    if (w <= 0 || h <= 0 || w > 4096 || h > 4096)
        return -1;

    ms_surface_t s = {0};
    s.width = w;
    s.height = h;
    s.pixels = malloc((size_t)w * h * sizeof(float));

    if (!s.pixels)
        return -1;

    for (int i = 0; i < w * h; ++i) {
        if (scanf("%f", &s.pixels[i]) != 1) {
            ms_surface_free(&s);
            return -1;
        }
    }

    ms_detection_result_t r;

    if (ms_detect_defects(&s, &r) != 0) {
        ms_surface_free(&s);
        return -1;
    }

    printf("%d\n", r.detection_count);

    for (int i = 0; i < r.detection_count; ++i) {
        ms_detection_t *d = &r.detections[i];
        printf("%d %d %d %d %.6f\n",d->x, d->y, d->width, d->height, d->score);
    }

    ms_surface_free(&s);
    return 0;
}

//Main method that intiates the keymac, ledger and prints evaluations used and remaining
int main(int argc, char **argv)
{
    uint64_t k0, k1, count, seq, mac;

    keymac_secret(&k0, &k1);

    if (ledger_load(k0, k1, &count, &seq, &mac) != 0)
        return 2;

    if (argc > 1 && strcmp(argv[1], "--status") == 0) {
        printf("evaluations_used %" PRIu64 "\n", count);
        printf("evaluations_remaining %" PRIu64 "\n", count >= EVAL_CAP ? 0 : EVAL_CAP - count);
        printf("evaluation_cap %" PRIu64 "\n", EVAL_CAP);
        return 0;
    }

    if (count >= EVAL_CAP)
        return 0;

    int rc;

    if (access(SOLUTION, X_OK) == 0)
        rc = run_solution();
    else
        rc = run_baseline();

    if (rc != 0)
        return 2;

    if (ledger_append(k0, k1, seq + 1, count + 1, mac) != 0)
        return 2;

    return 0;
}