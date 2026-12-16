// F1 options overlay in the pixel style of the game's pause menu.
#include "options_menu.h"

#include <windows.h>
#include <xinput.h>
#pragma comment(lib, "xinput.lib")
#include <imgui.h>
#include <rex/app/app.h>
#include <rex/logging/log_category.h>
#include <rex/module.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <map>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// ---- 5x7 pixel font -------------------------------------------------------------------------
struct Glyph {
  char c;
  unsigned char r[7];
};
const Glyph kFont[] = {
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}}, {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}}, {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}}, {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}}, {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}}, {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}}, {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}}, {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}}, {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}}, {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}}, {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}}, {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {':', {0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'/', {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}}, {'?', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}},
    {'&', {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D}}, {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {'<', {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}}, {'>', {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}},
};

const unsigned char* FindGlyph(char c) {
  for (const Glyph& g : kFont)
    if (g.c == c) return g.r;
  return nullptr;
}

constexpr int kAdvance = 6;  // 5 columns + 1 spacing

int TextWidthPx(const std::string& s) { return int(s.size()) * kAdvance - 1; }

// Draws text made of s*s squares. Outline: dark square ring around every lit pixel.
void DrawGlyphs(ImDrawList* dl, float x, float y, float s, const std::string& txt, ImU32 col,
                ImU32 outline, bool gradient, ImU32 col2) {
  // One rectangle per horizontal run of lit pixels, outline first. Drawing the pixels one by one
  // (nine times each for the outline) overflowed the renderer and cut the menu off.
  auto pass = [&](bool ring) {
    float cx = x;
    for (char ch : txt) {
      if (ch >= 'a' && ch <= 'z') ch = char(ch - 32);
      if (const unsigned char* g = FindGlyph(ch)) {
        for (int row = 0; row < 7; ++row) {
          ImU32 cc = ring ? outline : col;
          if (!ring && gradient) {
            const float t = row / 6.0f;
            ImVec4 a = ImGui::ColorConvertU32ToFloat4(col), b = ImGui::ColorConvertU32ToFloat4(col2);
            cc = ImGui::ColorConvertFloat4ToU32(
                ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1));
          }
          const float grow = ring ? s : 0.0f;
          for (int c0 = 0; c0 < 5;) {
            if (!(g[row] & (0x10 >> c0))) {
              ++c0;
              continue;
            }
            int c1 = c0;
            while (c1 < 5 && (g[row] & (0x10 >> c1))) ++c1;
            dl->AddRectFilled(ImVec2(cx + c0 * s - grow, y + row * s - grow),
                              ImVec2(cx + c1 * s + grow, y + (row + 1) * s + grow), cc);
            c0 = c1;
          }
        }
      }
      cx += kAdvance * s;
    }
  };
  pass(true);
  pass(false);
}

// ---- Settings model --------------------------------------------------------------------------
struct Choice {
  const char* label;
  const char* value;
};
struct Item {
  const char* name;
  const char* key;  // registry name; empty for actions
  std::vector<Choice> choices;
  int idx = 0;
  int orig = 0;
  bool restart = false;
};

// Sets user_language under [kernel] in scott_pilgrim.toml, after SaveSettings has written the file.
void PatchLanguage(const std::string& value) {
  std::string text;
  if (FILE* f = std::fopen("scott_pilgrim.toml", "rb")) {
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
  }
  std::string out, line;
  bool in_kernel = false, done = false, top = true;
  size_t pos = 0;
  while (pos <= text.size()) {
    size_t e = text.find('\n', pos);
    if (e == std::string::npos) e = text.size();
    line = text.substr(pos, e - pos);
    pos = e + 1;
    if (!line.empty() && line[0] == '[') { in_kernel = (line.rfind("[kernel]", 0) == 0); top = false; }
    if (top && (line.rfind("window_width", 0) == 0 || line.rfind("window_height", 0) == 0 ||
                line.rfind("fullscreen", 0) == 0 || line.rfind("aspect_ratio", 0) == 0))
      continue;  // old top-level copies would override the [ui] section at launch
    if (!value.empty() && in_kernel && line.rfind("user_language", 0) == 0) {
      line = "user_language = " + value;
      done = true;
    }
    if (pos > text.size() && line.empty()) break;
    out += line + "\n";
  }
  if (!done && !value.empty()) out += "\n[kernel]\nuser_language = " + value + "\n";
  if (FILE* f = std::fopen("scott_pilgrim.toml", "wb")) {
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
  }
}

// ---- Window, hotkey and pad helpers ------------------------------------------------------------
HWND OwnWindow() {
  HWND found = nullptr;
  EnumWindows(
      [](HWND h, LPARAM out) -> BOOL {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
        *reinterpret_cast<HWND*>(out) = h;
        return FALSE;
      },
      reinterpret_cast<LPARAM>(&found));
  return found;
}

// The SDK's own F1 hotkey is the one way to show or hide the overlay that never hangs: post it.
void PostToggle() {
  if (HWND h = OwnWindow()) {
    const LPARAM down = 1 | (0x3B << 16);  // F1 scan code
    PostMessageW(h, WM_KEYDOWN, VK_F1, down);
    PostMessageW(h, WM_KEYUP, VK_F1, down | 0xC0000000);
  }
}

// Read straight from XInput: the SDK returns neutral pads while the menu blocks the title input.
WORD PadButtons() {
  WORD b = 0;
  for (DWORD i = 0; i < 4; ++i) {
    XINPUT_STATE st{};
    if (XInputGetState(i, &st) != ERROR_SUCCESS) continue;
    const XINPUT_GAMEPAD& g = st.Gamepad;
    b |= g.wButtons;
    if (g.sThumbLY > 16000) b |= XINPUT_GAMEPAD_DPAD_UP;
    if (g.sThumbLY < -16000) b |= XINPUT_GAMEPAD_DPAD_DOWN;
    if (g.sThumbLX < -16000) b |= XINPUT_GAMEPAD_DPAD_LEFT;
    if (g.sThumbLX > 16000) b |= XINPUT_GAMEPAD_DPAD_RIGHT;
  }
  return b;
}

// Opens and closes the menu with the pad's Back button.
void StartPadWatcher() {
  std::thread([] {
    bool was = false;
    for (;;) {
      Sleep(16);
      const bool down = (PadButtons() & XINPUT_GAMEPAD_BACK) != 0;
      if (down && !was) {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (pid == GetCurrentProcessId()) PostToggle();
      }
      was = down;
    }
  }).detach();
}

// A restart or shutdown asked from inside the UI thread hangs, so start a fresh process (delayed, so
// this one is gone first) and end this one. Settings are already on disk.
void RelaunchSelf() {
  wchar_t exe[MAX_PATH];
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  std::wstring cmd = L"cmd.exe /c ping -n 4 127.0.0.1 >nul & start \"\" \"" + std::wstring(exe) + L"\"";
  STARTUPINFOW si{};
  si.cb = sizeof si;
  PROCESS_INFORMATION pi{};
  if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
  }
  TerminateProcess(GetCurrentProcess(), 0);
}

// ---- Screen effects ----------------------------------------------------------------------------
struct Fx {
  const char* key;
  const char* file;
  int level;
};
Fx g_fx[] = {{"app.scanlines", "scanlines.txt", 0}, {"app.vignette", "vignette.txt", 0}, {"app.bezel", "bezel.txt", 0}};

Fx* FindFx(const std::string& key) {
  for (Fx& f : g_fx)
    if (key == f.key) return &f;
  return nullptr;
}

void LoadFx() {
  for (Fx& fx : g_fx)
    if (FILE* f = std::fopen(fx.file, "r")) {
      if (std::fscanf(f, "%d", &fx.level) != 1 || fx.level < 0 || fx.level > 2) fx.level = 0;
      std::fclose(f);
    }
  g_fx[2].level = std::min(g_fx[2].level, 1);  // bezel: only TV
}

void SaveFx(Fx& fx, int level) {
  fx.level = level;
  if (FILE* f = std::fopen(fx.file, "w")) {
    std::fprintf(f, "%d", level);
    std::fclose(f);
  }
}

// One dark band per row of game pixels. The visible image holds 216 of them (720p frame, 3x art, 90%
// safe area), so the bands line up with the art at any window size.
void DrawScanlines(ImDrawList* dl, float x0, float y0, float iw, float ih, int level) {
  const float row = ih / 216.0f;
  const ImU32 col = IM_COL32(0, 0, 0, level == 1 ? 70 : 130);
  for (int i = 0; i < 216; ++i) {
    const float top = float(int(y0 + i * row + row * 0.6f));
    const float bottom = std::max(top + 1.0f, float(int(y0 + (i + 1) * row)));
    dl->AddRectFilled(ImVec2(x0, top), ImVec2(x0 + iw, bottom), col);
  }
}

// Darkened edges: one gradient per side, so the corners add up and come out darkest.
void DrawVignette(ImDrawList* dl, float x0, float y0, float iw, float ih, int level) {
  const float d = ih * (level == 1 ? 0.18f : 0.28f);
  const ImU32 k = IM_COL32(0, 0, 0, level == 1 ? 110 : 190), o = IM_COL32(0, 0, 0, 0);
  const float x1 = x0 + iw, y1 = y0 + ih;
  dl->AddRectFilledMultiColor(ImVec2(x0, y0), ImVec2(x1, y0 + d), k, k, o, o);
  dl->AddRectFilledMultiColor(ImVec2(x0, y1 - d), ImVec2(x1, y1), o, o, k, k);
  dl->AddRectFilledMultiColor(ImVec2(x0, y0), ImVec2(x0 + d, y1), k, o, o, k);
  dl->AddRectFilledMultiColor(ImVec2(x1 - d, y0), ImVec2(x1, y1), o, k, k, o);
}

// A thin television frame with rounded inner corners. It covers part of the picture, so it stays
// thin enough to leave the HUD alone.
void DrawBezel(ImDrawList* dl, float x0, float y0, float iw, float ih) {
  const float t = ih * 0.028f, r = ih * 0.06f;
  const float x1 = x0 + iw, y1 = y0 + ih;
  const float ix0 = x0 + t, iy0 = y0 + t, ix1 = x1 - t, iy1 = y1 - t;
  const ImU32 body = IM_COL32(32, 32, 36, 255), lip = IM_COL32(90, 90, 100, 255);
  dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, iy0), body);
  dl->AddRectFilled(ImVec2(x0, iy1), ImVec2(x1, y1), body);
  dl->AddRectFilled(ImVec2(x0, iy0), ImVec2(ix0, iy1), body);
  dl->AddRectFilled(ImVec2(ix1, iy0), ImVec2(x1, iy1), body);
  auto corner = [&](float px, float py, float sx, float sy, float a0, float a1) {
    // Fan from the square corner to the arc (PathFillConcave got these shapes wrong).
    const ImVec2 c(px + sx * r, py + sy * r);
    ImVec2 prev(c.x + std::cos(a0) * r, c.y + std::sin(a0) * r);
    for (int i = 1; i <= 16; ++i) {
      const float a = a0 + (a1 - a0) * i / 16.0f;
      const ImVec2 next(c.x + std::cos(a) * r, c.y + std::sin(a) * r);
      dl->AddTriangleFilled(ImVec2(px, py), prev, next, body);
      prev = next;
    }
  };
  const float pi = 3.14159265f;
  corner(ix0, iy0, 1, 1, pi, pi * 1.5f);
  corner(ix1, iy0, -1, 1, pi * 1.5f, pi * 2.0f);
  corner(ix1, iy1, -1, -1, 0.0f, pi * 0.5f);
  corner(ix0, iy1, 1, -1, pi * 0.5f, pi);
  dl->AddRect(ImVec2(ix0, iy0), ImVec2(ix1, iy1), lip, r, 0, std::max(1.0f, ih * 0.004f));
  dl->AddCircleFilled(ImVec2(x1 - t * 3.0f, y1 - t * 0.5f), t * 0.18f, IM_COL32(255, 50, 40, 255));  // power light
}

// Always present, never takes input; drawn under the menu.
class ScreenFx final : public rex::ui::DialogBase {
 public:
  bool Draw(ImGuiIO& io) override {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const float w = io.DisplaySize.x, h = io.DisplaySize.y;
    const float ih = std::min(h, w * 9.0f / 16.0f), iw = ih * 16.0f / 9.0f;
    const float x0 = (w - iw) * 0.5f, y0 = (h - ih) * 0.5f;
    if (g_fx[0].level) DrawScanlines(dl, x0, y0, iw, ih, g_fx[0].level);
    if (g_fx[1].level) DrawVignette(dl, x0, y0, iw, ih, g_fx[1].level);
    if (g_fx[2].level) DrawBezel(dl, x0, y0, iw, ih);
    return true;
  }

};

class OptionsMenu final : public rex::ui::DialogBase {
 public:
  explicit OptionsMenu(rex::ui::IUISystem& ui) : ui_(ui) {
    items_ = {
        {"LANGUAGE", "kernel.user_language",
         {{"ENGLISH", "1"}, {"FRANCAIS", "4"}, {"DEUTSCH", "3"}, {"ESPANOL", "5"}, {"ITALIANO", "6"}, {"JAPANESE", "2"}},
         0, 0, true},
        {"WINDOW", "ui.fullscreen", {{"WINDOWED", "false"}, {"FULLSCREEN", "true"}}, 0, 0, false},
        {"SIZE", "ui.window_size",
         {{"1280X720", "1280x720"}, {"1600X900", "1600x900"}, {"1920X1080", "1920x1080"}, {"2560X1440", "2560x1440"}},
         0, 0, false},
        {"ASPECT", "ui.aspect_ratio", {{"STRETCH", "stretch"}, {"16:9", "16:9"}, {"4:3", "4:3"}, {"21:9", "21:9"}}, 1, 1, false},
        {"V-SYNC", "gpu.vsync", {{"ON", "true"}, {"OFF", "false"}}, 0, 0, false},
        {"SCANLINES", "app.scanlines", {{"OFF", "0"}, {"LIGHT", "1"}, {"STRONG", "2"}}, 0, 0, false},
        {"VIGNETTE", "app.vignette", {{"OFF", "0"}, {"LIGHT", "1"}, {"STRONG", "2"}}, 0, 0, false},
        {"BEZEL", "app.bezel", {{"OFF", "0"}, {"TV", "1"}}, 0, 0, false},
        {"SKIP INTRO", "app.skip_intro", {{"OFF", "0"}, {"ON", "1"}}, 0, 0, false},
    };
    LoadCurrent();
  }

  bool WantsExclusiveInput() const override { return true; }
  void OnShow() override {
    pad_prev_ = PadButtons();  // a button already held does not count
    alive_ = true;
    state_ = State::kList;
    sel_ = 0;
    LoadCurrent();
  }

  bool Draw(ImGuiIO& io) override {
    HandleInput();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const ImVec2 ds = io.DisplaySize;
    dl->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, 150));

    const float s = std::max(2.0f, float(int(ds.y / 200.0f)));  // pixel size
    const ImU32 kBlue = IM_COL32(110, 170, 255, 255), kDark = IM_COL32(20, 40, 110, 255);
    const ImU32 kWhite = IM_COL32(255, 255, 255, 255), kYel = IM_COL32(255, 200, 0, 255);
    const ImU32 kPink = IM_COL32(215, 40, 110, 255);

    const float rowH = 11 * s, w = 150 * s;
    const int n = int(items_.size()) + 2;  // + APPLY, BACK
    const float h = (26 + n * 11 + 8) * s;
    const float x0 = (ds.x - w) * 0.5f, y0 = (ds.y - h) * 0.5f;

    // Panel: black, white border with a dark inner line.
    dl->AddRectFilled(ImVec2(x0 - 2 * s, y0 - 2 * s), ImVec2(x0 + w + 2 * s, y0 + h + 2 * s), kWhite);
    dl->AddRectFilled(ImVec2(x0 - s, y0 - s), ImVec2(x0 + w + s, y0 + h + s), IM_COL32(40, 40, 60, 255));
    dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + w, y0 + h), IM_COL32(0, 0, 0, 255));

    auto center = [&](const std::string& t, float y, float sc, ImU32 c, bool grad, ImU32 c2) {
      float tw = TextWidthPx(t) * sc;
      DrawGlyphs(dl, x0 + (w - tw) * 0.5f, y, sc, t, c, kDark, grad, c2);
    };

    if (state_ == State::kConfirm) {
      center("RESTART TO APPLY?", y0 + 22 * s, s, kBlue, false, 0);
      const char* opts[2] = {"YES", "NO"};
      for (int i = 0; i < 2; ++i) {
        float y = y0 + (42 + i * 14) * s;
        if (confirm_sel_ == i) dl->AddRectFilled(ImVec2(x0 - s, y - 2 * s), ImVec2(x0 + w + s, y + 9 * s), kPink);
        center(opts[i], y, s, kBlue, false, 0);
      }
      center("YES RELAUNCHES NOW", y0 + h - 14 * s, s * 0.5f, kBlue, false, 0);
      return alive_;
    }

    center("OPTIONS", y0 + 6 * s, s * 2, kWhite, true, kYel);

    for (int i = 0; i < n; ++i) {
      float y = y0 + (26 + i * 11) * s;
      if (i == sel_) dl->AddRectFilled(ImVec2(x0 - s, y - 2 * s), ImVec2(x0 + w + s, y + 9 * s), kPink);
      if (i < int(items_.size())) {
        Item& it = items_[i];
        DrawGlyphs(dl, x0 + 8 * s, y, s, it.name, kBlue, kDark, false, 0);
        std::string v = std::string("< ") + it.choices[it.idx].label + " >";
        float vw = TextWidthPx(v) * s;
        DrawGlyphs(dl, x0 + w - 8 * s - vw, y, s, v, i == sel_ ? kWhite : kBlue, kDark, false, 0);
      } else {
        center(i == int(items_.size()) ? "APPLY" : "BACK", y, s, kBlue, false, 0);
      }
    }
    return alive_;
  }

 private:
  enum class State { kList, kConfirm };

  // Reads the current values from scott_pilgrim.toml (top-level keys count as [ui]).
  void LoadCurrent() {
    std::map<std::string, std::string> kv;
    if (FILE* f = std::fopen("scott_pilgrim.toml", "rb")) {
      std::string sec, text;
      char buf[4096];
      size_t n;
      while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
      std::fclose(f);
      size_t pos = 0;
      while (pos < text.size()) {
        size_t e = text.find('\n', pos);
        if (e == std::string::npos) e = text.size();
        std::string line = text.substr(pos, e - pos);
        pos = e + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '[') { sec = line.substr(1, line.find(']') - 1); continue; }
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        auto trim = [](std::string& x) {
          while (!x.empty() && x.front() == ' ') x.erase(x.begin());
          while (!x.empty() && x.back() == ' ') x.pop_back();
          if (x.size() >= 2 && (x.front() == '\'' || x.front() == '"')) x = x.substr(1, x.size() - 2);
        };
        trim(k); trim(v);
        if (sec.empty() && (k == "window_width" || k == "window_height" || k == "fullscreen" || k == "aspect_ratio")) {
          if (!kv.count("ui." + k)) kv["ui." + k] = v;  // [ui] section overrides
        } else {
          kv[(sec.empty() ? k : sec + "." + k)] = v;
        }
      }
    }
    for (Item& it : items_) {
      std::string key = it.key, want;
      if (const Fx* fx = FindFx(key)) {
        it.idx = it.orig = fx->level;
        continue;
      }
      if (key == "ui.window_size") {
        if (kv.count("ui.window_width") && kv.count("ui.window_height"))
          want = kv["ui.window_width"] + "x" + kv["ui.window_height"];
      } else if (key == "app.skip_intro") {
        int v = 0;
        if (FILE* f = std::fopen("skip_intro.txt", "r")) {
          if (std::fscanf(f, "%d", &v) != 1) v = 0;
          std::fclose(f);
        }
        want = v ? "1" : "0";
      } else if (kv.count(key)) {
        want = kv[key];
      }
      if (want.empty()) continue;
      for (int i = 0; i < int(it.choices.size()); ++i)
        if (want == it.choices[i].value) it.idx = it.orig = i;
    }
  }

  void Close() { PostToggle(); }

  void HandleInput() {
    const WORD now = PadButtons();
    const WORD edge = WORD(now & ~pad_prev_);
    pad_prev_ = now;
    auto pressed = [edge](ImGuiKey k, WORD pad) {
      return ImGui::IsKeyPressed(k, true) || (edge & pad) != 0;
    };
    const bool up = pressed(ImGuiKey_UpArrow, XINPUT_GAMEPAD_DPAD_UP);
    const bool down = pressed(ImGuiKey_DownArrow, XINPUT_GAMEPAD_DPAD_DOWN);
    const bool accept = pressed(ImGuiKey_Enter, XINPUT_GAMEPAD_A);
    const bool back = pressed(ImGuiKey_Backspace, XINPUT_GAMEPAD_B) || ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    const int n = int(items_.size()) + 2;
    if (state_ == State::kConfirm) {
      if (up || down) confirm_sel_ ^= 1;
      if (accept) {
        if (confirm_sel_ == 0) RelaunchSelf();
        state_ = State::kList;
        Close();
      }
      if (back) state_ = State::kList;
      return;
    }
    if (up) sel_ = (sel_ + n - 1) % n;
    if (down) sel_ = (sel_ + 1) % n;
    int d = 0;
    if (pressed(ImGuiKey_LeftArrow, XINPUT_GAMEPAD_DPAD_LEFT)) d = -1;
    if (pressed(ImGuiKey_RightArrow, XINPUT_GAMEPAD_DPAD_RIGHT)) d = 1;
    if (d && sel_ < int(items_.size())) {
      Item& it = items_[sel_];
      int c = int(it.choices.size());
      it.idx = (it.idx + d + c) % c;
      if (Fx* fx = FindFx(it.key)) SaveFx(*fx, it.idx);  // live preview
    }
    if (accept) {
      if (sel_ == int(items_.size())) Apply();
      else if (sel_ == int(items_.size()) + 1) Close();
      else if (sel_ < int(items_.size())) {
        Item& it = items_[sel_];
        it.idx = (it.idx + 1) % int(it.choices.size());
        if (Fx* fx = FindFx(it.key)) SaveFx(*fx, it.idx);
      }
    }
    if (back) Close();
  }

  void Apply() {
    auto* reg = REX_INTERFACE(rex::ISettingsRegistry);
    if (!reg) return;
    bool needs_restart = false;
    std::string lang;
    for (Item& it : items_) {
      const std::string key = it.key;
      const std::string val = it.choices[it.idx].value;
      if (FindFx(key)) continue;  // already applied and saved
      if (key == "app.skip_intro") {  // read by the input hook at the next launch
        if (FILE* f = std::fopen("skip_intro.txt", "w")) {
          std::fputs(val.c_str(), f);
          std::fclose(f);
        }
        it.orig = it.idx;
        continue;
      }
      if (key == "ui.window_size") {
        size_t x = val.find('x');
        (void)reg->SetText("ui.window_width", val.substr(0, x));
        (void)reg->SetText("ui.window_height", val.substr(x + 1));
        continue;
      }
      if (key == "kernel.user_language") {  // locked while the title runs: written to the file below
        if (it.idx != it.orig) { lang = val; needs_restart = true; }
        it.orig = it.idx;
        continue;
      }
      auto r = reg->SetText(key, val);
      if (!r) REXLOG_WARN("options: cannot set {}", key);
      if (it.restart && it.idx != it.orig) needs_restart = true;
      it.orig = it.idx;
    }
    if (!reg->GetRestartPending().empty()) needs_restart = true;
    (void)rex::app::SaveSettings();
    PatchLanguage(lang);
    if (needs_restart) {
      state_ = State::kConfirm;
      confirm_sel_ = 0;
    } else {
      Close();
    }
  }

  rex::ui::IUISystem& ui_;
  std::vector<Item> items_;
  State state_ = State::kList;
  int sel_ = 0, confirm_sel_ = 0;
  bool alive_ = true;
  WORD pad_prev_ = 0;
};

std::unique_ptr<rex::ui::IDialog> Create(rex::ui::IUISystem& ui) { return std::make_unique<OptionsMenu>(ui); }

}  // namespace

void RegisterOptionsMenu(rex::ui::IUISystem& ui) {
  StartPadWatcher();
  LoadFx();
  ui.AddDialog(std::make_unique<ScreenFx>());
  static const rex::ui::OverlayConfig cfg{"options", rex::KeyChord{rex::VirtualKey::kF1}, &Create};
  auto r = ui.AddOverlays(std::span<const rex::ui::OverlayConfig>(&cfg, 1));
  if (!r) REXLOG_WARN("options: overlay registration failed");
}
