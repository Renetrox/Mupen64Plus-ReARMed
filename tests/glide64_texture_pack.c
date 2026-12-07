#include <assert.h>
#include "../glide2gl/src/Glitch64/texture_pack.h"

int main(void)
{
   static uint16_t texels[65539];
   static const size_t counts[] = {0, 1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 65537};
   size_t test;
   for (test = 0; test < sizeof(counts) / sizeof(counts[0]); test++)
   {
      size_t count = counts[test];
      size_t i;
      for (i = 0; i < sizeof(texels) / sizeof(texels[0]); i++)
         texels[i] = (uint16_t)(i - 1);
      glide64_pack_rgb5_a1(texels + 1, count);
      assert(texels[0] == UINT16_MAX);
      for (i = 0; i < count; i++)
      {
         uint16_t input = (uint16_t)i;
         assert(texels[i + 1] == ((input & 0x7fff) * 2 + (input >= 0x8000)));
      }
      assert(texels[count + 1] == (uint16_t)count);
   }
   return 0;
}
