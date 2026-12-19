#pragma once

#include "bmin/String.h"
#include <string_view>

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Surface;
struct SDL_Cursor;
struct Mix_Chunk;
#ifdef __EMSCRIPTEN__
typedef struct _TTF_Font TTF_Font;
typedef struct _Mix_Music Mix_Music;
#elif defined(__APPLE__)
typedef struct TTF_Font TTF_Font;
typedef struct Mix_Music Mix_Music;
#elif defined(_WIN32) || defined(__MINGW32__)
typedef struct TTF_Font TTF_Font;
typedef struct Mix_Music Mix_Music;
#else
typedef struct TTF_Font TTF_Font;
typedef struct Mix_Music Mix_Music;
#endif
typedef struct _SDL_Joystick SDL_Joystick;
typedef struct _SDL_GameController SDL_GameController;

namespace sdl2w {
const std::string_view FAIL_ERROR_TEXT{"sdl2w fail"};
const std::string_view INDEXDB_PREFIX{"sdl2wdata"};
const std::string_view ASSETS_PREFIX{""};

// Resolves an asset path against the platform asset root (app0: on Vita).
inline bmin::String resolvePath(std::string_view path) {
#ifdef __vita__
  if (path.find(':') != std::string_view::npos) {
    return bmin::String(path.data(), path.size());
  }
  return bmin::String("app0:") + bmin::String(path.data(), path.size());
#else
  return bmin::String(ASSETS_PREFIX.data(), ASSETS_PREFIX.size()) +
         bmin::String(path.data(), path.size());
#endif
}

enum TextSize {
  TEXT_SIZE_10 = 10,
  TEXT_SIZE_12 = 12,
  TEXT_SIZE_14 = 14,
  TEXT_SIZE_15 = 15,
  TEXT_SIZE_16 = 16,
  TEXT_SIZE_18 = 18,
  TEXT_SIZE_20 = 20,
  TEXT_SIZE_22 = 22,
  TEXT_SIZE_24 = 24,
  TEXT_SIZE_28 = 28,
  TEXT_SIZE_32 = 32,
  TEXT_SIZE_36 = 36,
  TEXT_SIZE_48 = 48,
  TEXT_SIZE_60 = 60,
  TEXT_SIZE_72 = 72
};

struct SDL_Deleter {
  void operator()(SDL_Window* p) const;
  void operator()(SDL_Renderer* p) const;
  void operator()(SDL_Texture* p) const;
  void operator()(SDL_Surface* p) const;
  void operator()(SDL_Cursor* p) const;
  void operator()(Mix_Chunk* p) const;
  void operator()(TTF_Font* p) const;
  void operator()(Mix_Music* p) const;
  void operator()(SDL_Joystick* p) const;
  void operator()(SDL_GameController* p) const;
};
} // namespace sdl2w
