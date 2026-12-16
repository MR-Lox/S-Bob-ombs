// scott_pilgrim - ReXGlue Recompiled Project
#include <rex/ppc/context.h>
#include <rex/ppc/hook.h>

#include <cstdio>
#include <cstring>

#include "generated/default/scott_pilgrim_funcs.h"

// Skip intro (skip_intro.txt = 1): the logo screens are small Flash-like movies ("UEF"). Right after
// one is decompressed in guest memory, move its closing "Finished" action behind the first frame.
// The game files are not modified, and the save notice and "Winners Don't Eat Meat" are untouched.
namespace {

bool SkipIntro() {
  static const bool on = [] {
    int v = 0;
    if (FILE* f = std::fopen("skip_intro.txt", "r")) {
      if (std::fscanf(f, "%d", &v) != 1) v = 0;
      std::fclose(f);
    }
    return v != 0;
  }();
  return on;
}

struct Logo {
  u32 size;    // decompressed size of the resource
  u32 movie;   // offset of the "UEF" header in it
  u16 frames;  // frame count, to be sure it is the expected movie
};
constexpr Logo kLogos[] = {
    {7886, 0x29c, 313},   // Ubisoft
    {3553, 0x34, 1239},   // Universal
    {3153, 0x44, 300},    // Oni Press
};

void Shorten(uint8_t* data, const Logo& logo) {
  uint8_t* m = data + logo.movie;
  if (std::memcmp(m, "UEF", 3) != 0) return;
  u32 len;
  std::memcpy(&len, m + 4, 4);  // little-endian, like the host
  if (logo.movie + len > logo.size) return;
  const u32 rect = (5 + 4 * (m[8] >> 3) + 7) / 8;
  uint8_t* count = m + 8 + rect + 2;
  if ((count[0] | count[1] << 8) != logo.frames) return;

  uint8_t* end = m + len;
  uint8_t *first_show = nullptr, *action = nullptr;
  u32 action_size = 0;
  for (uint8_t* t = count + 2; t + 2 <= end;) {
    const u32 head = t[0] | t[1] << 8, code = head >> 6;
    u32 size = head & 63, header = 2;
    if (size == 63) {
      std::memcpy(&size, t + 2, 4);
      header = 6;
    }
    if (code == 0 || size > u32(end - t)) break;
    if (code == 1 && !first_show) first_show = t;
    if (code == 12) {  // DoAction: the last one reports "Finished"
      action = t;
      action_size = header + size;
    }
    t += header + size;
  }
  if (!first_show || !action || action_size > 128) return;

  uint8_t tail[128];
  std::memcpy(tail, action, action_size);
  uint8_t* out = first_show + 2;
  if (out + action_size + 4 > end) return;
  std::memcpy(out, tail, action_size);
  out += action_size;
  const uint8_t close[4] = {0x40, 0x00, 0x00, 0x00};  // ShowFrame, End
  std::memcpy(out, close, 4);
  len = u32(out + 4 - m);
  std::memcpy(m + 4, &len, 4);
  count[0] = 2;
  count[1] = 0;
}

}  // namespace

// The game's zlib inflate(z_stream*, flush). Guest z_stream: next_out +12, total_out +20.
REX_DETOUR(sub_823A13B0, u32, (PPCContext & ctx, u32 strm, u32 flush)) {
  const u32 r = original(ctx, strm, flush);
  auto bt = rex::ppc::GetBoundThread();
  if (r == 1 /* Z_STREAM_END */ && strm && bt.base && SkipIntro()) {
    auto rd = [&](u32 a) { return __builtin_bswap32(*reinterpret_cast<uint32_t*>(bt.base + a)); };
    const u32 total = rd(strm + 20);
    for (const Logo& logo : kLogos)
      if (total == logo.size) Shorten(bt.base + rd(strm + 12) - total, logo);
  }
  return r;
}
