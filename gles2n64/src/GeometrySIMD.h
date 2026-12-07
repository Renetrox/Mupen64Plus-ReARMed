/* Experimental gles2n64 geometry kernels. Scalar fallback is always available. */
#ifndef GLN64_GEOMETRY_SIMD_H
#define GLN64_GEOMETRY_SIMD_H

#if defined(__aarch64__) && (defined(__ARM_NEON) || defined(__ARM_NEON__))
#include <arm_neon.h>
#define GLN64_GEOMETRY_NEON 1
#elif (defined(__x86_64__) && defined(__SSE2__)) || defined(_M_X64)
#include <emmintrin.h>
#define GLN64_GEOMETRY_SSE2 1
#endif

extern int gln64_geometry_simd_enabled;

#if defined(GLN64_GEOMETRY_NEON) || defined(GLN64_GEOMETRY_SSE2)
#define GLN64_GEOMETRY_SIMD 1
#if defined(GLN64_GEOMETRY_NEON)
typedef float32x4_t gln64_vec4;
#define GLN64_LOAD(p) vld1q_f32(p)
#define GLN64_STORE(p,v) vst1q_f32(p,v)
#define GLN64_MUL(v,s) vmulq_n_f32(v,s)
#define GLN64_ADD(a,b) vaddq_f32(a,b)
#else
typedef __m128 gln64_vec4;
#define GLN64_LOAD(p) _mm_loadu_ps(p)
#define GLN64_STORE(p,v) _mm_storeu_ps(p,v)
#define GLN64_MUL(v,s) _mm_mul_ps(v,_mm_set1_ps(s))
#define GLN64_ADD(a,b) _mm_add_ps(a,b)
#endif

static inline void gln64_geometry_matrix_simd(float a[4][4], float b[4][4], float out[4][4])
{
   const gln64_vec4 a0 = GLN64_LOAD(a[0]), a1 = GLN64_LOAD(a[1]);
   const gln64_vec4 a2 = GLN64_LOAD(a[2]), a3 = GLN64_LOAD(a[3]);
   int i;
   for (i = 0; i < 3; ++i)
   {
      gln64_vec4 v = GLN64_ADD(GLN64_MUL(a0,b[i][0]), GLN64_MUL(a1,b[i][1]));
      v = GLN64_ADD(v, GLN64_MUL(a2,b[i][2]));
      v = GLN64_ADD(v, GLN64_MUL(a3,b[i][3]));
      GLN64_STORE(out[i],v);
   }
   /* The original scalar fourth column accumulates in reverse order. */
   {
      gln64_vec4 v = GLN64_ADD(GLN64_MUL(a3,b[3][3]), GLN64_MUL(a2,b[3][2]));
      v = GLN64_ADD(v, GLN64_MUL(a1,b[3][1]));
      v = GLN64_ADD(v, GLN64_MUL(a0,b[3][0]));
      GLN64_STORE(out[3],v);
   }
}
#endif

static inline void gln64_geometry_transform_vertex(float vtx[4], float mtx[4][4])
{
   const float x = vtx[0], y = vtx[1], z = vtx[2];
#if defined(GLN64_GEOMETRY_SIMD)
   if (gln64_geometry_simd_enabled)
   {
      gln64_vec4 v = GLN64_ADD(GLN64_MUL(GLN64_LOAD(mtx[0]),x),
                               GLN64_MUL(GLN64_LOAD(mtx[1]),y));
      v = GLN64_ADD(v, GLN64_MUL(GLN64_LOAD(mtx[2]),z));
      v = GLN64_ADD(v, GLN64_LOAD(mtx[3]));
      GLN64_STORE(vtx,v);
      return;
   }
#endif
   /* Implicit input w=1, matching legacy glN64 (not vtx[3]). */
   vtx[0] = x * mtx[0][0] + y * mtx[1][0] + z * mtx[2][0] + mtx[3][0];
   vtx[1] = x * mtx[0][1] + y * mtx[1][1] + z * mtx[2][1] + mtx[3][1];
   vtx[2] = x * mtx[0][2] + y * mtx[1][2] + z * mtx[2][2] + mtx[3][2];
   vtx[3] = x * mtx[0][3] + y * mtx[1][3] + z * mtx[2][3] + mtx[3][3];
}
#endif
