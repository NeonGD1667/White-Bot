#include <cstring>
#include "utils/safe_parse.hpp"
#include "../includes.hpp"
#include "surface_encoder.hpp"
#include "../ui/gpu_check.hpp"
#include "../ui/game_ui.hpp"
#include "../utils/subprocess.hpp"

#include <Geode/modify/CCCircleWave.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/utils/web.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace {
constexpr auto HDR_EXTRA_ARGS_LIBX265 =
    "-c:v libx265 -x265-params "
    "\"hdr-opt=1:repeat-headers=1:colorprim=bt2020:transfer=arib-std-b67:"
    "colormatrix=bt2020nc:master-display=(850039850)(65502300)"
    "(3540014600)(1563516450)(4000000050):max-cll=00\" "
    "-crf 12 -preset fast -pix_fmt yuv420p10le "
    "-color_primaries bt2020 -color_trc arib-std-b67 -colorspace bt2020nc";

constexpr auto HDR_EXTRA_ARGS_NVENC =
    "-c:v hevc_nvenc -rc vbr -cq 12 -b:v 0 -preset p5 -tune hq -tier high "
    "-pix_fmt p010le -profile:v main10 "
    "-bsf:v "
    "hevc_metadata=colour_primaries=9:transfer_characteristics=18:matrix_"
    "coefficients=14 "
    "-color_primaries bt2020 -color_trc arib-std-b67 -colorspace bt2020nc";

constexpr auto HDR_VIDEO_ARGS = "scale=out_color_matrix=bt709,eq=contrast=0.9";

// Đọc framebuffer đang bound vào buffer RGB24 (width * height * 3 byte).
//
// iOS dùng OpenGL ES 2: glReadPixels chỉ đảm bảo hỗ trợ GL_RGBA +
// GL_UNSIGNED_BYTE, đọc GL_RGB sẽ lỗi GL_INVALID_OPERATION. Vì vậy trên iOS
// đọc RGBA rồi bỏ kênh alpha; các nền tảng khác đọc thẳng RGB như cũ.
void readPixelsRGB24(int width, int height, std::vector<uint8_t> &out) {
#ifdef GEODE_IS_IOS
  static std::vector<uint8_t> rgba; // dùng lại giữa các frame, không cấp phát mới
  size_t pixels = static_cast<size_t>(width) * static_cast<size_t>(height);

  rgba.resize(pixels * 4);
  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

  uint8_t const *src = rgba.data();
  uint8_t *dst = out.data();

  for (size_t i = 0; i < pixels; ++i) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];

    src += 4;
    dst += 3;
  }
#else
  glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, out.data());
#endif
}
} // namespace

class $modify(CCParticleSystemQuad) {

  static CCParticleSystemQuad *create(const char *v1, bool v2) {
    CCParticleSystemQuad *ret = CCParticleSystemQuad::create(v1, v2);
    if (!Global::get().renderer.recording)
      return ret;

    if (std::string_view(v1) == "levelComplete01.plist" &&
        Mod::get()->getSavedValue<bool>("render_hide_levelcomplete"))
      ret->setVisible(false);

    return ret;
  }
};

class $modify(CCCircleWave) {

  static CCCircleWave *create(float v1, float v2, float v3, bool v4, bool v5) {
    CCCircleWave *ret = CCCircleWave::create(v1, v2, v3, v4, v5);

    if (!Global::get().renderer.recording ||
        !PlayLayer::get()->m_levelEndAnimationStarted)
      return ret;

    if (Mod::get()->getSavedValue<bool>("render_hide_levelcomplete"))
      ret->setVisible(false);

    return ret;
  }
};

class $modify(PlayLayer) {

  void showCompleteText() {
    PlayLayer::showCompleteText();
    if (!Global::get().renderer.recording)
      return;

    if (m_levelEndAnimationStarted &&
        Mod::get()->getSavedValue<bool>("render_hide_levelcomplete")) {
      for (CCNode *node : CCArrayExt<CCNode *>(getChildren())) {
        CCSprite *spr = typeinfo_cast<CCSprite *>(node);
        if (!spr)
          continue;
        if (!isSpriteFrameName(spr, "GJ_levelComplete_001.png"))
          continue;
        spr->setVisible(false);
      }
    }
  }
};

class $modify(EndLevelLayer) {

  void customSetup() {
    EndLevelLayer::customSetup();

    if (!PlayLayer::get())
      return;
    if (Global::get().renderer.recording &&
        PlayLayer::get()->m_levelEndAnimationStarted &&
        Mod::get()->getSavedValue<bool>("render_hide_endscreen")) {
      Loader::get()->queueInMainThread([this] { setVisible(false); });
    }
  }
};

class $modify(FMODAudioEngine) {

  void playEffect(std::string path, float speed, float p2, float volume) {
    if (path == "explode_11.ogg" && Global::get().renderer.recording)
      return;

    if (path != "playSound_01.ogg" || !Global::get().renderer.recordingAudio)
      FMODAudioEngine::playEffect(path, speed, p2, volume);
  }
};

class $modify(GJBaseGameLayer) {
  void processCommands(float dt, bool isHalfTick, bool isLastTick) {
    GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    auto &g = Global::get();

    PlayLayer *pl = PlayLayer::get();

    if ((!g.renderer.recording && !g.renderer.recordingAudio) || !pl)
      return;

    int frame = Global::getCurrentFrame();

    if (g.renderer.recording)
      return g.renderer.handleRecording(pl, frame);

    if (g.renderer.recordingAudio && !g.renderer.startedAudio) {
      return g.renderer.startAudio(pl);
    }

    if (g.renderer.recordingAudio)
      return g.renderer.handleAudioRecording(pl, frame);
  }
};

float leftOver = 0.f;

class $modify(CCScheduler) {

  void update(float dt) {
    Renderer &r = Global::get().renderer;
    if (!r.recording)
      return CCScheduler::update(dt);

    r.changeRes(false);

    using namespace std::literals;

    float newDt = 1.f / Global::getTPS();

    auto startTime = std::chrono::high_resolution_clock::now();
    int mult = static_cast<int>((dt + leftOver) / newDt);

    for (int i = 0; i < mult; ++i) {
      CCScheduler::update(newDt);
      if (std::chrono::high_resolution_clock::now() - startTime > 33.333ms) {
        mult = i + 1;
        break;
      }
    }

    leftOver += (dt - newDt * mult);

    r.changeRes(true);
  }
};

// true: embedded ffmpeg (wbffmpeg). false: Legacy Render (pipe to ffmpeg.exe, Windows only).
bool Renderer::shouldUseAPI() {
#ifdef GEODE_IS_WINDOWS
  return !Mod::get()->getSettingValue<bool>("render_legacy");
#elif defined(WB_FFMPEG_EMBEDDED)
  return true;
#else
  return false;
#endif
}

bool Renderer::toggle() {
  auto &g = Global::get();
  [[maybe_unused]] bool foundApi = wbffmpeg::isAvailable();
  asp::fs::Path ffmpegPath =
      Mod::get()->getSettingValue<asp::fs::Path>("ffmpeg_path");
  bool foundExe = asp::fs::exists(ffmpegPath) &&
                  wbfs::filename(ffmpegPath) == "ffmpeg.exe";

  g.renderer.usingApi = Renderer::shouldUseAPI();

  if (g.renderer.recording || g.renderer.recordingAudio) {
    g.renderer.recordingAudio ? g.renderer.stopAudio()
                              : g.renderer.stop(Global::getCurrentFrame());
  } else {

    if (!g.renderer.usingApi) {
#ifdef GEODE_IS_WINDOWS
      // Legacy Render: pipes frames to ffmpeg.exe
      if (!foundExe) {
        geode::createQuickPopup(
            "Error",
            "<cl>FFmpeg</c> not found, set the path to the .exe in mod "
            "settings (Legacy Render), or turn Legacy Render off.\nOpen "
            "download link?",
            "Cancel", "Yes", [](auto, bool btn2) {
              if (btn2) {
                FLAlertLayer::create("Info",
                                     "Unzip the downloaded file and look for "
                                     "<cl>ffmpeg.exe</c> in the 'bin' folder.",
                                     "Ok")
                    ->show();
                utils::web::openLinkInBrowser(
                    "https://www.gyan.dev/ffmpeg/"
                    "builds/ffmpeg-git-essentials.7z");
              }
            });
        return false;
      }

      g.renderer.ffmpegPath = ffmpegPath.string();
#else
      FLAlertLayer::create(
          "Error", "Rendering is not supported on this platform yet.", "Ok")
          ->show();
      return false;
#endif
    } else if (!foundApi) {
      FLAlertLayer::create(
          "Error", "No ffmpeg backend is available on this platform.", "Ok")
          ->show();
      return false;
    }

    if (!PlayLayer::get()) {
      FLAlertLayer::create("Warning",
                           "<cl>Open a level</c> to start rendering it.", "Ok")
          ->show();
      return false;
    }

    asp::fs::Path path =
        Mod::get()->getSettingValue<asp::fs::Path>("render_folder");

    if (asp::fs::exists(path))
      g.renderer.start();
    else {
      if (utils::file::createDirectoryAll(path).isOk())
        g.renderer.start();
      else {
        FLAlertLayer::create(
            "Error", "There was an error getting the renders folder. ID: 11",
            "Ok")
            ->show();
        return false;
      }
    }
  }

  Interface::updateLabels();

  return true;
}

void Renderer::start() {
  PlayLayer *pl = PlayLayer::get();
  GameManager *gm = GameManager::sharedState();
  Mod *mod = Mod::get();
  fmod = FMODAudioEngine::sharedEngine();

  if (auto v = wb::parseInt(mod->getSavedValue<std::string>("render_fps"), 1, 1000)) fps = *v;
  else { log::warn("render_fps invalid"); fps = 60; }
  codec = mod->getSavedValue<std::string>("render_codec");
  bitrate = mod->getSavedValue<std::string>("render_bitrate") + "M";
  extraArgs = mod->getSavedValue<std::string>("render_args");
  videoArgs = mod->getSavedValue<std::string>("render_video_args");
  extraAudioArgs = mod->getSavedValue<std::string>("render_audio_args");
  SFXVolume = mod->getSavedValue<double>("render_sfx_volume");
  musicVolume = mod->getSavedValue<double>("render_music_volume");
  stopAfter = geode::utils::numFromString<float>(
                  mod->getSavedValue<std::string>("render_seconds_after"))
                  .unwrapOr(0.f);
  audioMode = AudioMode::Off;
#ifdef GEODE_IS_WINDOWS
  // HDR extra args only exist in Legacy Render (ffmpeg.exe command line).
  bool renderHDR =
      !Renderer::shouldUseAPI() && mod->getSavedValue<bool>("render_hdr");
#else
  bool renderHDR = false;
#endif
  std::string extension =
      mod->getSavedValue<std::string>("render_file_extension");

  // homeless: Feature Toggles
  renderer.usingPBOs = mod->getSettingValue<bool>("homeless_pbo");
  usingMultithreading = mod->getSettingValue<bool>("homeless_multithreading");

  std::string hwAccel = mod->getSettingValue<std::string>("homeless_hw_accel");
  // Each platform only has its own hardware encoder
  bool deviceHw = false;
#ifdef GEODE_IS_WINDOWS
  if (hwAccel == "Device (mobile/Mac)") hwAccel = "CPU";
#else
  deviceHw = hwAccel == "Device (mobile/Mac)";
  hwAccel = "CPU";
#endif

  if (deviceHw) {
#ifdef GEODE_IS_ANDROID
    codec = "h264_mediacodec";
#else
    codec = "h264_videotoolbox";
#endif
  } else if (hwAccel == "NVIDIA (NVENC)") {
    codec = "h264_nvenc";
  } else if (hwAccel == "AMD (AMF)") {
    codec = "h264_amf";
  } else if (hwAccel == "Intel (QSV)") {
    codec = "h264_qsv";
  }

#ifdef GEODE_IS_WINDOWS
  if (renderHDR) {
    std::string hdr_codec_val =
        mod->getSavedValue<std::string>("render_hdr_codec", "NVENC");
    if (hdr_codec_val == "NVENC") {
      extraArgs = HDR_EXTRA_ARGS_NVENC;
    } else {
      extraArgs = HDR_EXTRA_ARGS_LIBX265;
    }
    videoArgs = HDR_VIDEO_ARGS;
  }
#endif

  usingAggressivePresets =
      mod->getSettingValue<bool>("homeless_aggressive_presets");
  usingManualVFlip = mod->getSettingValue<bool>("homeless_vflip_manual");
  usingZeroCopy = mod->getSettingValue<bool>("homeless_zero_copy");
  if (usingZeroCopy && !wb::zeroCopySupported()) {
    usingZeroCopy = false; // the setting is kept for PCs that have NVENC
    log::info("Zero-copy disabled: this GPU has no NVENC");
  }

  // Zero-copy path: require PBO capture + prefer GPU encode, skip CPU vflip filter when possible
  if (usingZeroCopy) {
    renderer.usingPBOs = true;
    usingMultithreading = true;
    usingManualVFlip = true; // flip once while mapping PBO — skip FFmpeg vflip filter
    framePool.clear();
    frameBytes = 0;
#ifdef GEODE_IS_WINDOWS
    if (hwAccel == "CPU") {
      hwAccel = "NVIDIA (NVENC)";
      codec = "h264_nvenc";
      log::info("Zero-copy: auto-selected NVENC + triple-PBO capture");
    } else
#endif
    {
      log::info("Zero-copy: PBO={} HW={} codec={}",
                renderer.usingPBOs, hwAccel, codec);
    }
  }

  if (mod->getSavedValue<bool>("render_only_song"))
    audioMode = AudioMode::Song;
  if (mod->getSavedValue<bool>("render_record_audio"))
    audioMode = AudioMode::Record;

  auto now = std::chrono::system_clock::now();
  auto duration = now.time_since_epoch();
  auto timestamp =
      std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();

  std::string filename =
      fmt::format("render_{}_{}{}", std::string_view(pl->m_level->m_levelName),
                  std::to_string(timestamp), extension);
  std::string path =
      (Mod::get()->getSettingValue<asp::fs::Path>("render_folder") /
       filename)
          .string();

  if (auto v = wb::parseInt(mod->getSavedValue<std::string>("render_width2"), 16, 16384)) width = *v;
  else { log::warn("render_width invalid"); width = 1920; }
  if (auto v = wb::parseInt(mod->getSavedValue<std::string>("render_height"), 16, 16384)) height = *v;
  else { log::warn("render_height invalid"); height = 1080; }

  if (width % 2 != 0)
    width++;
  if (height % 2 != 0)
    height++;

  renderer.width = width;
  renderer.height = height;
  ogRes = cocos2d::CCEGLView::get()->getDesignResolutionSize();
  ogScaleX = cocos2d::CCEGLView::get()->m_fScaleX;
  ogScaleY = cocos2d::CCEGLView::get()->m_fScaleY;

  dontRender = true;
  recording = true;
  frameHasData = false;
  levelFinished = false;
  startedAudio = false;
  timeAfter = 0.f;
  finishFrame = 0;
  pauseAttempts = 0;
  lastFrame_t = extra_t = 0;

  if (!pl->m_levelEndAnimationStarted && pl->m_isPaused)
    Global::get().restart = true;

  if (Global::get().state != state::playing &&
      !Global::get().macro.inputs.empty())
    Macro::togglePlaying();

  std::string songFile = pl->m_level->getAudioFileName();
  if (pl->m_level->m_songID == 0) {
    songFile = cocos2d::CCFileUtils::sharedFileUtils()->fullPathForFilename(
        songFile.c_str(), false);
  }
  // Online/Newgrounds: getAudioFileName usually returns absolute path under songs folder
  if (!songFile.empty() && songFile.find(':') == std::string::npos && songFile[0] != '/' && songFile[0] != '\\') {
    auto full = cocos2d::CCFileUtils::sharedFileUtils()->fullPathForFilename(
        songFile.c_str(), false);
    if (!full.empty())
      songFile = full;
  }
  if (songFile.empty() || !asp::fs::exists(songFile)) {
    log::warn("Render: song file missing or empty ('{}') — audio mix may be skipped",
              songFile);
  }

  float songOffset = pl->m_levelSettings->m_songOffset +
                     (fmod->m_musicOffset / 1000.f) +
                     (levelStartFrame / Global::getTPS());
  bool fadeIn = pl->m_levelSettings->m_fadeIn;
  bool fadeOut = pl->m_levelSettings->m_fadeOut;
  int bitrateApi = geode::utils::numFromString<int64_t>(
                       mod->getSavedValue<std::string>("render_bitrate"))
                       .unwrapOr(30) *
                   1000000;

  currentFrame.resize(width * height * 3, 0);
  renderedFrames.clear();
  renderer.begin();
  changeRes(false);

#ifdef WB_FFMPEG_EMBEDDED
  ffmpeg::RenderSettings settings;
  settings.m_pixelFormat = ffmpeg::PixelFormat::RGB24;
  settings.m_codec = codec;
  settings.m_bitrate = bitrateApi;
  settings.m_width = width;
  settings.m_height = height;
  settings.m_fps = fps;
  settings.m_outputFile = path;
  settings.m_colorspaceFilters = videoArgs;
  // Hardware encoders take NV12, which the colorspace filter rejects
  if (deviceHw)
    settings.m_colorspaceFilters = "";

  // homeless: API-specific settings
  if (usingManualVFlip) {
    settings.m_doVerticalFlip = false;
  }

  if (hwAccel == "NVIDIA (NVENC)") {
    settings.m_hardwareAccelerationType =
        ffmpeg::HardwareAccelerationType::CUDA;
  } else if (hwAccel == "AMD (AMF)" || hwAccel == "Intel (QSV)") {
    // D3D11VA device for AMF/QSV on Windows when zero-copy is requested
    if (usingZeroCopy) {
      settings.m_hardwareAccelerationType =
          ffmpeg::HardwareAccelerationType::D3D11VA;
    }
  }

  if (usingZeroCopy &&
      settings.m_hardwareAccelerationType ==
          ffmpeg::HardwareAccelerationType::NONE) {
    log::warn("Zero-copy requested but no HW device selected; encoding stays on CPU");
  }
#endif

  if (!Mod::get()->setSavedValue("first_render_", true)) {
    FLAlertLayer::create("Warning",
                         "If you have a macro for the level, <cl>let it "
                         "run</c> to allow the level to render.",
                         "Ok")
        ->show();
  }

  // Samples blended into one output frame, limited by how often the game ticks
  int const maxSamples = std::max(1, static_cast<int>(Global::getTPS() / fps));
  blurSamples = std::clamp(
      static_cast<int>(mod->getSettingValue<int64_t>("render_motion_blur")), 1, maxSamples);

#ifdef WB_ZERO_COPY
  g_surfaceMode = false;
  if (usingZeroCopy) {
    float mbps = geode::utils::numFromString<float>(
        mod->getSavedValue<std::string>("render_bitrate")).unwrapOr(12.f);
    g_surfaceMode = g_surfaceEncoder.start(
        width, height, fps, static_cast<int>(mbps * 1000000.f), path);
    if (g_surfaceMode) {
      blurSamples = 1;
      usingMultithreading = true; // lets the waiting thread sleep
      log::info("Zero-copy: frames go straight to the hardware encoder");
    } else {
      log::warn("Zero-copy surface unavailable, using the normal encoder");
    }
  }
#endif

  busy = true;
  std::thread([&, path, songFile, songOffset, fadeIn, fadeOut, extension,
               renderHDR, bitrateApi
#ifdef WB_FFMPEG_EMBEDDED
               ,
               settings
#endif
  ]() {
    struct Done { std::atomic<bool>& flag; ~Done() { flag = false; } } done{busy};
    if (!codec.empty())
      codec = "-c:v " + codec + " ";
    if (!bitrate.empty())
      bitrate = "-b:v " + bitrate + " ";
    if (extraArgs.empty())
      extraArgs = "-pix_fmt yuv420p";

    if (usingAggressivePresets && !renderHDR) {
      extraArgs += " -preset ultrafast -tune zerolatency -crf 20";
    }

    if (videoArgs.empty())
      videoArgs = "colorspace=all=bt709:iall=bt470bg:fast=1";

    float fadeInTime =
        geode::utils::numFromString<float>(
            Mod::get()->getSavedValue<std::string>("render_fade_in_time"))
            .unwrapOr(0.f);
    bool fadeInVideo =
        Mod::get()->getSavedValue<bool>("render_fade_in") && fadeInTime != 0.f;
    float fadeOutTime =
        geode::utils::numFromString<float>(
            Mod::get()->getSavedValue<std::string>("render_fade_out_time"))
            .unwrapOr(0.f);
    bool fadeOutVideo = Mod::get()->getSavedValue<bool>("render_fade_out") &&
                        fadeOutTime != 0.f;

    std::string fadeArgs;
    std::string command;
#ifdef GEODE_IS_WINDOWS
    subprocess::Popen process;
#endif

    if (fadeInVideo)
      fadeArgs = fmt::format(",fade=t=in:st=0:d={}", fadeInTime);

    bool surfaceMode = false;
#ifdef WB_ZERO_COPY
    surfaceMode = g_surfaceMode;
#endif
    if (surfaceMode) {
      // Frames are encoded on the main thread
    } else if (usingApi) {
#ifdef WB_FFMPEG_EMBEDDED
      auto initSettings = settings;
      auto res = ffmpeg.init(initSettings);
      if (res.isErr() && !initSettings.m_colorspaceFilters.empty()) {
        std::string err = res.unwrapErr();
        // Some mobile FFmpeg builds don't support colorspace options.
        if (err.find("Could not create colorspace") != std::string::npos ||
            err.find("Option not found") != std::string::npos) {
          initSettings.m_colorspaceFilters = "";
          res = ffmpeg.init(initSettings);
          if (res.isOk()) {
            Loader::get()->queueInMainThread([] {
              Notification::create("Render: disabled Video Args fallback",
                                   NotificationIcon::Warning)
                  ->show();
            });
          }
        }
      }
      // Fall back to x264 if a hardware encoder cannot be opened
      auto const& hw = initSettings.m_codec;
      if (res.isErr() && (hw.ends_with("_nvenc") || hw.ends_with("_amf") ||
                          hw.ends_with("_qsv") || hw.ends_with("_mediacodec") ||
                          hw.ends_with("_videotoolbox"))) {
        log::warn("{} failed, using libx264: {}", hw, res.unwrapErr());
        initSettings.m_codec = "libx264";
        res = ffmpeg.init(initSettings);
        if (res.isOk()) {
          Loader::get()->queueInMainThread([] {
            Notification::create("GPU encoder unavailable, rendering on CPU",
                                 NotificationIcon::Warning)
                ->show();
          });
        }
      }
      if (res.isErr()) {
        std::string err = res.unwrapErr();
        Loader::get()->queueInMainThread([err] {
          FLAlertLayer::create(
              "Error",
              fmt::format("FFmpeg API failed to initialize:\n{}", err).c_str(),
              "Ok")
              ->show();
        });

        audioMode = AudioMode::Off;
        return stop();
      }
#endif
    } else {
#ifdef GEODE_IS_WINDOWS
      std::string actualVideoFilter =
          usingManualVFlip ? videoArgs : "vflip," + videoArgs;
      if (fadeArgs.length() > 0)
        actualVideoFilter += "," + fadeArgs;

      command = fmt::format("\"{}\" -y -f rawvideo -pix_fmt rgb24 -s {}x{} -r "
                            "{} -i - {}{}{} -vf \"{}\" -an \"{}\" ",
                            ffmpegPath, std::to_string(width),
                            std::to_string(height), std::to_string(fps), codec,
                            bitrate, extraArgs, actualVideoFilter, path);

      log::info("Executing: {}", command);

      process = subprocess::Popen(command);
#endif
    }

    std::vector<uint16_t> blurSum;
    unsigned blurCount = 0;

    // homeless: Multithreaded frame pulling
    while (recording || pause || recordingAudio || frameHasData ||
           (!frameQueue.empty() && usingMultithreading)) {
      lock.lock();
      std::vector<uint8_t> frame;
      bool popped = false;

      if (usingMultithreading) {
        if (!frameQueue.empty()) {
          frame = std::move(frameQueue.front());
          frameQueue.pop();
          popped = true;
        }
      } else if (frameHasData) {
        frame = currentFrame;
        frameHasData = false;
        popped = true;
      }
      lock.unlock();

      if (popped && blurSamples > 1) {
        blurSum.resize(frame.size(), 0);
        for (size_t i = 0; i < frame.size(); ++i)
          blurSum[i] += frame[i];

        if (++blurCount < blurSamples) {
          if (usingZeroCopy || usingMultithreading)
            releaseFrameBuffer(std::move(frame));
          continue;
        }

        for (size_t i = 0; i < frame.size(); ++i)
          frame[i] = static_cast<uint8_t>(blurSum[i] / blurCount);
        std::fill(blurSum.begin(), blurSum.end(), 0);
        blurCount = 0;
      }

      if (popped) {
        if (usingApi) {
#ifdef WB_FFMPEG_EMBEDDED
          auto res = ffmpeg.writeFrame(frame);
          if (res.isErr()) {
            std::string err = res.unwrapErr();
            Loader::get()->queueInMainThread([err] {
              FLAlertLayer::create(
                  "Error", fmt::format("FFmpeg API failed:\n{}", err).c_str(), "Ok")
                  ->show();
            });

            audioMode = AudioMode::Off;
            stop();
            break;
          }
#endif
        }
#ifdef GEODE_IS_WINDOWS
        else
          process.m_stdin.write(frame.data(), frame.size());
#endif
        // Return buffer to pool (zero-copy path)
        if (usingZeroCopy || usingMultithreading)
          releaseFrameBuffer(std::move(frame));
      } else {
        // If the queue is empty, wait slightly before checking again
        if (usingMultithreading) {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
      }
    }

    if (surfaceMode) {
#ifdef WB_ZERO_COPY
      // EGL belongs to the main thread: finish there and wait for the file
      std::atomic<bool> done = false;
      Loader::get()->queueInMainThread([&done] {
        g_surfaceEncoder.finish();
        done = true;
      });
      while (!done)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
#endif
    } else if (usingApi) {
#ifdef WB_FFMPEG_EMBEDDED
      ffmpeg.stop();
#endif
    } else {
#ifdef GEODE_IS_WINDOWS
      if (process.close()) {
        Loader::get()->queueInMainThread([] {
          FLAlertLayer::create(
              "Error",
              "There was an error saving the render. Wrong render Args.", "Ok")
              ->show();
        });
        return;
      }
#endif
    }

    Loader::get()->queueInMainThread([] {
      Notification::create("Saving Render...", NotificationIcon::Loading)
          ->show();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    asp::fs::Path recordedAudioFile =
        Mod::get()->getSaveDir() / "fmodoutput.wav";
    asp::fs::Path recordedAudioLegacy = "fmodoutput.wav";

    if (!asp::fs::exists(recordedAudioFile) &&
        asp::fs::exists(recordedAudioLegacy)) {
      if (!wbfs::rename(recordedAudioLegacy, recordedAudioFile))
        recordedAudioFile = recordedAudioLegacy;
    }

    if (audioMode == AudioMode::Record &&
        !asp::fs::exists(recordedAudioFile) &&
        asp::fs::exists(songFile))
      audioMode = AudioMode::Song;

    if ((SFXVolume == 0.f && musicVolume == 0.f) ||
        audioMode == AudioMode::Off ||
        (audioMode == AudioMode::Song && !asp::fs::exists(songFile)) ||
        (audioMode == AudioMode::Record &&
         !asp::fs::exists(recordedAudioFile))) {
      if (audioMode != AudioMode::Off) {
        Loader::get()->queueInMainThread([] {
          FLAlertLayer::create("Error", "Audio file not found.", "Ok")->show();
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
      }

      Loader::get()->queueInMainThread([] {
        Notification::create("Render Saved Without Audio",
                             NotificationIcon::Success)
            ->show();
        if (!Mod::get()->getSavedValue<bool>("render_hide_endscreen"))
          return;
        if (PlayLayer *pl = PlayLayer::get())
          if (EndLevelLayer *layer = pl->getChildByType<EndLevelLayer>(0))
            layer->setVisible(true);
      });

      return;
    }

    asp::fs::Path tempPath =
        wbfs::parent(path) / ("temp_" + wbfs::filename(path));
    asp::fs::Path tempPathAudio =
        (Mod::get()->getSaveDir() / "temp_audio_file.wav");

    if (usingApi) {
#ifdef WB_FFMPEG_EMBEDDED
      std::string file =
          audioMode == AudioMode::Song ? songFile : recordedAudioFile.string();
      auto res = wbffmpeg::Mixer::mixVideoAudio(
    path, file, wbfs::toStd(tempPath)
);
      if (res.isErr()) {
        // Show (and log) the real reason; the message used to end right after the colon.
        std::string error = std::string(res.unwrapErr());
        log::error("FFmpeg failed to add audio (audio '{}', video '{}'): {}",
                   file, path, error);

        Loader::get()->queueInMainThread([error] {
          FLAlertLayer::create(
              "Error", fmt::format("FFmpeg failed to add audio:\n{}", error),
              "Ok")
              ->show();
        });
        return;
      }
#endif
    } else {
#ifdef GEODE_IS_WINDOWS

      double totalTime = lastFrame_t;
      if (fadeOutTime > totalTime)
        fadeOutTime = totalTime / 2;
      float fadeOutStart = totalTime - fadeOutTime;

      if (fadeOutVideo) {
        command = fmt::format("\"{}\" -i \"{}\" -vf \"fade=t=out:st={}:d={}\" "
                              "{}{}-c:a copy \"{}\"",
                              ffmpegPath, path, fadeOutStart,
                              std::to_string(fadeOutTime), codec, bitrate,
                              path + "_temp" + extension);

        log::info("Executing (Fade Out): {}", command);
        process = subprocess::Popen(command);
        if (!process.close()) {
          if (asp::fs::exists(path) && !wbfs::remove(path))
            log::warn("Failed to remove old render file.");
          else if (!wbfs::rename(path + "_temp" + extension, path))
            log::warn("Failed to rename temp render file.");
        } else
          log::debug("Fade Out Error xD");
      }

      if (audioMode == AudioMode::Record) {
        command =
            fmt::format("\"{}\" -i \"{}\" -acodec pcm_s16le "
                        "-ar 44100 -ac 2 \"{}\"",
                        ffmpegPath, recordedAudioFile.string(), tempPathAudio.string());

        process = subprocess::Popen(command); // Fix ffmpeg not reading it
        if (process.close()) {
          Loader::get()->queueInMainThread([] {
            FLAlertLayer::create(
                "Error", "There was an error adding the song. ID: 140", "Ok")
                ->show();
          });
          return;
        }
      }

      {

        std::string fadeInString;
        if ((fadeIn && audioMode == AudioMode::Song) || fadeInVideo)
          fadeInString =
              fmt::format(", afade=t=in:d={}",
                          fadeInVideo ? std::to_string(fadeInTime) : "2");

        std::string fadeOutString;
        if ((fadeOut && audioMode == AudioMode::Song) || fadeOutVideo)
          fadeOutString = fmt::format(
              ", afade=t=out:d={}:st={}",
              fadeOutVideo ? std::to_string(fadeOutTime) : "2",
              fadeOutVideo ? fadeOutStart : totalTime - timeAfter - 3.5f);

        std::string file =
            audioMode == AudioMode::Song ? songFile : tempPathAudio.string();
        float offset = audioMode == AudioMode::Song
                           ? songOffset
                           : (isPlatformer ? 0.28f : 0.f);

        if (!extraAudioArgs.empty())
          extraAudioArgs += " ";

        std::string volume = audioMode == AudioMode::Song
                                 ? fmt::format(",volume={:.2f}", musicVolume)
                                 : "";

        command = fmt::format(
            "\"{}\" -y -ss {} -i \"{}\" -i \"{}\" -t {} -c:v copy {} -filter:a "
            "\"[1:a]adelay=0|0{}{}{}\" \"{}\"",
            ffmpegPath, offset, file, path, totalTime, extraAudioArgs,
            fadeInString, fadeOutString, volume, tempPath.string());

        log::info("Executing (Audio): {}", command);

        auto process = subprocess::Popen(command);
        if (process.close()) {
          Loader::get()->queueInMainThread([] {
            FLAlertLayer::create(
                "Error",
                "There was an error adding the song. Wrong Audio Args.", "Ok")
                ->show();
          });
          return;
        }
      }

#endif
    }

    if (asp::fs::exists(path) && !wbfs::remove(path))
      log::warn("Failed to remove old render file.");
    else if (!wbfs::rename(tempPath, path))
      log::warn("Failed to rename temp render file.");

    if (asp::fs::exists(tempPathAudio) && !wbfs::remove(tempPathAudio))
      log::warn("Failed to remove temp audio file.");

    if (asp::fs::exists(recordedAudioFile) && !wbfs::remove(recordedAudioFile))
      log::warn("Failed to remove fmod audio file.");

    wbfs::remove(recordedAudioLegacy);

    Loader::get()->queueInMainThread([] {
      Notification::create("Render Saved With Audio", NotificationIcon::Success)
          ->show();
    });
  }).detach();
}

void Renderer::stop(int frame) {
  renderedFrames.clear();
  finishFrame = Global::getCurrentFrame();
  pause = true;
  recording = false;
  timeAfter = 0.f;

  if (PlayLayer *pl = PlayLayer::get()) {

    if (pl->m_isPaused && audioMode == AudioMode::Record) {
      if (PauseLayer *layer = Global::getPauseLayer()) {
        CCScene *scene = CCDirector::sharedDirector()->getRunningScene();
        if (RecordLayer *DllBot = scene->getChildByType<RecordLayer>(0))
          DllBot->onClose(nullptr);

        layer->onResume(nullptr);
      }
    } else if (pl->m_levelEndAnimationStarted) {
      finishFrame = 0;
      levelFinished = true;
    }

  } else
    audioMode = AudioMode::Off;

  if (audioMode == AudioMode::Record) {
    recordingAudio = true;
    dontRecordAudio = true;
    Notification::create("Recording Audio...", NotificationIcon::Loading)
        ->show();
  }

  pause = false;
  changeRes(true);
}

void Renderer::changeRes(bool og) {
  cocos2d::CCEGLView *view = cocos2d::CCEGLView::get();
  cocos2d::CCSize res = {0, 0};
  float scaleX = 1.f;
  float scaleY = 1.f;

  res =
      og ? ogRes : CCSize(320.f * (width / static_cast<float>(height)), 320.f);
  scaleX = og ? ogScaleX : (width / res.width);
  scaleY = og ? ogScaleY : (height / res.height);

  if (res == CCSize(0, 0) && !og)
    return changeRes(true);

  CCDirector::sharedDirector()->m_obWinSizeInPoints = res;
  view->setDesignResolutionSize(res.width, res.height,
                                ResolutionPolicy::kResolutionExactFit);
  view->m_fScaleX = scaleX;
  view->m_fScaleY = scaleY;
}

void MyRenderTexture::begin() {
  if (Global::get().renderer.usingApi) {
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old_fbo);

    texture = new CCTexture2D();
    {
#ifdef GEODE_IS_IOS
      // iOS (OpenGL ES 2): render vào texture RGBA8 - định dạng color-renderable
      // an toàn - và đọc lại bằng GL_RGBA (xem readPixelsRGB24).
      constexpr size_t kBytesPerPixel = 4;
      constexpr auto kPixelFormat = kCCTexture2DPixelFormat_RGBA8888;
#else
      constexpr size_t kBytesPerPixel = 3;
      constexpr auto kPixelFormat = kCCTexture2DPixelFormat_RGB888;
#endif
      size_t dataSize = static_cast<size_t>(width) *
                        static_cast<size_t>(height) * kBytesPerPixel;

      std::unique_ptr<char, void (*)(void *)> data(
          static_cast<char *>(malloc(dataSize)), free);
      memset(data.get(), 0, dataSize);
      texture->initWithData(
          data.get(), kPixelFormat, width, height,
          CCSize(static_cast<float>(width), static_cast<float>(height)));
    }

    glGetIntegerv(GL_RENDERBUFFER_BINDING, &old_rbo);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // GL_COLOR_ATTACHMENT0 (không có hậu tố _EXT): có trên cả desktop và OpenGL ES.
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, texture->getName(), 0);

    texture->setAliasTexParameters();

    texture->autorelease();

    glBindRenderbuffer(GL_RENDERBUFFER, old_rbo);
    glBindFramebuffer(GL_FRAMEBUFFER, old_fbo);

    if (usingPBOs) {
#ifndef GEODE_IS_MOBILE
      glGenBuffers(kPboCount, pbo);
      size_t const bytes = static_cast<size_t>(width) * height * 3;
      for (int i = 0; i < kPboCount; i++) {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[i]);
        glBufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(bytes), 0,
                     GL_STREAM_READ);
      }
      glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
      pboIndex = 0;
      mapIndex = kPboCount - 1; // map the oldest slot
      pboWarmup = 0;
#endif
    }

#ifdef GEODE_IS_WINDOWS
  } else {
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &old_fbo);

    texture = new CCTexture2D();
    {
      auto data = malloc(width * height * 3);
      memset(data, 0, width * height * 3);
      texture->initWithData(
          data, kCCTexture2DPixelFormat_RGB888, width, height,
          CCSize(static_cast<float>(width), static_cast<float>(height)));
      free(data);
    }

    glGetIntegerv(GL_RENDERBUFFER_BINDING_EXT, &old_rbo);

    glGenFramebuffersEXT(1, &fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);

    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT,
                              GL_TEXTURE_2D, texture->getName(), 0);

    texture->setAliasTexParameters();

    texture->autorelease();

    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, old_rbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, old_fbo);

    if (usingPBOs) {
      glGenBuffers(kPboCount, pbo);
      size_t const bytes = static_cast<size_t>(width) * height * 3;
      for (int i = 0; i < kPboCount; i++) {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[i]);
        glBufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(bytes), 0,
                     GL_STREAM_READ);
      }
      glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
      pboIndex = 0;
      mapIndex = kPboCount - 1;
      pboWarmup = 0;
    }
  }
#else
  }
#endif
}

static void copyOrFlipRGB(GLubyte const* src, uint8_t* dst,
                          unsigned width, unsigned height, bool flip) {
  size_t const row = static_cast<size_t>(width) * 3;
  size_t const total = row * height;
  if (!flip) {
    std::memcpy(dst, src, total);
    return;
  }
  for (unsigned y = 0; y < height; ++y)
    std::memcpy(dst + y * row, src + (height - 1 - y) * row, row);
}

void MyRenderTexture::capture(std::mutex &lock, std::vector<uint8_t> &data,
                              volatile bool &hasData, bool flipVertical) {
  CCDirector *director = CCDirector::sharedDirector();
  PlayLayer *pl = PlayLayer::get();

  if (Global::get().renderer.usingApi) {
    glViewport(0, 0, width, height);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    pl->visit();

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    lock.lock();

    if (usingPBOs) {
#ifndef GEODE_IS_MOBILE
      // Issue async read into the current pack buffer
      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[pboIndex]);
      glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, 0);

      // Map the oldest PBO (2 frames behind with triple-buffer)
      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[mapIndex]);
      GLubyte *src = static_cast<GLubyte *>(
          glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY));
      if (src) {
        if (pboWarmup >= kPboCount - 1) {
          if (data.size() < static_cast<size_t>(width) * height * 3)
            data.resize(static_cast<size_t>(width) * height * 3);
          copyOrFlipRGB(src, data.data(), width, height, flipVertical);
          hasData = true;
        }
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
      }
      glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

      if (pboWarmup < kPboCount)
        ++pboWarmup;
      // Rotate: mapIndex trails write index by (kPboCount-1)
      pboIndex = (pboIndex + 1) % kPboCount;
      mapIndex = (pboIndex + 1) % kPboCount;
#else
      hasData = true;
      readPixelsRGB24(width, height, data);
      if (flipVertical && hasData) {
        // rare mobile path: in-place row swap via temp row
        size_t row = static_cast<size_t>(width) * 3;
        std::vector<uint8_t> tmp(row);
        for (unsigned y = 0; y < height / 2; ++y) {
          auto* a = data.data() + y * row;
          auto* b = data.data() + (height - 1 - y) * row;
          std::memcpy(tmp.data(), a, row);
          std::memcpy(a, b, row);
          std::memcpy(b, tmp.data(), row);
        }
      }
#endif
    } else {
      hasData = true;
      readPixelsRGB24(width, height, data);
      if (flipVertical && hasData) {
        size_t row = static_cast<size_t>(width) * 3;
        std::vector<uint8_t> tmp(row);
        for (unsigned y = 0; y < height / 2; ++y) {
          auto* a = data.data() + y * row;
          auto* b = data.data() + (height - 1 - y) * row;
          std::memcpy(tmp.data(), a, row);
          std::memcpy(a, b, row);
          std::memcpy(b, tmp.data(), row);
        }
      }
    }

    lock.unlock();

    glBindFramebuffer(GL_FRAMEBUFFER, old_fbo);
    director->setViewport();
#ifdef GEODE_IS_WINDOWS
  } else {
    glViewport(-1, 1.0, width, height);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &old_fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);

    pl->visit();

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    lock.lock();

    if (usingPBOs) {
      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[pboIndex]);
      glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, 0);

      glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[mapIndex]);
      GLubyte *src = static_cast<GLubyte *>(
          glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY));
      if (src) {
        if (pboWarmup >= kPboCount - 1) {
          if (data.size() < static_cast<size_t>(width) * height * 3)
            data.resize(static_cast<size_t>(width) * height * 3);
          copyOrFlipRGB(src, data.data(), width, height, flipVertical);
          hasData = true;
        }
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
      }
      glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

      if (pboWarmup < kPboCount)
        ++pboWarmup;
      pboIndex = (pboIndex + 1) % kPboCount;
      mapIndex = (pboIndex + 1) % kPboCount;
    } else {
      hasData = true;
      glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    }

    lock.unlock();

    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, old_fbo);
    director->setViewport();
  }
#else
  }
#endif
}

std::vector<uint8_t> Renderer::acquireFrameBuffer() {
  frameBytes = static_cast<size_t>(width) * height * 3;
  lock.lock();
  if (!framePool.empty()) {
    auto buf = std::move(framePool.back());
    framePool.pop_back();
    lock.unlock();
    if (buf.size() != frameBytes)
      buf.assign(frameBytes, 0);
    return buf;
  }
  lock.unlock();
  return std::vector<uint8_t>(frameBytes, 0);
}

void Renderer::releaseFrameBuffer(std::vector<uint8_t>&& buf) {
  if (buf.empty()) return;
  lock.lock();
  if (framePool.size() < 8)
    framePool.push_back(std::move(buf));
  lock.unlock();
}

void Renderer::captureFrame() {
  bool const flip = usingManualVFlip;

#ifdef WB_ZERO_COPY
  if (g_surfaceMode) {
    g_surfaceEncoder.frame([] {
      if (auto* pl = PlayLayer::get())
        pl->visit();
    });
    return;
  }
#endif

  if (usingMultithreading) {
    // Bound queue depth; tighter when zero-copy to keep latency low
    size_t const maxQ = usingZeroCopy ? 12u : 30u;
    while (frameQueue.size() > maxQ && recording) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    auto tempFrame = acquireFrameBuffer();
    bool tempHasData = false;
    // Flip happens inside PBO map copy — no second full-frame buffer
    renderer.capture(lock, tempFrame, tempHasData, flip);

    if (tempHasData) {
      lock.lock();
      frameQueue.push(std::move(tempFrame));
      lock.unlock();
    } else {
      releaseFrameBuffer(std::move(tempFrame));
    }
  } else {
    while (frameHasData) {
    }
    renderer.capture(lock, currentFrame, frameHasData, flip);
  }
}

void Renderer::handleRecording(PlayLayer *pl, int frame) {
  if (!pl)
    stop(frame);
  isPlatformer = pl->m_levelSettings->m_platformerMode;
  if (dontRender || pl->m_player1->m_isDead)
    return;

  auto &g = Global::get();
  if (renderedFrames.contains(frame) && frame > 10)
    return;

  renderedFrames.insert(frame);

  if (!pl->m_hasCompletedLevel || timeAfter < stopAfter) {

    float dt = 1.f / static_cast<double>(fps);
    if (pl->m_hasCompletedLevel) {
      timeAfter += dt;
      levelFinished = true;
    }

    float time = pl->m_gameState.m_levelTime + extra_t - lastFrame_t;
    float const step = dt / static_cast<float>(blurSamples);
    if (time >= step - 0.0001f) {
      extra_t = time - step;
      lastFrame_t = pl->m_gameState.m_levelTime;

      int correctMusicTime =
          static_cast<int>((frame / static_cast<float>(Global::getTPS()) +
                            pl->m_levelSettings->m_songOffset) *
                           1000);
      correctMusicTime += fmod->m_musicOffset;

      if (fmod->getMusicTimeMS(0) - correctMusicTime >= 110)
        fmod->setMusicTimeMS(correctMusicTime, true, 0);

      captureFrame();
    }
  } else
    stop(frame);
}

bool Renderer::tryPause() {
  if (!recordingAudio)
    return true;

  pauseAttempts++;

  if (pauseAttempts > 5) {
    pauseAttempts = 0;
    stopAudio();
    return true;
  }

  return false;
}

void Renderer::startAudio(PlayLayer *pl) {
  EndLevelLayer *endLevelLayer = pl->getChildByType<EndLevelLayer>(0);
  if (dontRecordAudio)
    return;

  if (pl->m_levelEndAnimationStarted && endLevelLayer != nullptr) {
#ifdef GEODE_IS_IOS
    // iOS: CCKeyboardDispatcher không có binding trong Geode (hàm không có địa
    // chỉ iOS -> lỗi link), nên gọi thẳng handler phím của EndLevelLayer.
    endLevelLayer->keyDown(enumKeyCodes::KEY_Space, 0.0);
#else
    CCKeyboardDispatcher::get()->dispatchKeyboardMSG(enumKeyCodes::KEY_Space,
                                                     true, false, 0.0);
    CCKeyboardDispatcher::get()->dispatchKeyboardMSG(enumKeyCodes::KEY_Space,
                                                     false, false, 0.0);
#endif
  } else if (!pl->m_levelEndAnimationStarted) {

    if (!pl->m_isPaused)
      pl->pauseGame(false);

    if (Global::get().state != state::playing)
      Macro::togglePlaying();

    Global::get().restart = true;

    if (PauseLayer *layer = Global::getPauseLayer())
      layer->onResume(nullptr);

    auto fmod = FMODAudioEngine::sharedEngine();
    fmod->m_globalChannel->getVolume(&ogSFXVol);
    fmod->m_backgroundMusicChannel->getVolume(&ogMusicVol);

    FMODAudioEngine::sharedEngine()->m_system->setOutput(
        FMOD_OUTPUTTYPE_WAVWRITER);
    startedAudio = true;
    pauseAttempts = 0;
    if (CCNode *lbl = pl->getChildByID("recording-audio-label"_spr))
      lbl->setVisible(true);
  }
}

void Renderer::stopAudio() {
  FMODAudioEngine::sharedEngine()->m_system->setOutput(
      FMOD_OUTPUTTYPE_AUTODETECT);
  auto fmod = FMODAudioEngine::sharedEngine();
  fmod->m_globalChannel->setVolume(ogSFXVol);
  fmod->m_backgroundMusicChannel->setVolume(ogMusicVol);

  recordingAudio = false;
  if (PlayLayer *pl = PlayLayer::get())
    if (CCNode *lbl = pl->getChildByID("recording-audio-label"_spr))
      lbl->setVisible(false);
}

void Renderer::handleAudioRecording(PlayLayer *pl, int frame) {
  auto &g = Global::get();

  fmod->m_globalChannel->setVolume(SFXVolume);
  fmod->m_backgroundMusicChannel->setVolume(musicVolume);

  if (!pl) {
    g.renderer.stopAudio();
    return;
  }

  if (finishFrame != 0 && frame >= finishFrame) {
    g.renderer.stopAudio();
    return;
  }

  if (!pl->m_hasCompletedLevel || timeAfter < stopAfter) {
    float dt = 1.f / static_cast<double>(fps);
    if (pl->m_hasCompletedLevel)
      timeAfter += dt;
  } else
    g.renderer.stopAudio();
}

#ifdef GEODE_IS_WINDOWS
#include <Geode/modify/CCEGLView.hpp>

// Fast Render: present only ~10 times a second while rendering, so the game
// does not wait for the display on every frame. Capture is not affected.
class $modify(WbFastRenderView, cocos2d::CCEGLView) {
  void swapBuffers() {
    auto& g = Global::get();
    auto* mod = Mod::get();
    // Live audio capture runs in real time, so it must not be sped up
    bool fast = g.renderer.recording && mod->getSettingValue<bool>("render_fast") &&
                !mod->getSavedValue<bool>("render_record_audio");

    static std::chrono::steady_clock::time_point last;
    auto now = std::chrono::steady_clock::now();
    if (fast && now - last < std::chrono::milliseconds(100))
      return;
    last = now;
    CCEGLView::swapBuffers();
  }
};
#endif

#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_MACOS)
#ifdef GEODE_IS_ANDROID
#include <EGL/egl.h>
#else
#include <OpenGL/OpenGL.h>
#endif
#include <Geode/modify/CCScheduler.hpp>

// Fast Render on Android and macOS: instead of skipping frames,
// stop waiting for vsync and lift the FPS cap while rendering.
class $modify(WbFastRenderTick, cocos2d::CCScheduler) {
  void update(float dt) {
    CCScheduler::update(dt);

    auto& g = Global::get();
    auto* mod = Mod::get();
    // Live audio capture runs in real time, so it must not be sped up
    bool fast = g.renderer.recording && mod->getSettingValue<bool>("render_fast") &&
                !mod->getSavedValue<bool>("render_record_audio");

    static bool active = false;
    static double oldInterval = 1.0 / 60.0;
    if (fast == active)
      return;
    active = fast;

    auto* director = cocos2d::CCDirector::sharedDirector();
    if (fast)
      oldInterval = director->getAnimationInterval();
    director->setAnimationInterval(fast ? 1.0 / 1000.0 : oldInterval);
#ifdef GEODE_IS_ANDROID
    eglSwapInterval(eglGetCurrentDisplay(), fast ? 0 : 1);
#else
    static GLint oldSwap = 1;
    if (auto context = CGLGetCurrentContext()) {
      GLint swap = 0;
      if (fast)
        CGLGetParameter(context, kCGLCPSwapInterval, &oldSwap);
      else
        swap = oldSwap;
      CGLSetParameter(context, kCGLCPSwapInterval, &swap);
    }
#endif
  }
};
#endif

