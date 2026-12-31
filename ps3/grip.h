#pragma once
#include <math.h>

// Rotate the shaft towards the other palm without changing the roll, length or rear grip.
inline void steadySpear(float (&grip)[4][3], const float left[3], float weight) {
    float reach[3], length = 0, along = 0;
    for (int i = 0; i < 3; i++) {
        reach[i] = left[i] - grip[3][i];
        length += reach[i] * reach[i];
        along += reach[i] * grip[1][i];
    }
    if (length < .0001f || along <= 0 || weight <= 0) return;
    float axis[3], square = 0;
    const float scale = weight / sqrtf(length);
    for (int i = 0; i < 3; i++) {
        axis[i] = (1 - weight) * grip[1][i] + scale * reach[i];
        square += axis[i] * axis[i];
    }
    const float unit = 1 / sqrtf(square);
    float dot[3] = {};
    for (int i = 0; i < 3; i++) {
        axis[i] *= unit;
        for (int r = 0; r < 3; r++) dot[r] += grip[r][i] * axis[i];
    }
    for (int i = 0; i < 3; i++) {
        const float turn = (axis[i] + grip[1][i]) / (1 + dot[1]);
        grip[0][i] -= dot[0] * turn;
        grip[2][i] -= dot[2] * turn;
        grip[1][i] = axis[i];
    }
}
