// scott_pilgrim - ReXGlue Recompiled Project

#include <rex/app/title_app.h>

#include "generated/default/scott_pilgrim_init.h"
#include "options_menu.h"

class ScottPilgrimApp : public rex::app::TitleApp {
 public:
  ScottPilgrimApp() : TitleApp("scott_pilgrim", GetRecompiledModule()) {}

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    // The SDK's SDL3 pad driver waits on the UI thread while holding the input lock: opening or
    // closing the F1 menu in game could deadlock. The XInput driver has no such path.
    (void)settings.SetText(rex::SettingLayer::kTitle, "hid.drivers", "xinput");
    // The game draws inside the console's title safe area (90%): crop that black frame away.
    (void)settings.SetText(rex::SettingLayer::kTitle, "gpu.xenos.present_safe_area_x", "90");
    (void)settings.SetText(rex::SettingLayer::kTitle, "gpu.xenos.present_safe_area_y", "90");
    (void)settings.SetText(rex::SettingLayer::kTitle, "gpu.xenos.present_allow_overscan_cutoff", "true");
    // The player owns the game: report the full-version license (0 would mean trial).
    (void)settings.SetText(rex::SettingLayer::kTitle, "kernel.license_mask", "1");
    // Always announce a 1080p display: with the window size as video mode, small windows kept a
    // black frame around the picture.
    (void)settings.SetText(rex::SettingLayer::kTitle, "ui.video_mode_width", "1920");
    (void)settings.SetText(rex::SettingLayer::kTitle, "ui.video_mode_height", "1080");
    return TitleApp::OnConfigure(settings);
  }

  // Quitting from the game's menu closes the window: skip the SDK's "restart or exit" prompt.
  // Data errors and crashes keep the prompt so they stay visible.
  void OnTitleExit(rex::kernel::TitleExitReason reason) override {
    if (reason == rex::kernel::TitleExitReason::kNormalExit || reason == rex::kernel::TitleExitReason::kHardExit) {
      RequestShutdown();
      return;
    }
    TitleApp::OnTitleExit(reason);
  }

  rex::Result<void> OnInit() override {
    auto r = TitleApp::OnInit();
    if (r) RegisterOptionsMenu(GetUI());
    return r;
  }
};

REX_TITLE_APP(ScottPilgrimApp)
