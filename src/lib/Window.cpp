#include "Window.h"
#include "AssetLoader.h"
#include "Defines.h"
#include "EmscriptenHelpers.h"
#include "Logger.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#if __has_include(<SDL.h>)
#include <SDL.h>
#include <SDL_audio.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_surface.h>
#include <SDL_ttf.h>
#else
#include <SDL2/SDL.h>
#include <SDL2/SDL_audio.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_surface.h>
#include <SDL2/SDL_ttf.h>
#endif

namespace sdl2w {

static constexpr int GAMEPAD_DEAD_ZONE = 8000;
static SDL_GameController* activeController = nullptr;
static int padDeadZoneX = 0;
static int padDeadZoneY = 0;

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

bool Window::_soundEnabled = true;
bool Window::_inputEnabled = true;
bool Window::_isInit = false;

Window::Window(Store& store, const Window2Params& params)
    : store(store), draw(store) {
  if (!_isInit) {
    LOG(WARN) << "[sdl2w] SDL is not initialized, so Window cannot be created."
              << Logger::endl;
    return;
  }

  LOG(DEBUG) << "[sdl2w] Create window:"
             << " " << params.w << " " << params.h << Logger::endl;

  // create window and renderer
#ifdef __vita__
  sdlWindow = SDL_CreateWindow(params.title.c_str(),
                               SDL_WINDOWPOS_UNDEFINED,
                               SDL_WINDOWPOS_UNDEFINED,
                               960,
                               544,
                               SDL_WINDOW_SHOWN);
#else
  sdlWindow = SDL_CreateWindow(params.title.c_str(),
                               params.x,
                               params.y,
                               params.w,
                               params.h,
                               SDL_WINDOW_SHOWN |
                                   (params.resizable ? SDL_WINDOW_RESIZABLE : 0));
#endif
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
  Uint32 rendererFlags = SDL_RENDERER_PRESENTVSYNC;
  rendererFlags |= (params.mode == DrawMode::GPU) ? SDL_RENDERER_ACCELERATED
                                                  : SDL_RENDERER_SOFTWARE;
  sdlRenderer = SDL_CreateRenderer(sdlWindow, -1, rendererFlags);
  int interW = params.renderW;
  int interH = params.renderH;
#ifndef __vita__
  windowSizedIntermediate = params.windowSizedIntermediate;
  if (windowSizedIntermediate) {
    SDL_GetRendererOutputSize(sdlRenderer, &interW, &interH);
  } else {
    SDL_RenderSetLogicalSize(sdlRenderer, params.renderW, params.renderH);
  }
  draw.setUseIntermediate(params.useIntermediate);
#endif
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest"); // or "nearest"
  Uint32 format = SDL_GetWindowPixelFormat(sdlWindow);
  draw.setSdlRenderer(sdlRenderer, interW, interH, format);

  Mix_AllocateChannels(numSoundChannels);

  windowWidth = params.w;
  windowHeight = params.h;
  renderWidth = interW;
  renderHeight = interH;

  AssetLoader::initFs();

  emshelpers::setEmscriptenWindow(this);
}

Window::~Window() {}

bool Window::isReady() const { return _isInit && AssetLoader::fsReady; }

void Window::setSoundPct(int pct) {
  soundPct = pct;
  if (!_soundEnabled) {
    return;
  }
  Mix_Volume(
      -1, static_cast<int>(double(soundPct) / 100.0 * double(MIX_MAX_VOLUME)));
}

void Window::setMusicPct(int pct) {
  musicPct = pct;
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
  const int channel = Mix_PlayChannel(-1, sound, 0);
  if (channel == -1) {
    LOG(WARN) << "[sdl2w] Unable to play sound in channel.  sound=" << name
              << " err=" << SDL_GetError() << Logger::endl;
    return;
  }
  Mix_Volume(
      channel,
      static_cast<int>(double(soundPct) / 100.0 * double(MIX_MAX_VOLUME)));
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
  Mix_PlayMusic(music, -1);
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

void Window::init() {
  if (_isInit) {
    LOG(WARN) << "[sdl2w] SDL is already initialized." << Logger::endl;
    return;
  }

  LOG(DEBUG) << "[sdl2w] Init SDL" << Logger::endl;

  // SDL_Init(SDL_INIT_TIMER | SDL_INIT_AUDIO | SDL_INIT_VIDEO |
  //          SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);

  SDL_Init(SDL_INIT_TIMER | SDL_INIT_AUDIO | SDL_INIT_VIDEO |
           SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);

  // initialize fonts
  if (TTF_Init() < 0) {
    LOG_LINE(ERROR) << "[sdl2w] SDL_ttf could not initialize! "
                    << std::string(TTF_GetError()) << Logger::endl;
    throw std::runtime_error(std::string(FAIL_ERROR_TEXT));
  }

  // initialize audio (44.1kHz stereo avoids software resampling on Vita & desktop)
  if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
    LOG_LINE(ERROR) << "[sdl2w] SDL_mixer could not initialize! "
                    << std::string(Mix_GetError()) << Logger::endl;
    _soundEnabled = false;
  }

  _isInit = true;
}

void Window::unInit() {
  if (_isInit) {
    LOG(DEBUG) << "[sdl2w] UnInit SDL" << Logger::endl;

    TTF_Quit();
    Mix_CloseAudio();
    Mix_Quit();
    SDL_Quit();
    _isInit = false;
  }
}

void Window::renderLoop() {
  const Uint64 div = 1000;
  const Uint64 nowMicroSeconds = SDL_GetPerformanceCounter();
  auto freq = SDL_GetPerformanceFrequency();
  now = (nowMicroSeconds * div) / freq;

  if (!static_cast<bool>(freq)) {
    freq = 1;
  }
  if (firstLoop) {
    deltaTime = 16.6666;
  } else {
    deltaTime = static_cast<double>((nowMicroSeconds - lastFrameTime) * div) /
                static_cast<double>(freq);
  }

  lastFrameTime = nowMicroSeconds;
  pastFrameTimes.push_back(deltaTime);
  if (pastFrameTimes.size() > 10) {
    pastFrameTimes.pop_front();
  }

  SDL_Event e;
  while (SDL_PollEvent(&e) != 0) {
    // empty event queue
#ifndef __vita__
    if (windowSizedIntermediate && e.type == SDL_WINDOWEVENT &&
        e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED &&
        e.window.windowID == SDL_GetWindowID(sdlWindow)) {
      SDL_GetWindowSize(sdlWindow, &windowWidth, &windowHeight);
      // Unbind the intermediate so the output size is the back buffer's.
      SDL_SetRenderTarget(sdlRenderer, nullptr);
      int outW = 0, outH = 0;
      SDL_GetRendererOutputSize(sdlRenderer, &outW, &outH);
      if (outW > 0 && outH > 0 && (outW != renderWidth || outH != renderHeight)) {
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
#endif
    if (!_inputEnabled) {
      continue;
    }
#ifdef __EMSCRIPTEN__
    if (e.type == SDL_QUIT) {
      LOG(WARN) << "[sdl2w] QUIT is overridden in EMSCRIPTEN" << Logger::endl;
      break;
    }
#else
    if (e.type == SDL_QUIT) {
      isLooping = false;
      break;
    }
#endif
#ifdef __vita__
    else if (e.type == SDL_WINDOWEVENT &&
             (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
              e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)) {
      break;
    }
#endif
    else if (e.type == SDL_CONTROLLERDEVICEADDED) {
      if (activeController == nullptr && SDL_IsGameController(e.cdevice.which)) {
        activeController = SDL_GameControllerOpen(e.cdevice.which);
      }
    } else if (e.type == SDL_CONTROLLERBUTTONDOWN && controllerAsKeys) {
      int k = controllerButtonToKey(e.cbutton.button);
      if (k > 0) {
        events.keydown(k);
      }
    } else if (e.type == SDL_CONTROLLERBUTTONUP && controllerAsKeys) {
      int k = controllerButtonToKey(e.cbutton.button);
      if (k > 0) {
        events.keyup(k);
      }
    } else if (e.type == SDL_CONTROLLERAXISMOTION && controllerAsKeys) {
      if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) {
        handlePadAxis(events, 0, e.caxis.value);
      } else if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
        handlePadAxis(events, 1, e.caxis.value);
      }
    }
#ifdef __vita__
    else if (controllerAsKeys && activeController == nullptr && e.type == SDL_JOYBUTTONDOWN) {
      int k = vitaButtonToKey(e.jbutton.button);
      if (k > 0) {
        events.keydown(k);
      }
    } else if (controllerAsKeys && activeController == nullptr && e.type == SDL_JOYBUTTONUP) {
      int k = vitaButtonToKey(e.jbutton.button);
      if (k > 0) {
        events.keyup(k);
      }
    } else if (controllerAsKeys && activeController == nullptr && e.type == SDL_JOYAXISMOTION && e.jaxis.which == 0) {
      handlePadAxis(events, e.jaxis.axis, e.jaxis.value);
    }
#endif
    else if (e.type == SDL_KEYDOWN) {
      events.keydown(e.key.keysym.sym);
    } else if (e.type == SDL_KEYUP) {
      events.keyup(e.key.keysym.sym);
    } else if (e.type == SDL_MOUSEMOTION) {
      int x, y;
      SDL_GetMouseState(&x, &y);
      events.mousemove(x, y);
      mousePos = std::make_pair(x, y);
    } else if (e.type == SDL_MOUSEBUTTONDOWN) {
      int x, y;
      SDL_GetMouseState(&x, &y);
      events.mousedown(x, y, static_cast<int>(e.button.button));
    } else if (e.type == SDL_MOUSEBUTTONUP) {
      int x, y;
      SDL_GetMouseState(&x, &y);
      events.mouseup(x, y, static_cast<int>(e.button.button));
    }
    if (e.type == SDL_MOUSEWHEEL) {
      events.wheel = e.wheel.y;
      int x, y;
      SDL_GetMouseState(&x, &y);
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
  Window::now = SDL_GetPerformanceCounter();

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop_arg(&RenderLoopCallback, this, -1, 1);
#else
  while (isLooping) {
    renderLoop();
  }
#endif
}

} // namespace sdl2w