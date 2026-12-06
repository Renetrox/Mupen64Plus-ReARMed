#include <assert.h>
#include "../gles2n64/src/VI_FZ.h"

int main(void)
{
   uint32_t w, h;
   /* 640 visible clocks at half horizontal scale, 480 half-lines. */
   gln64_fz_vi_size(320, 512, 1024, (108u << 16) | 748,
         (37u << 16) | 511, &w, &h);
   assert(w == 320 && h == 240);
   /* A framebuffer stride of 640 must not double the visible viewport. */
   gln64_fz_vi_size(640, 512, 1024, (108u << 16) | 748,
         (37u << 16) | 511, &w, &h);
   assert(w == 320 && h == 240);
   /* Blank/invalid registers cannot divide by zero or wrap dimensions. */
   gln64_fz_vi_size(0, 0, 0, 0, 0, &w, &h);
   assert(w == 320 && h == 240);
   gln64_fz_vi_size(320, 512, 1024, (748u << 16) | 108,
         (511u << 16) | 37, &w, &h);
   assert(w == 320 && h == 240);
   gln64_fz_vi_size(320, 512, 1024, 0, (37u << 16) | 511, &w, &h);
   assert(w == 320 && h == 240);
   /* Experimental modes are strictly restricted to the internal KI title. */
   assert(gln64_ki_fz_mode(3, "Killer Instinct Gold") == 3);
   assert(gln64_ki_fz_mode(0, "Killer Instinct Gold") == 0);
   assert(gln64_ki_fz_mode(3, "SUPER MARIO 64") == 0);
   assert(gln64_ki_fz_mode(3, "") == 0);
   return 0;
}
