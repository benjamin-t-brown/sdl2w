#pragma once

#include "Draw.h"
#include "Events.h"
#include "Store.h"
#include <deque>
#include <functional>
#include <string>
#include <string_view>

namespace sdl2w {

constexpr const char* FONT_DEFAULT = "default";

struct Window2Params {
  DrawMode mode = DrawMode::GPU;
  std::string title;
  int w;
  int h;
  int x;
  int y;
  int renderW;
  int renderH;
  // Translate controller buttons / left stick (and the Vita joystick fallback)
  // into synthesized key events. Raw events are always forwarded to the event
  // handler regardless.
  bool controllerAsKeys = true;
  // Create the window with SDL_WINDOW_RESIZABLE (ignored on Vita).
  bool resizable = false;
  // Make the intermediate texture track the window's output size (no logical
  // size scaling) and recreate it on SDL_WINDOWEVENT_SIZE_CHANGED. Ignored on
  // Vita.
  bool windowSizedIntermediate = false;
  // When false no intermediate texture is created: the host draws straight
  // to the back buffer, and Draw::renderIntermediate only presents. Ignored on
  // Vita.
  bool useIntermediate = true;
};

struct ExternalEvent {
  int event;
  std::string payload;
};

class Window {
  Store& store;
  Draw draw;
  Events events;
  std::deque<double> pastFrameTimes;
  std::function<bool(void)> initializingCb;
  std::function<void(void)> onInitCb;
  std::function<bool(void)> loopCb;
  std::vector<ExternalEvent> externalEvents;

  std::pair<int, int> mousePos;
  uint64_t now;
  uint64_t lastFrameTime = 0;
  double deltaTime = 0.;
  SDL_Window* sdlWindow = nullptr;
  SDL_Renderer* sdlRenderer = nullptr;
  int windowWidth = 0;
  int windowHeight = 0;
  int renderWidth = 0;
  int renderHeight = 0;
  int soundPct = 100;
  int musicPct = 100;
  int numSoundChannels = 16;
  int initTime = 0;
  int initTimeMax = 500;
  bool firstLoop = true;
  bool isLooping = false;
  bool controllerAsKeys = true;
  bool windowSizedIntermediate = false;

  static bool _isInit;

public:
  static bool isInit();
  static void init();
  static void unInit();
  static bool _soundEnabled;
  static bool _inputEnabled;

  Window(Store& store, const Window2Params& params);
  ~Window();

  SDL_Window* getSdlWindow() const { return sdlWindow; }
  Draw& getDraw() { return draw; }
  Store& getStore() { return store; }
  Events& getEvents() { return events; }
  void pushExternalEvent(int event, std::string payload) {
    externalEvents.push_back({event, payload});
  }
  void processExternalEvents(std::function<void(int, std::string)> callback) {
    for (auto& event : externalEvents) {
      callback(event.event, event.payload);
    }
    externalEvents.clear();
  }
  bool isReady() const;
  void setSoundPct(int pct);
  int getSoundPct() const { return soundPct; }
  void setMusicPct(int pct);
  int getMusicPct() const { return musicPct; }
  void playSound(std::string_view name);
  void playMusic(std::string_view name);
  void stopMusic();
  bool isMusicPlaying() const;
  std::pair<int, int> getDims() const;
  std::pair<int, int> getRenderDims() const;
  int getDeltaTime() const { return static_cast<int>(deltaTime); }

  void renderLoop();
  void setInitTimeMax(int max);
  void startRenderLoop(std::function<bool(void)> _initializingCb,
                       std::function<void(void)> _onInitCb,
                       std::function<bool(void)> _loopCb);
};

} // namespace sdl2w