#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "GeometrySIMD.h"
void MultMatrix(float a[4][4], float b[4][4], float out[4][4]);
enum { SAMPLE_COUNT = 1024, ITERATIONS = 4000000 };
static float matrices[SAMPLE_COUNT][4][4], vertices[SAMPLE_COUNT][4];
static volatile float checksum;
static uint32_t rng = 1717;
static float sample(void)
{
   rng = 1664525u * rng + 1013904223u;
   return (int)(rng >> 24) * (1.0f / 128.0f) - 1.0f;
}
__attribute__((noinline, noclone)) static void transform(float vertex[4], float matrix[4][4])
{
   gln64_geometry_transform_vertex(vertex, matrix);
}
int main(void)
{
   const int order[] = {0, 1, 1, 0, 0, 1};
   for (int i = 0; i < SAMPLE_COUNT; i++)
   {
      for (int j = 0; j < 4; j++)
      {
         vertices[i][j] = sample();
         for (int k = 0; k < 4; k++)
            matrices[i][j][k] = sample();
      }
   }
   for (int trial = 0; trial < 6; trial++)
   {
      float result = 0.0f, out[4][4], v[4];
      gln64_geometry_simd_enabled = order[trial];
      clock_t start = clock();
      for (int i = 0; i < ITERATIONS; i++)
      {
         int index = i % SAMPLE_COUNT;
         MultMatrix(matrices[index], matrices[(index + 1) % SAMPLE_COUNT], out);
         result += out[(i >> 2) & 3][i & 3];
      }
      clock_t mid = clock();
      checksum = result;
      result = 0.0f;
      for (int i = 0; i < ITERATIONS; i++)
      {
         int index = i % SAMPLE_COUNT;
         memcpy(v, vertices[index], sizeof(v));
         transform(v, matrices[index]);
         result += v[i & 3];
      }
      clock_t end = clock();
      checksum = result;
      printf("%d %.3f %.3f\n", order[trial], 1000.0 * (mid - start) / CLOCKS_PER_SEC,
            1000.0 * (end - mid) / CLOCKS_PER_SEC);
   }
}
