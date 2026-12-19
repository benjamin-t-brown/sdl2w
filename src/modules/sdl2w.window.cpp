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
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#else
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>
#endif
#include <algorithm>

module sdl2w.window;
import sdl2w.defines;
import sdl2w.draw;
import sdl2w.events;
import sdl2w.store;
import sdl2w.types;
import bmin.containers;
import sdl2w.assets;
import sdl2w.emscripten;
import sdl2w.logger;
import bmin.string_interop;

namespace sdl2w {
namespace {

SDL_SystemCursor toSdlSystemCursor(SystemCursor cursor) {
  switch (cursor) {
  case SystemCursor::Arrow:
    return SDL_SYSTEM_CURSOR_ARROW;
  case SystemCursor::IBeam:
    return SDL_SYSTEM_CURSOR_IBEAM;
  case SystemCursor::Wait:
    return SDL_SYSTEM_CURSOR_WAIT;
  case SystemCursor::Crosshair:
    return SDL_SYSTEM_CURSOR_CROSSHAIR;
  case SystemCursor::WaitArrow:
    return SDL_SYSTEM_CURSOR_WAITARROW;
  case SystemCursor::SizeNWSE:
    return SDL_SYSTEM_CURSOR_SIZENWSE;
  case SystemCursor::SizeNESW:
    return SDL_SYSTEM_CURSOR_SIZENESW;
  case SystemCursor::SizeWE:
    return SDL_SYSTEM_CURSOR_SIZEWE;
  case SystemCursor::SizeNS:
    return SDL_SYSTEM_CURSOR_SIZENS;
  case SystemCursor::SizeAll:
    return SDL_SYSTEM_CURSOR_SIZEALL;
  case SystemCursor::No:
    return SDL_SYSTEM_CURSOR_NO;
  case SystemCursor::Hand:
    return SDL_SYSTEM_CURSOR_HAND;
  }
  THROW_RUNTIME_ERROR("[sdl2w] Invalid system cursor");
}

static constexpr int GAMEPAD_DEAD_ZONE = 8000;
static SDL_GameController* activeController = nullptr;
static int padDeadZoneX = 0;
static int padDeadZoneY = 0;
// Buttons whose synthesized key controllerAsKeys is holding down.
static bool controllerKeyHeld[SDL_CONTROLLER_BUTTON_MAX] = {};

static int controllerButtonToKey(Uint8 btn) {
  switch (btn) {
  case SDL_CONTROLLER_BUTTON_A:
    return SDLK_SPACE;
  case SDL_CONTROLLER_BUTTON_B:
  case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
    return SDLK_LSHIFT;
  case SDL_CONTROLLER_BUTTON_X:
  case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
    return SDLK_z;
  case SDL_CONTROLLER_BUTTON_Y:
    return SDLK_DOWN;
  case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
    return SDLK_LEFT;
  case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
    return SDLK_RIGHT;
  case SDL_CONTROLLER_BUTTON_DPAD_UP:
    return SDLK_UP;
  case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
    return SDLK_DOWN;
  case SDL_CONTROLLER_BUTTON_BACK:
    return SDLK_RCTRL;
  case SDL_CONTROLLER_BUTTON_START:
    return SDLK_RETURN;
  default:
    return 0;
  }
}

static void handlePadAxis(Events& events, int axis, int value) {
  if (axis == 0) {
    if (value < -GAMEPAD_DEAD_ZONE) {
      if (padDeadZoneX != -1) {
        if (events.isKeyPressed("Right")) {
          events.keyup(SDLK_RIGHT);
        }
        events.keydown(SDLK_LEFT);
        padDeadZoneX = -1;
      }
    } else if (value > GAMEPAD_DEAD_ZONE) {
      if (padDeadZoneX != 1) {
        if (events.isKeyPressed("Left")) {
          events.keyup(SDLK_LEFT);
        }
        events.keydown(SDLK_RIGHT);
        padDeadZoneX = 1;
      }
    } else if (padDeadZoneX != 0) {
      if (events.isKeyPressed("Left")) {
        events.keyup(SDLK_LEFT);
      }
      if (events.isKeyPressed("Right")) {
        events.keyup(SDLK_RIGHT);
      }
      padDeadZoneX = 0;
    }
  } else if (axis == 1) {
    if (value < -GAMEPAD_DEAD_ZONE) {
      if (padDeadZoneY != -1) {
        if (events.isKeyPressed("Down")) {
          events.keyup(SDLK_DOWN);
        }
        events.keydown(SDLK_UP);
        padDeadZoneY = -1;
      }
    } else if (value > GAMEPAD_DEAD_ZONE) {
      if (padDeadZoneY != 1) {
        if (events.isKeyPressed("Up")) {
          events.keyup(SDLK_UP);
        }
        events.keydown(SDLK_DOWN);
        padDeadZoneY = 1;
      }
    } else if (padDeadZoneY != 0) {
      if (events.isKeyPressed("Up")) {
        events.keyup(SDLK_UP);
      }
      if (events.isKeyPressed("Down")) {
        events.keyup(SDLK_DOWN);
      }
      padDeadZoneY = 0;
    }
  }
}

#ifdef __vita__
static constexpr int VITA_BTN_TRIANGLE = 0;
static constexpr int VITA_BTN_CIRCLE = 1;
static constexpr int VITA_BTN_CROSS = 2;
static constexpr int VITA_BTN_SQUARE = 3;
static constexpr int VITA_BTN_L = 4;
static constexpr int VITA_BTN_R = 5;
static constexpr int VITA_BTN_DOWN = 6;
static constexpr int VITA_BTN_LEFT = 7;
static constexpr int VITA_BTN_UP = 8;
static constexpr int VITA_BTN_RIGHT = 9;
static constexpr int VITA_BTN_SELECT = 10;
static constexpr int VITA_BTN_START = 11;

static int vitaButtonToKey(int btn) {
  switch (btn) {
  case VITA_BTN_CROSS:
    return SDLK_SPACE;
  case VITA_BTN_CIRCLE:
  case VITA_BTN_L:
    return SDLK_LSHIFT;
  case VITA_BTN_SQUARE:
  case VITA_BTN_R:
    return SDLK_z;
  case VITA_BTN_TRIANGLE:
    return SDLK_DOWN;
  case VITA_BTN_LEFT:
    return SDLK_LEFT;
  case VITA_BTN_RIGHT:
    return SDLK_RIGHT;
  case VITA_BTN_UP:
    return SDLK_UP;
  case VITA_BTN_DOWN:
    return SDLK_DOWN;
  case VITA_BTN_SELECT:
    return SDLK_RCTRL;
  case VITA_BTN_START:
    return SDLK_RETURN;
  default:
    return 0;
  }
}
#endif

// Synthesizes key events from controller input (plus the Vita joystick
// fallback when no game controller mapping exists). Raw events are still
// forwarded to the event handler by the caller.
static void handleControllerAsKeys(Events& events, const SDL_Event& e) {
  if (e.type == SDL_CONTROLLERBUTTONDOWN) {
    const int k = controllerButtonToKey(e.cbutton.button);
    if (k > 0) {
      events.keydown(k);
      if (e.cbutton.button < SDL_CONTROLLER_BUTTON_MAX) {
        controllerKeyHeld[e.cbutton.button] = true;
      }
    }
  } else if (e.type == SDL_CONTROLLERBUTTONUP) {
    const int k = controllerButtonToKey(e.cbutton.button);
    if (k > 0) {
      events.keyup(k);
      if (e.cbutton.button < SDL_CONTROLLER_BUTTON_MAX) {
        controllerKeyHeld[e.cbutton.button] = false;
      }
    }
  } else if (e.type == SDL_CONTROLLERAXISMOTION) {
    if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) {
      handlePadAxis(events, 0, e.caxis.value);
    } else if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
      handlePadAxis(events, 1, e.caxis.value);
    }
  }
#ifdef __vita__
  else if (activeController == nullptr && e.type == SDL_JOYBUTTONDOWN) {
    const int k = vitaButtonToKey(e.jbutton.button);
    if (k > 0) {
      events.keydown(k);
    }
  } else if (activeController == nullptr && e.type == SDL_JOYBUTTONUP) {
    const int k = vitaButtonToKey(e.jbutton.button);
    if (k > 0) {
      events.keyup(k);
    }
  } else if (activeController == nullptr && e.type == SDL_JOYAXISMOTION &&
             e.jaxis.which == 0) {
    handlePadAxis(events, e.jaxis.axis, e.jaxis.value);
  }
#endif
}

// When the active controller is unplugged: releases the keys controllerAsKeys
// was holding for it, closes it, and opens another connected controller if
// there is one (otherwise the next SDL_CONTROLLERDEVICEADDED opens one).
static void handleControllerRemoved(Events& events, const SDL_Event& e) {
  if (activeController == nullptr) {
    return;
  }
  SDL_Joystick* joy = SDL_GameControllerGetJoystick(activeController);
  if (joy != nullptr && SDL_JoystickInstanceID(joy) != e.cdevice.which) {
    return;
  }
  for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; ++b) {
    if (controllerKeyHeld[b]) {
      controllerKeyHeld[b] = false;
      events.keyup(controllerButtonToKey(static_cast<Uint8>(b)));
    }
  }
  handlePadAxis(events, 0, 0);
  handlePadAxis(events, 1, 0);
  SDL_GameControllerClose(activeController);
  activeController = nullptr;
  for (int i = 0; i < SDL_NumJoysticks() && activeController == nullptr; ++i) {
    if (SDL_IsGameController(i)) {
      activeController = SDL_GameControllerOpen(i);
    }
  }
}

} // namespace

#ifdef __EMSCRIPTEN__
Window* jsWindow = nullptr;
#endif
bool Window::_soundEnabled = true;
bool Window::_inputEnabled = true;
bool Window::_isInit = false;
bool Window::_audioInitialized = false;
bool Window::_imageInitialized = false;
int Window::_mixerCodecFlags = 0;
Window* Window::_activeWindow = nullptr;

bool Window::isInit() { return _isInit; }

Window::Window(Store& store, const Window2Params& params)
    : store(store), draw(store) {
  if (!_isInit) {
    THROW_RUNTIME_ERROR("[sdl2w] Call Window::init() before creating a Window");
  }
  if (_activeWindow != nullptr)
    THROW_RUNTIME_ERROR("[sdl2w] Only one Window may exist at a time");
  if (params.w <= 0 || params.h <= 0 || params.renderW <= 0 ||
      params.renderH <= 0)
    THROW_RUNTIME_ERROR("[sdl2w] Window dimensions must be positive");

  LOG(DEBUG) << "[sdl2w] Create window:"
             << " " << params.w << " " << params.h << Logger::endl;

  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
#ifdef __vita__
  sdlWindow = SDL_CreateWindow(params.title.cStr(),
                               SDL_WINDOWPOS_UNDEFINED,
                               SDL_WINDOWPOS_UNDEFINED,
                               960,
                               544,
                               SDL_WINDOW_SHOWN);
#else
  Uint32 windowFlags = SDL_WINDOW_SHOWN;
  if (params.resizable)
    windowFlags |= SDL_WINDOW_RESIZABLE;
  if (params.borderless)
    windowFlags |= SDL_WINDOW_BORDERLESS;
  if (params.fullscreen)
    windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
  sdlWindow = SDL_CreateWindow(
      params.title.cStr(), params.x, params.y, params.w, params.h, windowFlags);
#endif
  if (!sdlWindow)
    THROW_RUNTIME_ERROR(bmin::String("[sdl2w] Could not create window: ") +
                        SDL_GetError());
  controllerAsKeys = params.controllerAsKeys;
  if (SDL_NumJoysticks() > 0) {
    if (SDL_IsGameController(0)) {
      activeController = SDL_GameControllerOpen(0);
    }
#ifdef __vita__
    if (activeController == nullptr) {
      SDL_JoystickOpen(0);
    }
#endif
  }
  padDeadZoneX = 0;
  padDeadZoneY = 0;
  Uint32 rendererFlags = params.vsync ? SDL_RENDERER_PRESENTVSYNC : 0;
  rendererFlags |= (params.mode == DrawMode::GPU) ? SDL_RENDERER_ACCELERATED
                                                  : SDL_RENDERER_SOFTWARE;
  sdlRenderer = SDL_CreateRenderer(sdlWindow, -1, rendererFlags);
  if (!sdlRenderer) {
    SDL_DestroyWindow(sdlWindow);
    sdlWindow = nullptr;
    THROW_RUNTIME_ERROR(bmin::String("[sdl2w] Could not create renderer: ") +
                        SDL_GetError());
  }
  int interW = params.renderW;
  int interH = params.renderH;
#ifndef __vita__
  windowSizedIntermediate = params.windowSizedIntermediate;
  if (windowSizedIntermediate) {
    SDL_GetRendererOutputSize(sdlRenderer, &interW, &interH);
  } else if (SDL_RenderSetLogicalSize(
                 sdlRenderer, params.renderW, params.renderH) != 0) {
    SDL_DestroyRenderer(sdlRenderer);
    SDL_DestroyWindow(sdlWindow);
    sdlRenderer = nullptr;
    sdlWindow = nullptr;
    THROW_RUNTIME_ERROR(bmin::String("[sdl2w] Could not set logical size: ") +
                        SDL_GetError());
  }
  draw.setUseIntermediate(params.useIntermediate);
#endif
  Uint32 format = SDL_GetWindowPixelFormat(sdlWindow);
  try {
    draw.setSdlRenderer(sdlRenderer, interW, interH, format);
  } catch (...) {
    SDL_DestroyRenderer(sdlRenderer);
    SDL_DestroyWindow(sdlWindow);
    sdlRenderer = nullptr;
    sdlWindow = nullptr;
    throw;
  }

  Mix_AllocateChannels(numSoundChannels);

  windowWidth = params.w;
  windowHeight = params.h;
  renderWidth = interW;
  renderHeight = interH;
  maxDeltaTime = params.maxDeltaTime > 0.0 ? params.maxDeltaTime : 100.0;

  AssetLoader::initFs();

  emshelpers::setEmscriptenWindow(this);
  _activeWindow = this;
#ifdef __EMSCRIPTEN__
  jsWindow = this;
  {
    auto [rw, rh] = draw.getRenderSize();
    emshelpers::notifyTargetWindowSize(rw, rh);
  }
#endif
}

Window::~Window() {
  if (_activeWindow != this)
    return;
  events.disableControllers();
  store.clear();
  draw.releaseRendererResources();
  SDL_Cursor* defaultCursor = SDL_GetDefaultCursor();
  if (defaultCursor != nullptr) {
    SDL_SetCursor(defaultCursor);
  }
  if (activeController != nullptr) {
    SDL_GameControllerClose(activeController);
    activeController = nullptr;
  }
  for (int i = 0; i < kSystemCursorCount; ++i) {
    systemCursors[i].reset();
  }
  colorCursor.reset();
  colorCursorActive = false;
  SDL_DestroyRenderer(sdlRenderer);
  SDL_DestroyWindow(sdlWindow);
  sdlRenderer = nullptr;
  sdlWindow = nullptr;
  emshelpers::setEmscriptenWindow(nullptr);
#ifdef __EMSCRIPTEN__
  jsWindow = nullptr;
#endif
  _activeWindow = nullptr;
}

bool Window::isReady() const { return _isInit && AssetLoader::fsReady; }

void Window::setSoundPct(int pct) {
  soundPct = std::clamp(pct, 0, 100);
  if (!_soundEnabled) {
    return;
  }
  Mix_Volume(
      -1, static_cast<int>(double(soundPct) / 100.0 * double(MIX_MAX_VOLUME)));
}

void Window::setMusicPct(int pct) {
  musicPct = std::clamp(pct, 0, 100);
  if (!_soundEnabled) {
    return;
  }
  Mix_VolumeMusic(
      static_cast<int>(double(musicPct) / 100.0 * double(MIX_MAX_VOLUME)));
}

void Window::playSound(std::string_view name) {
  if (!_soundEnabled) {
    return;
  }

  auto sound = store.getSound(name);
  const float volumeMult = store.getSoundVolume(name);
  const int channel = Mix_PlayChannel(-1, sound, 0);
  if (channel == -1) {
    LOG(WARN) << "[sdl2w] Unable to play sound in channel.  sound=" << name
              << " err=" << Mix_GetError() << Logger::endl;
    return;
  }
  Mix_Volume(channel,
             static_cast<int>(double(soundPct) / 100.0 * double(volumeMult) *
                              double(MIX_MAX_VOLUME)));
}

void Window::playMusic(std::string_view name) {
  if (!_soundEnabled) {
    return;
  }

  auto music = store.getMusic(name);
  if (music == nullptr) {
    LOG(WARN) << "[sdl2w] Unable to play music.  music=" << name
              << " err=" << SDL_GetError() << Logger::endl;
    return;
  }
  if (Mix_PlayMusic(music, -1) != 0) {
    LOG(WARN) << "[sdl2w] Unable to play music. music=" << name
              << " err=" << Mix_GetError() << Logger::endl;
    return;
  }
  Mix_VolumeMusic(
      static_cast<int>(double(musicPct) / 100.0 * double(MIX_MAX_VOLUME)));
}

void Window::stopMusic() {
  if (Mix_PlayingMusic()) {
    Mix_HaltMusic();
  }
}

bool Window::isMusicPlaying() const {
  if (Mix_PlayingMusic()) {
    return true;
  }
  return false;
}

std::pair<int, int> Window::getDims() const {
  return std::make_pair(windowWidth, windowHeight);
}

std::pair<int, int> Window::getRenderDims() const {
  return std::make_pair(renderWidth, renderHeight);
}

void Window::init(int audioChannels) {
  if (_isInit) {
    LOG(WARN) << "[sdl2w] SDL is already initialized." << Logger::endl;
    return;
  }

  LOG(DEBUG) << "[sdl2w] Init SDL" << Logger::endl;

  if (SDL_Init(SDL_INIT_TIMER | SDL_INIT_AUDIO | SDL_INIT_VIDEO |
               SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER |
               SDL_INIT_EVENTS) != 0)
    THROW_RUNTIME_ERROR(bmin::String("[sdl2w] SDL could not initialize: ") +
                        SDL_GetError());

  if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
    SDL_Quit();
    THROW_RUNTIME_ERROR(bmin::String("[sdl2w] SDL_image PNG support failed: ") +
                        IMG_GetError());
  }
  _imageInitialized = true;

  // initialize fonts
  if (TTF_Init() < 0) {
    LOG_LINE(ERROR) << "[sdl2w] SDL_ttf could not initialize! "
                    << TTF_GetError() << Logger::endl;
    IMG_Quit();
    _imageInitialized = false;
    SDL_Quit();
    THROW_RUNTIME_ERROR(
        bmin::String(FAIL_ERROR_TEXT.data(), FAIL_ERROR_TEXT.size()));
  }

  _mixerCodecFlags = Mix_Init(MIX_INIT_OGG);
  if ((_mixerCodecFlags & MIX_INIT_OGG) == 0)
    LOG(WARN) << "[sdl2w] OGG support is unavailable: " << Mix_GetError()
              << Logger::endl;
  const int channels = audioChannels == 1 ? 1 : 2;
  if (Mix_OpenAudio(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, channels, 1024) <
      0) {
    LOG(WARN) << "[sdl2w] Audio is unavailable; continuing without sound: "
              << Mix_GetError() << Logger::endl;
    _soundEnabled = false;
  } else {
    _audioInitialized = true;
    _soundEnabled = true;
  }

  _isInit = true;
}

void Window::unInit() {
  if (_isInit) {
    if (_activeWindow != nullptr) {
      LOG(WARN) << "[sdl2w] Destroy the active Window before Window::unInit()"
                << Logger::endl;
      return;
    }
    LOG(DEBUG) << "[sdl2w] UnInit SDL" << Logger::endl;

    if (_audioInitialized)
      Mix_CloseAudio();
    _audioInitialized = false;
    Mix_Quit();
    _mixerCodecFlags = 0;
    TTF_Quit();
    if (_imageInitialized)
      IMG_Quit();
    _imageInitialized = false;
    SDL_Quit();
    _isInit = false;
  }
}

void Window::renderLoop() {
  const Uint64 div = 1000;
  const Uint64 nowMicroSeconds = SDL_GetPerformanceCounter();
  auto freq = SDL_GetPerformanceFrequency();
  if (!static_cast<bool>(freq)) {
    freq = 1;
  }
  now = (nowMicroSeconds * div) / freq;
  if (firstLoop) {
    deltaTime = 16.6666;
  } else {
    deltaTime = static_cast<double>((nowMicroSeconds - lastFrameTime) * div) /
                static_cast<double>(freq);
    if (deltaTime > maxDeltaTime)
      deltaTime = maxDeltaTime;
  }

  lastFrameTime = nowMicroSeconds;
  pastFrameTimes.push(deltaTime);
  while (pastFrameTimes.size() > 10) {
    pastFrameTimes.pop();
  }

  SDL_Event e;
  while (SDL_PollEvent(&e) != 0) {
#ifdef __EMSCRIPTEN__
    if (e.type == SDL_QUIT) {
      LOG(WARN) << "[sdl2w] QUIT is overridden in EMSCRIPTEN" << Logger::endl;
      continue;
    }
#else
    if (e.type == SDL_QUIT) {
      isLooping = false;
    } else if (e.type == SDL_WINDOWEVENT &&
               e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
      lastFrameTime = SDL_GetPerformanceCounter();
    } else if (e.type == SDL_WINDOWEVENT &&
               e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
      events.clearInputState();
    } else if (e.type == SDL_WINDOWEVENT &&
               e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED &&
               (sdlWindow == nullptr ||
                e.window.windowID == SDL_GetWindowID(sdlWindow))) {
      windowWidth = e.window.data1;
      windowHeight = e.window.data2;
    }
#endif
#ifndef __vita__
    if (windowSizedIntermediate && e.type == SDL_WINDOWEVENT &&
        e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED &&
        e.window.windowID == SDL_GetWindowID(sdlWindow)) {
      SDL_GetWindowSize(sdlWindow, &windowWidth, &windowHeight);
      // Unbind the intermediate so the output size is the back buffer's.
      SDL_SetRenderTarget(sdlRenderer, nullptr);
      int outW = 0, outH = 0;
      SDL_GetRendererOutputSize(sdlRenderer, &outW, &outH);
      if (outW > 0 && outH > 0 &&
          (outW != renderWidth || outH != renderHeight)) {
        // Dimensions change only once the new intermediate exists; after a
        // failure the old size stays recorded, so the next event retries.
        if (draw.resizeIntermediate(outW, outH)) {
          renderWidth = outW;
          renderHeight = outH;
        }
      } else if (draw.getIntermediate() != nullptr) {
        SDL_SetRenderTarget(sdlRenderer, draw.getIntermediate());
      }
    }
#else
    // Vita focus changes end the frame's event processing; every other
    // queued event is processed each frame.
    if (e.type == SDL_WINDOWEVENT &&
        (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
         e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)) {
      break;
    }
#endif
    if (!_inputEnabled) {
      events.handleEvent(e);
      continue;
    }
    if (controllerAsKeys) {
      handleControllerAsKeys(events, e);
    }
    if (e.type == SDL_CONTROLLERDEVICEADDED) {
      if (activeController == nullptr &&
          SDL_IsGameController(e.cdevice.which)) {
        activeController = SDL_GameControllerOpen(e.cdevice.which);
      }
    } else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
      handleControllerRemoved(events, e);
    }
    if (e.type == SDL_KEYDOWN) {
      events.keydown(e.key.keysym.sym);
    } else if (e.type == SDL_KEYUP) {
      events.keyup(e.key.keysym.sym);
    } else if (e.type == SDL_MOUSEMOTION) {
      int x = e.motion.x, y = e.motion.y;
      float lx = 0, ly = 0;
      SDL_RenderWindowToLogical(sdlRenderer, x, y, &lx, &ly);
      x = static_cast<int>(lx);
      y = static_cast<int>(ly);
      events.mousemove(x, y);
      mousePos = std::make_pair(x, y);
    } else if (e.type == SDL_MOUSEBUTTONDOWN) {
      int x = e.button.x, y = e.button.y;
      float lx = 0, ly = 0;
      SDL_RenderWindowToLogical(sdlRenderer, x, y, &lx, &ly);
      x = static_cast<int>(lx);
      y = static_cast<int>(ly);
      events.mousedown(x, y, static_cast<int>(e.button.button));
    } else if (e.type == SDL_MOUSEBUTTONUP) {
      int x = e.button.x, y = e.button.y;
      float lx = 0, ly = 0;
      SDL_RenderWindowToLogical(sdlRenderer, x, y, &lx, &ly);
      x = static_cast<int>(lx);
      y = static_cast<int>(ly);
      events.mouseup(x, y, static_cast<int>(e.button.button));
    }
    if (e.type == SDL_MOUSEWHEEL) {
      events.wheel =
          e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
      int x, y;
      SDL_GetMouseState(&x, &y);
      float logicalX = 0, logicalY = 0;
      SDL_RenderWindowToLogical(sdlRenderer, x, y, &logicalX, &logicalY);
      x = static_cast<int>(logicalX);
      y = static_cast<int>(logicalY);
      events.mousewheel(x, y, events.wheel);
    } else {
      events.wheel = 0;
    }
    events.handleEvent(e);
  }
  if (!isLooping) {
    return;
  }

  if (initTimeMax > initTime) {
    initTime += deltaTime;
  }

  events.update();
  if (isReady() && initTime >= initTimeMax) {
    if (firstLoop) {
      onInitCb();
      firstLoop = false;
    }
    isLooping = loopCb();
  } else {
    isLooping = initializingCb();
  }

  draw.renderIntermediate();
}

void Window::setInitTimeMax(int max) { initTimeMax = max; }

double Window::getAverageFrameTime() const {
  if (pastFrameTimes.empty())
    return 0.0;
  double total = 0.0;
  bmin::Queue<double> copy = pastFrameTimes;
  while (!copy.empty()) {
    total += copy.front();
    copy.pop();
  }
  return total / static_cast<double>(pastFrameTimes.size());
}
double Window::getFps() const {
  const double average = getAverageFrameTime();
  return average > 0.0 ? 1000.0 / average : 0.0;
}
void Window::setMaxDeltaTime(double ms) {
  if (ms > 0.0)
    maxDeltaTime = ms;
}
void Window::setTitle(std::string_view title) {
  bmin::String value(title.data(), title.size());
  SDL_SetWindowTitle(sdlWindow, value.cStr());
}
void Window::setFullscreen(bool enabled) {
  if (SDL_SetWindowFullscreen(sdlWindow,
                              enabled ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0)
    LOG(WARN) << "[sdl2w] Could not change fullscreen state: " << SDL_GetError()
              << Logger::endl;
}

void Window::setSystemCursor(SystemCursor cursor) {
  const int index = static_cast<int>(cursor);
  if (index < 0 || index >= kSystemCursorCount) {
    THROW_RUNTIME_ERROR("[sdl2w] Invalid system cursor");
  }
  currentSystemCursor = cursor;
  colorCursorActive = false;
  if (!systemCursors[index]) {
    SDL_Cursor* created = SDL_CreateSystemCursor(toSdlSystemCursor(cursor));
    if (created == nullptr) {
      LOG(WARN) << "[sdl2w] Could not create system cursor: " << SDL_GetError()
                << Logger::endl;
      if (SDL_Cursor* defaultCursor = SDL_GetDefaultCursor()) {
        SDL_SetCursor(defaultCursor);
      }
      return;
    }
    systemCursors[index].reset(created);
  }
  SDL_SetCursor(systemCursors[index].get());
}

void Window::setColorCursorFromFile(std::string_view path, int hotX, int hotY) {
  if (hotX < 0 || hotY < 0) {
    THROW_RUNTIME_ERROR("[sdl2w] Cursor hotspot must be non-negative");
  }
  const bmin::String pathStr(path.data(), path.size());
  SDL_Surface* loadedImage = IMG_Load(pathStr.cStr());
  if (loadedImage == nullptr) {
    THROW_RUNTIME_ERROR(bmin::String("[sdl2w] Could not load cursor image '") +
                        pathStr + "': " + IMG_GetError());
  }
  bmin::UniquePtr<SDL_Surface, SDL_Deleter> surface(loadedImage);
  if (hotX >= surface->w || hotY >= surface->h) {
    THROW_RUNTIME_ERROR("[sdl2w] Cursor hotspot is outside the image");
  }
  colorCursorActive = true;
  SDL_Cursor* created = SDL_CreateColorCursor(surface.get(), hotX, hotY);
  if (created == nullptr) {
    LOG(WARN) << "[sdl2w] Could not create color cursor: " << SDL_GetError()
              << Logger::endl;
    colorCursor.reset();
    return;
  }
  colorCursor.reset(created);
  SDL_SetCursor(colorCursor.get());
}

void Window::resetCursor() { setSystemCursor(SystemCursor::Arrow); }

void Window::setCursorVisible(bool visible) {
  if (SDL_ShowCursor(visible ? SDL_ENABLE : SDL_DISABLE) < 0) {
    LOG(WARN) << "[sdl2w] Could not change cursor visibility: "
              << SDL_GetError() << Logger::endl;
  }
}

bool Window::isCursorVisible() const {
  return SDL_ShowCursor(SDL_QUERY) == SDL_ENABLE;
}

#ifdef __EMSCRIPTEN__
void RenderLoopCallback(void* arg) { static_cast<Window*>(arg)->renderLoop(); }
#endif
void Window::startRenderLoop(std::function<bool(void)> _initializingCb,
                             std::function<void(void)> _onInitCb,
                             std::function<bool(void)> _loopCb) {
  firstLoop = true;
  isLooping = true;
  initializingCb = _initializingCb;
  loopCb = _loopCb;
  onInitCb = _onInitCb;
  Window::lastFrameTime = SDL_GetPerformanceCounter();

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop_arg(&RenderLoopCallback, this, -1, 1);
#else
  while (isLooping) {
    renderLoop();
  }
#endif
}

} // namespace sdl2w

#ifdef __EMSCRIPTEN__
extern "C" {

EMSCRIPTEN_KEEPALIVE
void setVolume(int volumePct) {
  if (sdl2w::jsWindow == nullptr)
    return;
  sdl2w::jsWindow->setSoundPct(double(volumePct));
  sdl2w::jsWindow->setMusicPct(double(volumePct));
  sdl2w::log(sdl2w::DEBUG) << "Set master volume:" << volumePct << "%"
                           << sdl2w::endl;
}
EMSCRIPTEN_KEEPALIVE
void enableSound() {
  if (sdl2w::jsWindow == nullptr)
    return;
  sdl2w::Window::_soundEnabled = true;
  int volumePct = sdl2w::jsWindow->getSoundPct();
  int musicPct = sdl2w::jsWindow->getMusicPct();
  Mix_Volume(-1, (double(volumePct) / 100.0) * double(MIX_MAX_VOLUME));
  Mix_VolumeMusic((double(musicPct) / 100.0) * double(MIX_MAX_VOLUME));
  sdl2w::log(sdl2w::DEBUG) << "Enable sound" << sdl2w::endl;
}
EMSCRIPTEN_KEEPALIVE
void disableSound() {
  sdl2w::Window::_soundEnabled = false;
  Mix_VolumeMusic(0);
  Mix_Volume(-1, 0);
  sdl2w::log(sdl2w::DEBUG) << "Disable sound" << sdl2w::endl;
}
EMSCRIPTEN_KEEPALIVE
void setKeyDown(int key) {
  if (sdl2w::jsWindow == nullptr)
    return;
  sdl2w::jsWindow->getEvents().keydown(key);
  sdl2w::log(sdl2w::DEBUG) << "External set key down: " << key << sdl2w::endl;
}
EMSCRIPTEN_KEEPALIVE
void setKeyUp(int key) {
  if (sdl2w::jsWindow == nullptr)
    return;
  sdl2w::jsWindow->getEvents().keyup(key);
  sdl2w::log(sdl2w::DEBUG) << "External set key up: " << key << sdl2w::endl;
}
EMSCRIPTEN_KEEPALIVE
void setKeyStatus(int status) {
  sdl2w::Window::_inputEnabled = !!status;
  sdl2w::log(sdl2w::DEBUG) << "External set key status: "
                           << sdl2w::Window::_inputEnabled << sdl2w::endl;
}
EMSCRIPTEN_KEEPALIVE
void sendEvent(int event, int payload) {
  if (sdl2w::jsWindow == nullptr)
    return;
  sdl2w::jsWindow->pushExternalEvent(event,
                                     bmin::toString(payload).sliceView());
  sdl2w::log(sdl2w::DEBUG) << "External event received: " << event << ":"
                           << payload << sdl2w::endl;
}
}
#endif
