module;
#include <cstdint>
#include <functional>
#include <string_view>
#include <utility>

#include "impl_headers.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#if __has_include(<SDL.h>)
#include <SDL.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#else
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>
#endif

export module sdl2w.window;
export import sdl2w.defines;
export import sdl2w.draw;
export import sdl2w.events;
export import sdl2w.store;
export import sdl2w.types;
export import bmin.containers;
import sdl2w.assets;
import sdl2w.emscripten;
import sdl2w.logger;
import bmin.string_interop;

export namespace sdl2w {

constexpr const char* FONT_DEFAULT = "default";

enum class SystemCursor {
  Arrow,
  IBeam,
  Wait,
  Crosshair,
  WaitArrow,
  SizeNWSE,
  SizeNESW,
  SizeWE,
  SizeNS,
  SizeAll,
  No,
  Hand
};

struct Window2Params {
  DrawMode mode = DrawMode::GPU;
  bmin::String title;
  int w;
  int h;
  int x;
  int y;
  int renderW;
  int renderH;
  bool vsync = true;
  // Create the window with SDL_WINDOW_RESIZABLE (ignored on Vita).
  bool resizable = false;
  bool borderless = false;
  bool fullscreen = false;
  double maxDeltaTime = 100.0;
  // Translate controller buttons / left stick (and the Vita joystick fallback)
  // into synthesized key events. Raw events are always forwarded to the event
  // handler regardless.
  bool controllerAsKeys = true;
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
  bmin::String payload;
};

class Window {
  Store& store;
  Draw draw;
  Events events;
  bmin::Queue<double> pastFrameTimes;
  std::function<bool(void)> initializingCb;
  std::function<void(void)> onInitCb;
  std::function<bool(void)> loopCb;
  bmin::DynArray<ExternalEvent> externalEvents;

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
  double initTime = 0;
  double initTimeMax = 500;
  double maxDeltaTime = 100.0;
  bool firstLoop = true;
  bool isLooping = false;
  static constexpr int kSystemCursorCount =
      static_cast<int>(SystemCursor::Hand) + 1;
  bmin::UniquePtr<SDL_Cursor, SDL_Deleter> systemCursors[kSystemCursorCount];
  bmin::UniquePtr<SDL_Cursor, SDL_Deleter> colorCursor;
  SystemCursor currentSystemCursor = SystemCursor::Arrow;
  bool colorCursorActive = false;
  bool controllerAsKeys = true;
  bool windowSizedIntermediate = false;

  static bool _isInit;
  static bool _audioInitialized;
  static bool _imageInitialized;
  static int _mixerCodecFlags;
  static Window* _activeWindow;

public:
  static bool isInit();
  static void init(int audioChannels = 2);
  static void unInit();
  static Window* getActiveWindow() { return _activeWindow; }
  static bool _soundEnabled;
  static bool _inputEnabled;

  Window(Store& store, const Window2Params& params);
  ~Window();
  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  SDL_Window* getSdlWindow() const { return sdlWindow; }
  Draw& getDraw() { return draw; }
  Store& getStore() { return store; }
  Events& getEvents() { return events; }
  void pushExternalEvent(int event, std::string_view payload) {
    externalEvents.pushBack(
        {event, bmin::String(payload.data(), payload.size())});
  }
  void
  processExternalEvents(std::function<void(int, std::string_view)> callback) {
    for (size_t i = 0; i < externalEvents.size(); ++i) {
      callback(externalEvents[i].event, externalEvents[i].payload.sliceView());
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
  double getDeltaTime() const { return deltaTime; }
  double getAverageFrameTime() const;
  double getFps() const;
  void setMaxDeltaTime(double ms);
  void setTitle(std::string_view title);
  void setFullscreen(bool enabled);
  void setSystemCursor(SystemCursor cursor);
  SystemCursor getSystemCursor() const { return currentSystemCursor; }
  void setColorCursorFromFile(std::string_view path, int hotX, int hotY);
  bool hasColorCursor() const { return colorCursorActive; }
  void resetCursor();
  void setCursorVisible(bool visible);
  bool isCursorVisible() const;
  bool enableControllers() { return events.enableControllers(); }
  void disableControllers() { events.disableControllers(); }

  void renderLoop();
  void setInitTimeMax(int max);
  void startRenderLoop(std::function<bool(void)> _initializingCb,
                       std::function<void(void)> _onInitCb,
                       std::function<bool(void)> _loopCb);
};

} // namespace sdl2w
