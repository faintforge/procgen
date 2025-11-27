#ifndef PROCGEN_H
#define PROCGEN_H

#include <stdint.h>
#include <stddef.h>

// =============================================================================
// Utils
// =============================================================================

extern uint32_t hash32(uint32_t seed, const void* data, size_t length);
extern int32_t fast_floor(float value);
extern float fast_abs(float value);

// =============================================================================
// RNG
// =============================================================================

typedef struct rng_t rng_t;
struct rng_t {
    uint64_t state[2];
};

extern rng_t rng_init(uint64_t seed);

extern float rng_next_f32(rng_t* rng);
extern uint32_t rng_next_u32(rng_t* rng);
extern uint32_t rng_next_u32_range(rng_t* rng, uint32_t lower_bound, uint32_t upper_bound);

// =============================================================================
// Noise
// =============================================================================

#define PERM_TABLE_SIZE 512
typedef struct noise_t noise_t;
struct noise_t {
    uint8_t perm[PERM_TABLE_SIZE];
};

extern noise_t noise_init(uint32_t seed);
extern float noise_2d(const noise_t* state, float x, float y);

// =============================================================================
// Voronoi
// =============================================================================

typedef struct voronoi_t voronoi_t;
struct voronoi_t {
    // Distance to closest point.
    float distance;

    // Cell with the closest point.
    struct {
        int32_t x, y;
    } closest_cell;

    // Cell point falls within.
    struct {
        int32_t x, y;
    } container_cell;
};

extern voronoi_t voronoi_2d(uint32_t seed, float x, float y);

#ifdef PROCGEN_IMPLEMENTATION

#include <assert.h>
#include <math.h>

// =============================================================================
// Utils
// =============================================================================

uint32_t hash32(uint32_t seed, const void* data, size_t length) {
    // https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
    uint32_t hash = 0x811c9dc5 ^ seed;
    for (size_t i = 0; i < length; i++) {
        hash ^= ((uint8_t*) data)[i];
        hash *= 0x01000193;
    }
    return hash;
}

int32_t fast_floor(float value) {
    int32_t value_i = (int32_t) value;
    return value_i > value ? (int32_t) value_i - 1 : (int32_t) value_i;
}

float fast_abs(float value) {
    return value > 0 ? value : -value;
}

// =============================================================================
// RNG
// =============================================================================

static uint64_t _splitmix64(uint64_t* state) {
    *state += 0x9E3779B97F4A7C15;
	uint64_t result = *state;
	result = (result ^ (result >> 30)) * 0xBF58476D1CE4E5B9;
	result = (result ^ (result >> 27)) * 0x94D049BB133111EB;
	return result ^ (result >> 31);
}

rng_t rng_init(uint64_t seed) {
    // https://en.wikipedia.org/wiki/Xorshift#Initialization
    return (rng_t) {
        .state = {
            _splitmix64(&seed),
            _splitmix64(&seed),
        },
    };
}

static uint64_t _xorshift128p(rng_t* rng) {
    // https://en.wikipedia.org/wiki/Xorshift#xorshift+
    uint64_t t = rng->state[0];
	const uint64_t s = rng->state[1];
	rng->state[0] = s;
	t ^= t << 23;
	t ^= t >> 18;
	t ^= s ^ (s >> 5);
	rng->state[1] = t;
	return t + s;
}

uint32_t rng_next_u32(rng_t* rng) {
    return (uint32_t) _xorshift128p(rng);
}

float rng_next_f32(rng_t* rng) {
    return (float) ((double) _xorshift128p(rng) / (double) ((uint64_t) ~0));
}

uint32_t rng_next_u32_range(rng_t* rng, uint32_t lower_bound, uint32_t upper_bound) {
    assert(lower_bound < upper_bound);
    uint32_t value = rng_next_u32(rng);
    value %= (upper_bound - lower_bound);
    value += lower_bound;
    return value;
}

// =============================================================================
// Noise
// =============================================================================

noise_t noise_init(uint32_t seed) {
    noise_t noise = {0};

    uint8_t perms[PERM_TABLE_SIZE / 2] = {0};
    uint32_t perms_left = PERM_TABLE_SIZE / 2;
    for (uint32_t i = 0; i < PERM_TABLE_SIZE / 2; i++) {
        perms[i] = i;
    }

    rng_t rng = rng_init(seed);
    for (uint32_t i = 0; i < PERM_TABLE_SIZE / 2; i++) {
        uint32_t index = rng_next_u32_range(&rng, 0, perms_left);
        uint8_t value = perms[index];
        perms[index] = perms[perms_left-1];
        perms_left--;
        noise.perm[i] = value;
        noise.perm[i + PERM_TABLE_SIZE / 2] = value;
    }

    return noise;
}

static const float SKEW_FACTOR_2D = 0.3660254f;
static const float UNSKEW_FACTOR_2D = 0.2113249f;

// 16 points around the unit circle.
static const float GRADIENTS_2D[16][2] = {
    {1.0000000, 0.0000000},   {0.9238795, 0.3826835},
    {0.7071068, 0.7071068},   {0.3826834, 0.9238795},
    {-0.0000000, 1.0000000},  {-0.3826835, 0.9238795},
    {-0.7071068, 0.7071068},  {-0.9238796, 0.3826833},
    {-1.0000000, -0.0000001}, {-0.9238795, -0.3826834},
    {-0.7071066, -0.7071069}, {-0.3826831, -0.9238797},
    {0.0000000, -1.0000000},  {0.3826836, -0.9238794},
    {0.7071070, -0.7071065},  {0.9238796, -0.3826834}};

float noise_2d(const noise_t* state, float x, float y) {
    // https://github.com/stegu/perlin-noise/blob/master/simplexnoise.pdf
    float skew = (x + y) * SKEW_FACTOR_2D;
    int32_t origin_x = fast_floor(x + skew);
    int32_t origin_y = fast_floor(y + skew);
    float unskew = (origin_x + origin_y) * UNSKEW_FACTOR_2D;
    float origin_unskewed_x = origin_x - unskew;
    float origin_unskewed_y = origin_y - unskew;
    float delta_x = x - origin_unskewed_x;
    float delta_y = y - origin_unskewed_y;

    int32_t vertices[3][2] = {
        {0, 0},
        {0, 0},
        {1, 1},
    };
    if (delta_x > delta_y) {
        vertices[1][0] = 1;
        vertices[1][1] = 0;
    } else {
        vertices[1][0] = 0;
        vertices[1][1] = 1;
    }

    float value = 0.0f;
    for (uint8_t i = 0; i < 3; i++) {
        float vert_x = vertices[i][0];
        float vert_y = vertices[i][1];
        float vert_pos_x = delta_x - vert_x + UNSKEW_FACTOR_2D*i;
        float vert_pos_y = delta_y - vert_y + UNSKEW_FACTOR_2D*i;
        float weight = 0.5f - (vert_pos_x*vert_pos_x + vert_pos_y*vert_pos_y);
        if (weight > 0.0f) {
            weight *= weight;
            weight *= weight;

            int32_t ii = (int32_t) fast_abs(origin_x + vert_x) & 0xff;
            int32_t jj = (int32_t) fast_abs(origin_y + vert_y) & 0xff;
            float grad_x = GRADIENTS_2D[state->perm[ii + state->perm[jj]] % 16][0];
            float grad_y = GRADIENTS_2D[state->perm[ii + state->perm[jj]] % 16][1];
            value += weight * (grad_x*vert_pos_x + grad_y*vert_pos_y);
        }
    }

    return 99.2f * value;
}

// =============================================================================
// Voronoi
// =============================================================================

#define CELL_SIZE 1
voronoi_t voronoi_2d(uint32_t seed, float x, float y) {
    int32_t base_cell_x = fast_floor(x / CELL_SIZE);
    int32_t base_cell_y = fast_floor(y / CELL_SIZE);

    voronoi_t result = {
        .distance = 2.0f,
        .container_cell = {
            .x = base_cell_x,
            .y = base_cell_y,
        },
    };

    for (int32_t i = -1; i < 2; i++) {
        for (int32_t j = -1; j < 2; j++) {
            int32_t cell_x = base_cell_x+i;
            int32_t cell_y = base_cell_y+j;

            int32_t coords[2] = {cell_x, cell_y};
            uint32_t hash_x = hash32(seed+181, &coords, sizeof(coords));
            uint32_t hash_y = hash32(seed+7919, &coords, sizeof(coords));

            float point_x = (float) hash_x / (float) UINT32_MAX;
            float point_y = (float) hash_y / (float) UINT32_MAX;
            point_x += cell_x;
            point_y += cell_y;
            point_x *= CELL_SIZE;
            point_y *= CELL_SIZE;

            float dx = point_x - x;
            float dy = point_y - y;
            float distance = sqrtf(dx*dx + dy*dy);
            if (distance < result.distance) {
                result.distance = distance;
                result.closest_cell.x = cell_x;
                result.closest_cell.y = cell_y;
            }
        }
    }

    return result;
}

#endif // PROCGEN_IMPLEMENTATION
#endif // PROCGEN_H
