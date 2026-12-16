/* Exercise production GBI detection and DMA submission with synthetic RDRAM.
 * Only the OpenGL submission endpoints are replaced. No ROM is required. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../gles2n64/src/GBI.h"
#include "../gles2n64/src/N64.h"
#include "../gles2n64/src/OpenGL.h"
#include "../gles2n64/src/DepthBuffer.h"
#include "../gles2n64/src/Config.h"
#include "../Graphics/RDP/gDP_state.h"
#include "../libretro/libretro_private.h"
#include <encodings/crc32.h>
#include <features/features_cpu.h>

GFX_INFO gfx_info;
uint32_t RDRAMSize;
uint32_t last_good_ucode;
retro_log_printf_t log_cb = NULL;
GLInfo OGL;
struct gSPInfo gSP;
struct gDPInfo gDP;
DepthBufferInfo depthBuffer;
gln64Config config;
int gln64_geometry_simd_enabled;
static uint8_t ram[16384];

/* Force the portable CRC implementation. The CPU dispatch itself is tested
 * separately in libretro-common; this test is about seed conventions. */
uint64_t cpu_features_get(void) { return 0; }

static unsigned draws, queued;
static struct { int v[3]; float s[3], t[3]; uint32_t mode; } recorded[4];

void OGL_AddTriangle(int a, int b, int c)
{
   assert(queued == 0);
   assert(draws < 4);
   recorded[draws].v[0] = a;
   recorded[draws].v[1] = b;
   recorded[draws].v[2] = c;
   queued = 1;
}

void OGL_DrawTriangles(void)
{
   unsigned i;
   if (!queued)
      return;
   for (i = 0; i < 3; ++i)
   {
      int v = recorded[draws].v[i];
      recorded[draws].s[i] = OGL.triangles.vertices[v].s;
      recorded[draws].t[i] = OGL.triangles.vertices[v].t;
   }
   recorded[draws].mode = gSP.geometryMode & G_CULL_BOTH;
   ++draws;
   queued = 0;
}

static void test_microcodes(void)
{
   unsigned i;
   MicrocodeInfo *dkr, *cbfd;
   const uint8_t crc_dkr[] = {0x07, 0xa5, 0x13, 0x93};
   const uint8_t crc_cbfd[] = {0x1f, 0x50, 0xff, 0xba};
   const uint8_t crc_legacy[] = {0xa3, 0x4f, 0x5b, 0xdf};

   for (i = 0; i < 4096; ++i)
      ram[i] = (uint8_t)i;
   assert(encoding_crc32(0, ram, 4096) == 0xa2912082u);
   assert(encoding_crc32(0xffffffff, ram, 4096) == 0x9a72df6cu);
   memset(ram, 0, sizeof(ram));
   /* Synthetic zero blocks with a four-byte CRC suffix, not ROM data. */
   memcpy(ram + 4092, crc_dkr, sizeof(crc_dkr));
   memcpy(ram + 8192 - 4, crc_cbfd, sizeof(crc_cbfd));
   memcpy(ram + 12288 - 4, crc_legacy, sizeof(crc_legacy));

   GBI_Init();
   dkr = GBI_DetectMicrocode(0, 12288, 2048);
   assert(dkr->type == F3DDKR);
   cbfd = GBI_DetectMicrocode(4096, 12288, 2048);
   assert(cbfd->type == F3DEX2CBFD && cbfd->NoN);
   assert(GBI_DetectMicrocode(0, 12288, 2048) == dkr);
   assert(GBI_GetCurrentMicrocodeType() == F3DDKR);
   assert(GBI_DetectMicrocode(8192, 12288, 2048)->type == F3DSWSE);

   /* Reset must free the cache and reset the fallback. */
   last_good_ucode = F3DEX2CBFD;
   GBI_Init();
   assert(GBI.numMicrocodes == 0 && GBI.current == NULL);
   assert(last_good_ucode == UINT32_MAX);
   memset(ram, 0, sizeof(ram));
   assert(GBI_DetectMicrocode(0, sizeof(ram) - 4, 4)->type == F3D);
   GBI_Destroy();
   GBI_Destroy();
   assert(GBI.numMicrocodes == 0);
}

static void test_dma(void)
{
   DKRTriangle tris[3] = {0};
   /* Two valid triangles share the same vertices but differ in texcoords
    * and culling. The third has an invalid vertex index. */
   tris[0].v0 = 1; tris[0].v1 = 2; tris[0].v2 = 3;
   tris[0].s0 = 32; tris[0].t0 = -64;
   tris[1] = tris[0];
   tris[1].s0 = 96; tris[1].t0 = 128; tris[1].flag = 0x40;
   tris[2] = tris[0]; tris[2].v0 = 255;
   memset(ram, 0, sizeof(ram));
   memcpy(ram + 1, tris, sizeof(tris)); /* intentionally unaligned */
   G_CULL_BACK = 0x2000; G_CULL_FRONT = 0x1000;
   G_CULL_BOTH = G_CULL_BACK | G_CULL_FRONT;
   gSP.viewport.vscale[0] = 1;
   gln64gSPDMATriangles(1, 3);
   assert(draws == 2 && queued == 0);
   assert(recorded[0].v[0] == 1 && recorded[0].v[1] == 2 && recorded[0].v[2] == 3);
   assert(recorded[0].s[0] == 1.0f && recorded[0].t[0] == -2.0f);
   assert(recorded[1].s[0] == 3.0f && recorded[1].t[0] == 4.0f);
   assert(recorded[0].mode == G_CULL_BACK && recorded[1].mode == 0);
   gln64gSPDMATriangles(sizeof(ram) - 1, 1);
   gln64gSPDMATriangles(1, UINT32_MAX);
   assert(draws == 2);
}

int main(void)
{
   gfx_info.RDRAM = ram;
   RDRAMSize = sizeof(ram);
   test_microcodes();
   test_dma();
   puts("FZ compatibility: canonical/legacy CRC, cache reset, DMA submission, bounds and UV/state preservation OK");
   return 0;
}
