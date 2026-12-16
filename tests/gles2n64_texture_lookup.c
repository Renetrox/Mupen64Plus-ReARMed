#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../gles2n64/src/TextureLookup.h"

/* The lifecycle calls are from the real texture cache; OpenGL object IDs
 * are simulated to ensure that no ID is used after release/deleted twice. */
gln64Config config;
uint64_t TMEM[512];
static unsigned next_id, deletes;
static unsigned char live[1024];

void rglGenTextures(GLsizei n, GLuint *names)
{
   while (n-- > 0)
   {
      assert(next_id + 1 < sizeof(live));
      *names = ++next_id;
      live[*names++] = 1;
   }
}
void rglDeleteTextures(GLsizei n, const GLuint *names)
{
   while (n-- > 0)
   {
      GLuint name = *names++;
      if (!name) continue;
      assert(name < sizeof(live) && live[name]);
      live[name] = 0;
      ++deletes;
   }
}

static void test_lifecycle(void)
{
   CachedTexture *a = TextureCache_AddTop();
   CachedTexture *b = TextureCache_AddTop();
   cache.dummy = a;
   cache.current[0] = b;
   cache.current[1] = b;
   b->crc = 42;
   TextureCache_MoveToTop(b);
   TextureCache_Remove(b);
   assert(!cache.current[0] && !cache.current[1]);
   assert(cache.numCached == 1 && cache.top == a);
   TextureCache_Destroy();
   assert(deletes == 2 && !cache.dummy && !cache.current[0] && !cache.current[1]);
   assert(cache.numCached == 0 && !cache.top && !cache.bottom);
   TextureCache_Destroy();
   assert(deletes == 2);
}

static CachedTexture entries[256];
static unsigned order[256];
static unsigned linear_count, indexed_count;

static CachedTexture *linear_find(uint32_t crc, uint32_t width, unsigned *count)
{
   unsigned i;
   for (i = 0; i < 256; ++i)
   {
      CachedTexture *t = &entries[order[i]];
      ++*count;
      if (t->crc == crc && t->width == width)
         return t;
   }
   return NULL;
}

static void test_lookup(void)
{
   Gln64TextureLookup lookup;
   unsigned i, j;
   uint32_t rng = 17;
   gln64_lookup_reset(&lookup);
   for (i = 0; i < 256; ++i)
   {
      order[i] = i;
      entries[i].crc = i;
      entries[i].width = 32;
   }
   /* Same CRC with different metadata and a bucket collision. */
   entries[254].crc = 1;
   entries[254].width = 64;
   entries[255].crc = 256 + 2;
   for (i = 0; i < 20000; ++i)
   {
      CachedTexture *want, *got;
      unsigned requested, pos;
      uint32_t crc, width;
      rng = rng * 1664525u + 1013904223u;
      requested = (rng >> 16) & 255;
      crc = entries[requested].crc;
      width = entries[requested].width;
      want = linear_find(crc, width, &linear_count);
      got = gln64_lookup_find(&lookup, crc);
      if (got)
      {
         ++indexed_count;
         if (got->width != width) got = NULL;
      }
      if (!got) got = linear_find(crc, width, &indexed_count);
      assert(got == want);
      assert(got);
      pos = (unsigned)(got - entries);
      for (j = 0; order[j] != pos; ++j);
      memmove(order + 1, order, j * sizeof(order[0]));
      order[0] = pos;
      gln64_lookup_touch(&lookup, got);
      if (i == 9999) gln64_lookup_reset(&lookup);
   }
   assert(indexed_count < linear_count);
   printf("Texture lookup equivalent over 20000 requests: %u linear versus %u indexed comparisons\n",
         linear_count, indexed_count);
}

int main(void)
{
   test_lifecycle();
   test_lookup();
   return 0;
}
