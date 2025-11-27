#include <stdio.h>
#include <stdint.h>
#include <math.h>

#define PROCGEN_IMPLEMENTATION
#include "procgen.h"

#define W 512
#define H 512

int32_t main(void) {
    noise_t noise = noise_init(0);

    int32_t point_x = W/2;
    int32_t point_y = H/2;
    int32_t radius = 128;

    uint8_t img[W][H] = {0};
    for (int32_t y = 0; y < H; y++) {
        for (int32_t x = 0; x < W; x++) {
            const float scale = 0.02f;
            const float warp_str = 16.0f;

            float warp_x = noise_2d(&noise, x*scale, y*scale);
            float warp_y = noise_2d(&noise, (x+10)*scale, (y-4)*scale);

            int32_t dx = point_x - x + warp_x*warp_str;
            int32_t dy = point_y - y + warp_y*warp_str;

            if (dx*dx + dy*dy < radius*radius) {
                img[x][y] = 255;
            }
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
