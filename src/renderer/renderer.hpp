#pragma once
#include <atomic>
#include "ffmpeg/backend.hpp"
#include "../includes.hpp"
#ifdef WB_FFMPEG_EMBEDDED
#include "ffmpeg/render_settings.hpp"
#endif

enum AudioMode { Off = 0, Song = 1, Record = 2 };

class MyRenderTexture {
public:
  unsigned width, height;
  int old_fbo, old_rbo;
  unsigned fbo;
  geode::prelude::CCTexture2D *texture = nullptr;

  static constexpr int kPboCount = 3; // triple-buffer for deeper GPU/CPU overlap
  unsigned pbo[kPboCount]{};
  int pboIndex = 0;
  int mapIndex = 0;
  int pboWarmup = 0; // frames until mapped PBO has real data
  bool usingPBOs = false;

  void begin();
  // flipVertical: flip rows while copying out of the mapped PBO (one pass)
  void capture(std::mutex &lock, std::vector<uint8_t> &data,
               volatile bool &hasData, bool flipVertical = false);
};

class Renderer {
public:
  Renderer() : width(1920), height(1080), fps(60) {}

  volatile bool frameHasData;
  bool levelFinished = false;
  bool recording = false;
  bool pause = false;
  int audioMode = 0;
  float ogMusicVol;
  float ogSFXVol;
  float SFXVolume = 1.f;
  float musicVolume = 1.f;

  bool usingApi = false;
  bool dontRender = false;
  bool dontRecordAudio = false;
  bool recordingAudio = false;
  bool startedAudio = false;
  bool isPlatformer = false;
  int finishFrame = 0;
  int levelStartFrame = 0;

  float stopAfter = 3.f;
  float timeAfter = 0.f;
  unsigned width, height;
  unsigned fps;
  unsigned blurSamples = 1;
  // true while the encoder thread (including audio mixing) is alive
  std::atomic<bool> busy = false;
  double lastFrame_t, extra_t;
  int pauseAttempts = 0;

  MyRenderTexture renderer;
#ifdef WB_FFMPEG_EMBEDDED
wbffmpeg::Encoder ffmpeg;
#endif
  std::vector<uint8_t> currentFrame;
  std::mutex lock;
  std::string codec = "", bitrate = "12M", extraArgs = "", videoArgs = "",
              extraAudioArgs = "", path = "";
  std::string ffmpegPath = (geode::dirs::getGameDir() / "ffmpeg.exe").string();
  std::unordered_set<int> renderedFrames;

  // NakoMod Multithreading queue additions
  std::queue<std::vector<uint8_t>> frameQueue;
  std::condition_variable condVar;
  bool usingMultithreading = false;
  bool usingAggressivePresets = false;
  bool usingManualVFlip = false;
  bool usingZeroCopy = false;
  // Recycled RGB frame buffers (zero-copy path) to cut alloc churn
  std::vector<std::vector<uint8_t>> framePool;
  size_t frameBytes = 0;
  std::thread renderThread;

  std::vector<uint8_t> acquireFrameBuffer();
  void releaseFrameBuffer(std::vector<uint8_t>&& buf);

  FMODAudioEngine *fmod = nullptr;
  cocos2d::CCSize ogRes = {0, 0};
  float ogScaleX = 1.f;
  float ogScaleY = 1.f;

  void captureFrame();
  void changeRes(bool og);

  void start();
  void startAudio(PlayLayer *pl);

  void stop(int frame = 0);
  void stopAudio();

  void handleRecording(PlayLayer *pl, int frame);
  void handleAudioRecording(PlayLayer *pl, int frame);

  static bool toggle();
  static bool shouldUseAPI();
  bool tryPause();
};
