#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "../gles2n64/src/GeometrySIMD.h"
#include "../gles2n64/src/3DMath.h"

static uint32_t rng = 0xcafe1234u;
static float sample(void)
{
   rng = rng * 1664525u + 1013904223u;
   return (float)((int)((rng >> 16) & 65535u) - 32768) / 311.0f;
}

static int close_value(float a, float b, float scale)
{
#ifdef STRICT_GEOMETRY
   (void)scale;
   return memcmp(&a,&b,sizeof(a)) == 0;
#else
   return fabsf(a-b) <= 0.000002f * (1.0f + scale);
#endif
}

int main(void)
{
   unsigned n, i, j, k;
   float in_place[4][4];
   float a[4][4], b[4][4], ref[4][4], opt[4][4], v[4], w[4], input[4];
   for (n=0; n<20000; ++n)
   {
      for(i=0;i<4;++i)
      {
         input[i] = sample();
         for(j=0;j<4;++j)
         {
            a[i][j]=sample();
            b[i][j]=sample();
         }
      }
      if(n==0)
      {
         memset(a,0,sizeof(a));
         memset(b,0,sizeof(b));
         for(i=0;i<4;++i) a[i][i]=1.0f;
         b[3][0]=5.0f; b[3][1]=-7.0f; b[3][2]=9.0f; b[3][3]=1.0f;
      }
      memcpy(v,input,sizeof(v));
      memcpy(w,input,sizeof(w));
      gln64_geometry_simd_enabled=0;
      MultMatrix(a,b,ref);
      gln64_geometry_transform_vertex(v,a);
      gln64_geometry_simd_enabled=1;
      MultMatrix(a,b,opt);
      gln64_geometry_transform_vertex(w,a);
      for (int enabled = 0; enabled <= 1; enabled++)
      {
         memcpy(in_place, a, sizeof(in_place));
         gln64_geometry_simd_enabled = enabled;
         MultMatrix2(in_place, b);
         if (memcmp(in_place, enabled ? opt : ref, sizeof(in_place)) != 0)
         {
            fprintf(stderr, "in-place matrix %u (SIMD %d) differs\n", n, enabled);
            return 1;
         }
      }
      for(i=0;i<4;++i)
      {
         float scale=fabsf(a[3][i]);
         for(k=0;k<3;++k) scale+=fabsf(input[k]*a[k][i]);
         if(!close_value(v[i],w[i],scale))
         {
            fprintf(stderr,"vertex %u lane %u: %.9g != %.9g\n",n,i,v[i],w[i]);
            return 1;
         }
         for(j=0;j<4;++j)
         {
            scale=0;
            for(k=0;k<4;++k) scale+=fabsf(a[k][j]*b[i][k]);
            if(!close_value(ref[i][j],opt[i][j],scale))
            {
               fprintf(stderr,"matrix %u [%u][%u]: %.9g != %.9g\n",n,i,j,ref[i][j],opt[i][j]);
               return 1;
            }
         }
      }
   }
#if defined(GLN64_GEOMETRY_NEON)
   puts("PASS: 20000 matrix/vertex pairs (NEON)");
#elif defined(GLN64_GEOMETRY_SSE2)
   puts("PASS: 20000 matrix/vertex pairs (SSE2)");
#else
   puts("PASS: 20000 matrix/vertex pairs (scalar fallback only)");
#endif
   return 0;
}
