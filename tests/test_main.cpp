#include <cmath>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

#define SDL_MAIN_HANDLED
#if __has_include(<SDL.h>)
#include <SDL.h>
#else
#include <SDL2/SDL.h>
#endif

#ifdef SDL2W_USE_MODULES
import sdl2w;
import bmin.string_interop;
#else
#include "Animation.h"
#include "AssetLoader.h"
#include "Draw.h"
#include "Events.h"
#include "L10n.h"
#include "Logger.h"
#include "Store.h"
#include "Window.h"
#endif

namespace {

int failures = 0;

void check(bool condition, std::string_view message) {
  if (!condition) {
    ++failures;
    std::cerr << "FAIL: " << message << '\n';
  }
}

void testLogger() {
  void (*logOnly)(bool) = &sdl2w::Logger::setLogToFile;
  void (*logPath)(bool, std::string_view) = &sdl2w::Logger::setLogToFile;
  check(logOnly != nullptr && logPath != nullptr,
        "both setLogToFile overloads keep their function types");
  const char* path =
#ifdef SDL2W_USE_MODULES
      "module-test.log";
#else
      "header-test.log";
#endif
  sdl2w::Logger::colorEnabled = false;
  sdl2w::Logger::disabled = false;
  sdl2w::Logger::setLogLevel(sdl2w::INFO);
  sdl2w::Logger::setLogToFile(true, path);
  sdl2w::log(sdl2w::DEBUG) << "filtered-message" << sdl2w::endl;
  sdl2w::log(sdl2w::INFO) << "visible-message" << sdl2w::endl;
  sdl2w::Logger::setLogToFile(false);
  std::ifstream input(path);
  const std::string contents((std::istreambuf_iterator<char>(input)), {});
  check(contents.find("visible-message") != std::string::npos,
        "logger writes messages at the configured level");
  check(contents.find("filtered-message") == std::string::npos,
        "logger filters messages below the configured level");
  std::remove(path);
  sdl2w::Logger::setLogLevel(sdl2w::DEBUG);
}

void testLocalization() {
  sdl2w::L10n::init({"language-with-no-file"});
  check(std::string_view(sdl2w::L10n::translate("Source text")) ==
            "Source text",
        "missing translation files fall back to source text");
  sdl2w::L10n::loadLanguage("pirate", "[Hello]{Ahoy}\n");
  check(sdl2w::L10n::setLanguage("pirate"),
        "a loaded language can be selected");
  check(std::string_view(sdl2w::L10n::translate("Hello")) == "Ahoy",
        "loaded translations are returned");
  check(std::string_view(sdl2w::L10n::translate("Untranslated")) ==
            "Untranslated",
        "missing entries fall back to source text");
  sdl2w::L10n::setEnabled(false);
  check(std::string_view(sdl2w::L10n::translate("Disabled")) == "Disabled",
        "disabled localization returns the original pointer");
}

void testAnimationAndStore() {
  sdl2w::Sprite first{.name = "first", .renderable = {}};
  sdl2w::Sprite second{.name = "second", .renderable = {}};
  sdl2w::Animation animation("walk", false);
  animation.addSprite({.name = "first", .duration = 10}, first);
  animation.addSprite({.name = "second", .duration = 20}, second);
  animation.update(10.0);
  check(animation.getAnimIndex() == 1,
        "animation advances exactly on a frame boundary");
  animation.update(1000.0);
  check(animation.isFinished() && animation.getAnimIndex() == 1,
        "non-looping animation clamps to its final frame");
  animation.start();
  check(animation.getAnimIndex() == 0 && !animation.isFinished(),
        "animation start resets its frame and completion state");
  animation.update(-1.0);
  check(animation.getAnimIndex() == 0, "negative animation deltas are ignored");

  sdl2w::Store store;
  store.storeSprite("hero", first);
  check(store.hasSprite("hero"), "store exposes resource presence queries");
  bool duplicateRejected = false;
  try {
    store.storeSprite("hero", second);
  } catch (const std::exception&) {
    duplicateRejected = true;
  }
  check(duplicateRejected, "store rejects duplicate resource names");
  auto& definition = store.storeAnimationDefinition("walk", true);
  definition.addSprite("hero", 25);
  auto created = store.createAnimation("walk");
  auto moved = static_cast<sdl2w::Animation&&>(created);
  check(moved.isInitialized(),
        "created animation instances can move without touching templates");
  auto secondInstance = store.createAnimation("walk");
  check(secondInstance.isInitialized() && secondInstance.getAnimIndex() == 0,
        "animation templates create independent instances");
}

void testEvents() {
  sdl2w::Events events;
  int mouseCalls = 0;
  events.setMouseEvent(sdl2w::ON_MOUSE_DOWN, [&](int x, int y, int button) {
    check(x == 3 && y == 4 && button == sdl2w::Events::MOUSE_BUTTON_LEFT,
          "mouse callback receives event coordinates");
    ++mouseCalls;
  });
  events.mousedown(3, 4, sdl2w::Events::MOUSE_BUTTON_LEFT);
  check(mouseCalls == 1 && events.isMouseDown,
        "mouse state and callback update together");
  events.keydown('a');
  check(events.isKeyPressed("A"), "keyboard state records keydown");
  events.clearInputState();
  check(!events.isMouseDown && !events.isKeyPressed("A"),
        "input state clears on lifecycle boundaries");
  check(!events.areControllersEnabled(),
        "controller discovery is opt-in by default");
  events.setControllerDeadZone(2.0);
  check(events.getControllerCount() == 0,
        "controller queries are safe without initialization");
}

void testAssetValidation() {
  sdl2w::Store store;
  sdl2w::Draw draw(store);
  sdl2w::AssetLoader loader(draw, store);
  auto valid = loader.validateAssetsFromFile(sdl2w::ASSET_FILE,
                                             "assets/valid-assets.txt");
  check(valid.success && valid.assetCount == 6,
        "valid asset manifests pass preflight validation");
  auto invalid = loader.validateAssetsFromFile(sdl2w::ASSET_FILE,
                                               "assets/invalid-assets.txt");
  check(!invalid.success && !invalid.issues.empty() &&
            invalid.issues[0].line != 0,
        "invalid asset manifests report line-numbered diagnostics");
}

void testWindowAndText() {
  sdl2w::Window::init();
  check(sdl2w::Window::isInit(), "window subsystem initializes");
  {
    sdl2w::Store store;
    {
      sdl2w::Window window(store,
                           {.mode = sdl2w::CPU,
                            .title = "sdl2w tests",
                            .w = 160,
                            .h = 120,
                            .x = 0,
                            .y = 0,
                            .renderW = 160,
                            .renderH = 120,
                            .vsync = false,
                            .maxDeltaTime = 25.0});
      check(sdl2w::Window::getActiveWindow() == &window,
            "window registers as the single active instance");
      check(!window.getEvents().areControllersEnabled(),
            "window construction does not scan controllers");
      check(window.getSystemCursor() == sdl2w::SystemCursor::Arrow,
            "window starts with the default arrow cursor");
      check(window.isCursorVisible(), "window starts with a visible cursor");
      window.setSystemCursor(sdl2w::SystemCursor::Hand);
      check(window.getSystemCursor() == sdl2w::SystemCursor::Hand,
            "setSystemCursor updates the active system cursor");
      window.setSystemCursor(sdl2w::SystemCursor::Crosshair);
      check(window.getSystemCursor() == sdl2w::SystemCursor::Crosshair,
            "setSystemCursor can switch to another system cursor");
      window.resetCursor();
      check(window.getSystemCursor() == sdl2w::SystemCursor::Arrow,
            "resetCursor restores the default arrow cursor");
      window.setCursorVisible(false);
      check(!window.isCursorVisible(), "setCursorVisible can hide the cursor");
      window.setCursorVisible(true);
      check(window.isCursorVisible(), "setCursorVisible can show the cursor");
      window.setColorCursorFromFile("../example/assets/ken_example.png", 0, 0);
      check(window.hasColorCursor(),
            "setColorCursorFromFile activates a color cursor");
      window.resetCursor();
      check(!window.hasColorCursor() &&
                window.getSystemCursor() == sdl2w::SystemCursor::Arrow,
            "resetCursor clears a color cursor");
      bool missingImageRejected = false;
      try {
        window.setColorCursorFromFile("missing-cursor.png", 0, 0);
      } catch (const std::exception&) {
        missingImageRejected = true;
      }
      check(missingImageRejected, "missing cursor images are rejected");
      bool hotspotRejected = false;
      try {
        window.setColorCursorFromFile("../example/assets/ken_example.png",
                                      99999, 0);
      } catch (const std::exception&) {
        hotspotRejected = true;
      }
      check(hotspotRejected, "hotspots outside the image are rejected");
      check(window.getAverageFrameTime() == 0.0 && window.getFps() == 0.0,
            "frame statistics are safe before the render loop starts");
      store.loadAndStoreFont("default", "../example/assets/monofonto.ttf");
      check(!store.hasFont("default", 24),
            "registered fonts do not eagerly open every size");
      check(store.getFont("default", 24) != nullptr &&
                store.hasFont("default", 24),
            "font size combinations open and cache on first use");
      check(store.getFont("default", 24, true) != nullptr &&
                store.hasFont("default", 24, true),
            "outlined font combinations are independently cached");
      auto& draw = window.getDraw();
      draw.setTextCacheLimit(2);
      const sdl2w::RenderTextParams textParams{.fontName = "default",
                                               .fontSize = sdl2w::TEXT_SIZE_16,
                                               .x = 1,
                                               .y = 1,
                                               .color = {255, 255, 255, 255}};
      draw.drawText("one", textParams);
      draw.drawText("two", textParams);
      draw.drawText("three", textParams);
      check(draw.getTextCacheSize() == 2,
            "static text cache evicts least-recently-used entries");
      draw.drawDynamicText("score", "1", textParams);
      draw.drawDynamicText("score", "123456", textParams);
      check(draw.getDynamicTextCount() == 1,
            "dynamic text reuses a named streaming texture slot");
      bool secondWindowRejected = false;
      try {
        sdl2w::Store otherStore;
        sdl2w::Window other(otherStore,
                            {.mode = sdl2w::CPU,
                             .title = "second",
                             .w = 1,
                             .h = 1,
                             .x = 0,
                             .y = 0,
                             .renderW = 1,
                             .renderH = 1,
                             .vsync = false});
      } catch (const std::exception&) {
        secondWindowRejected = true;
      }
      check(secondWindowRejected, "the one-window contract is enforced");
      sdl2w::Window::unInit();
      check(sdl2w::Window::isInit(),
            "SDL cannot be shut down while its Window is alive");
    }
    check(sdl2w::Window::getActiveWindow() == nullptr,
          "window destruction clears the active instance");
  }
  sdl2w::Window::unInit();
  check(!sdl2w::Window::isInit(), "window subsystem shuts down cleanly");
}

void testWindowOptions() {
  sdl2w::Window::init();
  {
    sdl2w::Store store;
    {
      sdl2w::Window window(store,
                           {.mode = sdl2w::CPU,
                            .title = "sdl2w option tests",
                            .w = 160,
                            .h = 120,
                            .x = 0,
                            .y = 0,
                            .renderW = 80,
                            .renderH = 60,
                            .vsync = false,
                            .resizable = true,
                            .controllerAsKeys = false,
                            .windowSizedIntermediate = true});
      check(window.getSdlWindow() != nullptr,
            "getSdlWindow exposes the SDL window");
      const auto initial = window.getRenderDims();
      check(initial.first > 0 && initial.second > 0,
            "window-sized mode reports the renderer output size");
      auto& draw = window.getDraw();
      check(draw.getIntermediate() != nullptr,
            "window-sized mode keeps an intermediate texture");
      check(draw.resizeIntermediate(200, 150),
            "resizeIntermediate succeeds for a valid size");
      check(draw.getRenderSize() == std::make_pair(200, 150),
            "resizeIntermediate updates the render size");
      const auto dimsBefore = window.getDims();
      SDL_Event foreign;
      SDL_zero(foreign);
      foreign.type = SDL_WINDOWEVENT;
      foreign.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
      foreign.window.windowID = SDL_GetWindowID(window.getSdlWindow()) + 1000;
      foreign.window.data1 = 999;
      foreign.window.data2 = 777;
      SDL_PushEvent(&foreign);
      window.renderLoop();
      check(window.getDims() == dimsBefore,
            "size events for another window leave the tracked dims alone");
      SDL_Texture* raw = SDL_CreateTexture(draw.getSdlRenderer(),
                                           SDL_PIXELFORMAT_RGBA8888,
                                           SDL_TEXTUREACCESS_STATIC,
                                           4,
                                           4);
      if (raw != nullptr) {
        draw.drawTexture(raw, sdl2w::RenderableParams{.scale = {1., 1.}, .x = 0, .y = 0});
        SDL_BlendMode mode = SDL_BLENDMODE_NONE;
        SDL_GetTextureBlendMode(raw, &mode);
        check(mode == SDL_BLENDMODE_BLEND,
              "drawTexture alpha-blends caller-owned textures");
        SDL_DestroyTexture(raw);
      }
      {
        SDL_Texture* additive = SDL_CreateTexture(draw.getSdlRenderer(),
                                                  SDL_PIXELFORMAT_RGBA8888,
                                                  SDL_TEXTUREACCESS_STATIC,
                                                  4,
                                                  4);
        SDL_Texture* rawStored = SDL_CreateTexture(draw.getSdlRenderer(),
                                                   SDL_PIXELFORMAT_RGBA8888,
                                                   SDL_TEXTUREACCESS_STATIC,
                                                   4,
                                                   4);
        if (additive != nullptr && rawStored != nullptr) {
          SDL_SetTextureBlendMode(additive, SDL_BLENDMODE_ADD);
          store.storeTexture("blend-owned", sdl2w::Store::TexturePtr(additive));
          SDL_BlendMode mode = SDL_BLENDMODE_NONE;
          SDL_GetTextureBlendMode(store.getTexture("blend-owned"), &mode);
          check(mode == SDL_BLENDMODE_ADD,
                "storing a TexturePtr keeps its configured blend mode");
          SDL_SetTextureBlendMode(rawStored, SDL_BLENDMODE_NONE);
          store.storeTexture("blend-raw", rawStored);
          mode = SDL_BLENDMODE_NONE;
          SDL_GetTextureBlendMode(store.getTexture("blend-raw"), &mode);
          check(mode == SDL_BLENDMODE_BLEND,
                "storing a raw texture applies the alpha-blend default");
        }
      }
      check(!draw.resizeIntermediate(0, 0) &&
                draw.getRenderSize() == std::make_pair(200, 150) &&
                draw.getIntermediate() != nullptr,
            "a failed resize keeps the previous intermediate and size");
    }
    {
      sdl2w::Window window(store,
                           {.mode = sdl2w::CPU,
                            .title = "sdl2w no intermediate",
                            .w = 160,
                            .h = 120,
                            .x = 0,
                            .y = 0,
                            .renderW = 80,
                            .renderH = 60,
                            .vsync = false,
                            .useIntermediate = false});
      auto& draw = window.getDraw();
      check(draw.getIntermediate() == nullptr,
            "useIntermediate=false creates no intermediate texture");
      draw.drawRect(0, 0, 8, 8, {255, 0, 0, 255});
      draw.renderIntermediate();
      check(draw.resizeIntermediate(40, 30) &&
                draw.getRenderSize() == std::make_pair(40, 30),
            "resizeIntermediate only records the size without an intermediate");
    }
    {
      // controllerAsKeys (the default): a controller that is unplugged and
      // plugged in again keeps working, and its held keys are released.
      sdl2w::Window window(store,
                           {.mode = sdl2w::CPU,
                            .title = "sdl2w controller reconnect",
                            .w = 160,
                            .h = 120,
                            .x = 0,
                            .y = 0,
                            .renderW = 80,
                            .renderH = 60,
                            .vsync = false});
      auto& events = window.getEvents();
      auto plugIn = [&]() -> std::pair<int, SDL_Joystick*> {
        const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                                                    SDL_CONTROLLER_AXIS_MAX,
                                                    SDL_CONTROLLER_BUTTON_MAX,
                                                    0);
        window.renderLoop();
        return {index, index >= 0 ? SDL_JoystickOpen(index) : nullptr};
      };
      auto press = [&](SDL_Joystick* joy, int down) {
        SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_A, down);
        window.renderLoop();
      };
      auto [first, joy1] = plugIn();
      check(joy1 != nullptr, "a virtual controller attaches");
      if (joy1 != nullptr) {
        press(joy1, 1);
        check(events.isKeyPressed("Space"),
              "controller A presses Space with controllerAsKeys");
        SDL_JoystickClose(joy1);
        SDL_JoystickDetachVirtual(first);
        window.renderLoop();
        check(!events.isKeyPressed("Space"),
              "unplugging the controller releases the keys it held");
        auto [second, joy2] = plugIn();
        check(joy2 != nullptr, "a replacement virtual controller attaches");
        if (joy2 != nullptr) {
          press(joy2, 1);
          check(events.isKeyPressed("Space"),
                "a reconnected controller presses Space again");
          press(joy2, 0);
          SDL_JoystickClose(joy2);
          SDL_JoystickDetachVirtual(second);
          window.renderLoop();
        }
      }
    }
  }
  sdl2w::Window::unInit();
  check(sdl2w::resolvePath("assets/x.png") == "assets/x.png",
        "resolvePath leaves relative paths alone off Vita");
}

} // namespace

int main() {
  testLogger();
  testLocalization();
  testAnimationAndStore();
  testEvents();
  testAssetValidation();
  testWindowAndText();
  testWindowOptions();
  if (failures != 0) {
    std::cerr << failures << " test(s) failed\n";
    return 1;
  }
#ifdef SDL2W_USE_MODULES
  std::cout << "module API: all behavioral tests passed\n";
#else
  std::cout << "header API: all behavioral tests passed\n";
#endif
  return 0;
}
