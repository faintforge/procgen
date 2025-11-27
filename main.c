#include <stdio.h>
#include <stdint.h>
#include <math.h>

#define PROCGEN_IMPLEMENTATION
#include "procgen.h"

#define W 512
#define H 512

int32_t main(void) {
    noise_t noise = noise_init(0);

    uint8_t img[W][H] = {0};
    for (int32_t y = 0; y < H; y++) {
        for (int32_t x = 0; x < W; x++) {
            float value = noise_2d(&noise, x*0.02f, y*0.02f);
            value = 1.0f - fabsf(value);

            voronoi_t result = voronoi_2d(0, x*0.02f, y*0.02f);
            value += 1.0 - result.distance;

            value /= 2.0f;

            img[x][y] = value*255;
        }
    }

    FILE* fp = fopen("output.pgm", "wb");
    fprintf(fp, "P5\n");
    fprintf(fp, "%d %d\n", W, H);
    fprintf(fp, "255\n");
    fwrite(img, W*H, 1, fp);
    fclose(fp);

    return 0;
}
