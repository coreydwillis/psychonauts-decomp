// Reduces a picture to 256 colors. This is NeuQuant, the neural network color quantizer by
// Anthony Dekker (copyright (c) 1994 Anthony Dekker, free to use as long as he is credited),
// as it was compiled into the game. See "Kohonen neural networks for optimal colour
// quantization", Network: Computation in Neural Systems, 1994.
#include "color_reduction.h"

enum {
    COLORS = 256,
    PRIME1 = 499, PRIME2 = 491, PRIME3 = 487, PRIME4 = 503, // steps through the picture
    COLOR_SHIFT = 4,                // fraction bits of a color
    CYCLES = 100,
    BIAS_SHIFT = 16,
    BIAS = 1 << BIAS_SHIFT,
    GAMMA_SHIFT = 10,
    BETA_SHIFT = 10,
    BETA = BIAS >> BETA_SHIFT,
    BETA_GAMMA = BIAS << (GAMMA_SHIFT - BETA_SHIFT),
    RADIUS_SHIFT = 6,
    FIRST_RADIUS = (COLORS >> 3) << RADIUS_SHIFT,
    RADIUS_STEP = 30,
    ALPHA_SHIFT = 10,
    FIRST_ALPHA = 1 << ALPHA_SHIFT,
    RADIUS_BIAS_SHIFT = 8,
    RADIUS_BIAS = 1 << RADIUS_BIAS_SHIFT,
    ALPHA_RADIUS_BIAS = 1 << (ALPHA_SHIFT + RADIUS_BIAS_SHIFT)
};

typedef int EColorNode[4];          // the color, and its place in the palette

static int s_index[256];            // 0x00791630, by the second color
static int s_radiusPower[FIRST_RADIUS >> RADIUS_SHIFT]; // 0x00791a30
static int s_frequency[COLORS];     // 0x00791ab0
static int s_bias[COLORS];          // 0x00791eb0
static int s_sampleStep;            // 0x007922b0, 1 is the best quality
static int s_length;                // 0x007922b4
static EColorNode s_network[COLORS];    // 0x007922b8
static unsigned char *s_picture;    // 0x007932b8
static int s_alphaStep;             // 0x0079613c

void InitColorReduction(unsigned char *picture, int length, int sampleStep) // 0x00689b50
{
    int i;
    int *p;
    s_picture = picture;
    s_length = length;
    s_sampleStep = sampleStep;
    for (i = 0; i < COLORS; i++) {
        p = s_network[i];
        p[0] = p[1] = p[2] = (i << (COLOR_SHIFT + 8)) / COLORS;
        s_frequency[i] = BIAS / COLORS;
        s_bias[i] = 0;
    }
}

// Rounds the colors to whole numbers and gives them their places.
void FinishColors() // 0x00689bf0
{
    int i, j, temp;
    for (i = 0; i < COLORS; i++) {
        for (j = 0; j < 3; j++) {
            temp = (s_network[i][j] + (1 << (COLOR_SHIFT - 1))) >> COLOR_SHIFT;
            if (temp > 255)
                temp = 255;
            s_network[i][j] = temp;
        }
        s_network[i][3] = i;
    }
}

void WritePalette(unsigned char *palette) // 0x00689c80
{
    int uI, nJ;
    for (uI = 0; uI < COLORS; uI++)
        for (nJ = 2; nJ >= 0; nJ--)
            *palette++ = (unsigned char)s_network[uI][nJ];
}

// Sorts the colors by the second one, for FindColor.
void BuildColorIndex() // 0x00689ce0
{
    int i, j, smallpos, smallval;
    int *p;
    int *q;
    int previouscol, startpos;
    previouscol = 0;
    startpos = 0;
    for (i = 0; i < COLORS; i++) {
        p = s_network[i];
        smallpos = i;
        smallval = p[1];
        for (j = i + 1; j < COLORS; j++) {
            q = s_network[j];
            if (q[1] < smallval) {
                smallpos = j;
                smallval = q[1];
            }
        }
        q = s_network[smallpos];
        if (i != smallpos) {
            j = q[0]; q[0] = p[0]; p[0] = j;
            j = q[1]; q[1] = p[1]; p[1] = j;
            j = q[2]; q[2] = p[2]; p[2] = j;
            j = q[3]; q[3] = p[3]; p[3] = j;
        }
        if (smallval != previouscol) {
            s_index[previouscol] = (startpos + i) >> 1;
            for (j = previouscol + 1; j < smallval; j++)
                s_index[j] = i;
            previouscol = smallval;
            startpos = i;
        }
    }
    s_index[previouscol] = (startpos + COLORS - 1) >> 1;
    for (j = previouscol + 1; j < 256; j++)
        s_index[j] = COLORS - 1;
}

// The place of the closest color. Searches up and down from the entry of the index.
int FindColor(int b, int g, int r) // 0x00689ea0
{
    int i, j, dist, a, bestd;
    int *p;
    int best;
    bestd = 1000;
    best = -1;
    i = s_index[g];
    j = i - 1;
    while (i < COLORS || j >= 0) {
        if (i < COLORS) {
            p = s_network[i];
            dist = p[1] - g;
            if (dist >= bestd)
                i = COLORS;
            else {
                i++;
                if (dist < 0)
                    dist = -dist;
                a = p[0] - b;
                if (a < 0)
                    a = -a;
                dist += a;
                if (dist < bestd) {
                    a = p[2] - r;
                    if (a < 0)
                        a = -a;
                    dist += a;
                    if (dist < bestd) {
                        bestd = dist;
                        best = p[3];
                    }
                }
            }
        }
        if (j >= 0) {
            p = s_network[j];
            dist = g - p[1];
            if (dist >= bestd)
                j = -1;
            else {
                j--;
                if (dist < 0)
                    dist = -dist;
                a = p[0] - b;
                if (a < 0)
                    a = -a;
                dist += a;
                if (dist < bestd) {
                    a = p[2] - r;
                    if (a < 0)
                        a = -a;
                    dist += a;
                    if (dist < bestd) {
                        bestd = dist;
                        best = p[3];
                    }
                }
            }
        }
    }
    return best;
}

// The node for a color. Nodes that win often get a handicap, so that all of them are used.
static int Contest(int b, int g, int r) // 0x0068a040
{
    int i, dist, a, biasdist, betafreq;
    int bestpos, bestbiaspos, bestd, bestbiasd;
    int *p;
    int *f;
    int *n;
    bestd = ~(1 << 31);
    bestbiasd = bestd;
    bestpos = -1;
    bestbiaspos = bestpos;
    p = s_bias;
    f = s_frequency;
    for (i = 0; i < COLORS; i++) {
        n = s_network[i];
        dist = n[0] - b;
        if (dist < 0)
            dist = -dist;
        a = n[1] - g;
        if (a < 0)
            a = -a;
        dist += a;
        a = n[2] - r;
        if (a < 0)
            a = -a;
        dist += a;
        if (dist < bestd) {
            bestd = dist;
            bestpos = i;
        }
        biasdist = dist - (*p >> (BIAS_SHIFT - COLOR_SHIFT));
        if (biasdist < bestbiasd) {
            bestbiasd = biasdist;
            bestbiaspos = i;
        }
        betafreq = *f >> BETA_SHIFT;
        *f++ -= betafreq;
        *p++ += betafreq << GAMMA_SHIFT;
    }
    s_frequency[bestpos] += BETA;
    s_bias[bestpos] -= BETA_GAMMA;
    return bestbiaspos;
}

// Moves one node to a color.
static void MoveNode(int alpha, int i, int b, int g, int r) // 0x0068a1a0
{
    int *n;
    n = s_network[i];
    *n -= alpha * (*n - b) / FIRST_ALPHA;
    n++;
    *n -= alpha * (*n - g) / FIRST_ALPHA;
    n++;
    *n -= alpha * (*n - r) / FIRST_ALPHA;
}

// Moves the nodes around one, less the further away they are.
static void MoveNeighbors(int rad, int i, int b, int g, int r) // 0x0068a240
{
    int j, k, lo, hi, a;
    int *p;
    int *q;
    lo = i - rad;
    if (lo < -1)
        lo = -1;
    hi = i + rad;
    if (hi > COLORS)
        hi = COLORS;
    j = i + 1;
    k = i - 1;
    q = s_radiusPower;
    while (j < hi || k > lo) {
        a = *(++q);
        if (j < hi) {
            p = s_network[j];
            *p -= a * (*p - b) / ALPHA_RADIUS_BIAS;
            p++;
            *p -= a * (*p - g) / ALPHA_RADIUS_BIAS;
            p++;
            *p -= a * (*p - r) / ALPHA_RADIUS_BIAS;
            j++;
        }
        if (k > lo) {
            p = s_network[k];
            *p -= a * (*p - b) / ALPHA_RADIUS_BIAS;
            p++;
            *p -= a * (*p - g) / ALPHA_RADIUS_BIAS;
            p++;
            *p -= a * (*p - r) / ALPHA_RADIUS_BIAS;
            k--;
        }
    }
}

void LearnColors() // 0x0068a410
{
    int i, j, b, g, r;
    int radius, rad, alpha, step, delta, samplepixels;
    unsigned char *p;
    unsigned char *lim;
    s_alphaStep = 30 + (s_sampleStep - 1) / 3;
    p = s_picture;
    lim = s_picture + s_length;
    samplepixels = s_length / (3 * s_sampleStep);
    delta = samplepixels / CYCLES;
    alpha = FIRST_ALPHA;
    radius = FIRST_RADIUS;
    rad = radius >> RADIUS_SHIFT;
    if (rad <= 1)
        rad = 0;
    for (i = 0; i < rad; i++)
        s_radiusPower[i] = alpha * (((rad * rad - i * i) * RADIUS_BIAS) / (rad * rad));
    if (s_length % PRIME1 != 0)
        step = 3 * PRIME1;
    else if (s_length % PRIME2 != 0)
        step = 3 * PRIME2;
    else if (s_length % PRIME3 != 0)
        step = 3 * PRIME3;
    else
        step = 3 * PRIME4;
    i = 0;
    while (i < samplepixels) {
        b = p[0] << COLOR_SHIFT;
        g = p[1] << COLOR_SHIFT;
        r = p[2] << COLOR_SHIFT;
        j = Contest(b, g, r);
        MoveNode(alpha, j, b, g, r);
        if (rad)
            MoveNeighbors(rad, j, b, g, r);
        p += step;
        // Still past the end if a step is longer than the picture. ReduceColors, the only caller,
        // does not use pictures that small.
        if (p >= lim)
            p -= s_length;
        i++;
        // "delta" is 0 for pictures of less than 100 points, which ReduceColors does not use.
        if (i % delta == 0) {
            alpha -= alpha / s_alphaStep;
            radius -= radius / RADIUS_STEP;
            rad = radius >> RADIUS_SHIFT;
            if (rad <= 1)
                rad = 0;
            for (j = 0; j < rad; j++)
                s_radiusPower[j] = alpha * (((rad * rad - j * j) * RADIUS_BIAS) / (rad * rad));
        }
    }
}
