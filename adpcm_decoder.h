#pragma once
#include <stdint.h>

typedef struct {
    int16_t predictor;
    int8_t step_index;
} IMAState;

static const int16_t imaStepTable[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
    19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

inline int16_t ima_decode_nibble(uint8_t nibble, IMAState &st) {
    int step = imaStepTable[st.step_index];
    int diff = step >> 3;
    if (nibble & 1) diff += step >> 2;
    if (nibble & 2) diff += step >> 1;
    if (nibble & 4) diff += step;
    if (nibble & 8) diff = -diff;

    st.predictor += diff;
    if (st.predictor > 32767) st.predictor = 32767;
    else if (st.predictor < -32768) st.predictor = -32768;

    static const int indexAdjust[8] = {-1,-1,-1,-1,2,4,6,8};
    st.step_index += indexAdjust[nibble & 7];

    if (st.step_index < 0) st.step_index = 0;
    if (st.step_index > 88) st.step_index = 88;

    return st.predictor;
}
