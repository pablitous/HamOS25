#include "fft.h"
#include <math.h>

void fft512(float* re, float* im) {
  constexpr int N = 512;
  static float c[N / 2], s[N / 2];
  if (c[0] == 0) for (int i = 0; i < N / 2; i++) { c[i] = cosf(2 * (float)M_PI * i / N); s[i] = -sinf(2 * (float)M_PI * i / N); }
  for (int i = 1, j = 0; i < N; i++) {
    int b = N >> 1;
    for (; j & b; b >>= 1) j ^= b;
    j ^= b;
    if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
  }
  for (int len = 2; len <= N; len <<= 1) {
    int h = len / 2, st = N / len;
    for (int i = 0; i < N; i += len)
      for (int k = 0; k < h; k++) {
        float a = c[k * st], b = s[k * st], &r1 = re[i + k + h], &i1 = im[i + k + h], tr = r1 * a - i1 * b, ti = r1 * b + i1 * a;
        r1 = re[i + k] - tr; i1 = im[i + k] - ti;
        re[i + k] += tr; im[i + k] += ti;
      }
  }
}
