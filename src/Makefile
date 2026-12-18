CODE = \
lib/Window.cpp \
lib/Draw.cpp \
lib/Logger.cpp \
lib/Store.cpp \
lib/AssetLoader.cpp \
lib/Events.cpp \
lib/Animation.cpp \
lib/L10n.cpp \
lib/Init.cpp \
lib/EmscriptenHelpers.cpp

TARGET ?= native
.DEFAULT_GOAL := native
BASE_BUILD_DIR = build

include modules/make/config.mk

BMIN_URL ?= https://github.com/benjamin-t-brown/bmin.git
BMIN_REF ?= experiment/cpp-modules
BMIN_REPO ?= ../bmin
BMIN_SRC = $(BMIN_REPO)/src
BMIN_BUILD_OUT = $(BMIN_REPO)/bmin
BMIN_BUILT_HEADER_LIB = $(BMIN_BUILD_OUT)/lib/libbmin.a
BMIN_BUILT_MODULE_LIB = $(BMIN_BUILD_OUT)/lib/libbmin_modules.a
BMIN_BUILT_INCLUDE = $(BMIN_BUILD_OUT)/include
BMIN_BUILT_MODULES = $(BMIN_BUILD_OUT)/modules
BMIN_HEADER_INPUTS = \
	$(wildcard $(BMIN_SRC)/lib/*.cpp) \
	$(wildcard $(BMIN_SRC)/lib/*.h) \
	$(wildcard $(BMIN_SRC)/lib/internal/*)
BMIN_MODULE_INPUTS = \
	$(wildcard $(BMIN_SRC)/modules/*.cppm) \
	$(wildcard $(BMIN_SRC)/modules/*.cpp) \
	$(wildcard $(BMIN_SRC)/modules/make/*)

DEPS_DIR = .
DEPS_BMIN_DIR = $(DEPS_DIR)/bmin
DEPS_BMIN_HEADER_LIB = $(DEPS_BMIN_DIR)/libbmin.a
DEPS_BMIN_MODULE_LIB = $(DEPS_BMIN_DIR)/libbmin_modules.a
DEPS_BMIN_MODULES = $(DEPS_BMIN_DIR)/modules
DEPS_BMIN_STAMP = $(DEPS_BMIN_DIR)/.artifacts-ready

INSTALL_DIR = ../sdl2w

# The Vita build is classic-header only and fully isolated from the native
# bundle: it compiles bmin's classic sources with the Vita compiler into its
# own directories and never runs bmin's native or module targets.
VITASDK ?= /c/progs/vitasdk
VITA_BMIN_INC = $(BASE_BUILD_DIR)/bmin-vita
VITA_BMIN_LIB = $(BASE_BUILD_DIR)/lib-vita/libbmin.a
VITA_BMIN_OBJ_DIR = $(BASE_BUILD_DIR)/obj-vita/bmin
VITA_BMIN_SOURCES = $(wildcard $(BMIN_SRC)/lib/*.cpp)
VITA_BMIN_OBJECTS = $(patsubst $(BMIN_SRC)/lib/%.cpp,$(VITA_BMIN_OBJ_DIR)/%.o,$(VITA_BMIN_SOURCES))
VITA_BMIN_STAMP = $(VITA_BMIN_INC)/.headers-ready

EMCC_SDL_PORTS = \
-s USE_SDL=2 \
-s USE_SDL_IMAGE=2 \
-s USE_SDL_MIXER=2 -s SDL2_MIXER_FORMATS='["ogg"]' \
-s SDL2_IMAGE_FORMATS='["png"]' \
-s USE_SDL_TTF=2 \
-s USE_SDL_GFX=2

DEBUG = true
ifeq ($(TARGET),wasm)
  CLASSIC_INCLUDES = -iquote .
  CLASSIC_FLAGS = -Wall -std=c++23 -Oz -flto $(EMCC_SDL_PORTS)
  CLASSIC_LIBS = $(DEPS_BMIN_HEADER_LIB)
  CXX = em++
  AR = emar
else ifeq ($(TARGET),vita)
  VITASDK ?= /c/progs/vitasdk
  CLASSIC_INCLUDES = -iquote $(VITA_BMIN_INC) -iquote . -I$(VITASDK)/arm-vita-eabi/include
  CLASSIC_FLAGS = -Wall -Wno-psabi -std=c++23 -O2
  CLASSIC_LIBS = $(VITA_BMIN_LIB)
  CXX = $(VITASDK)/bin/arm-vita-eabi-g++
  AR = $(VITASDK)/bin/arm-vita-eabi-ar
else
  CLASSIC_INCLUDES = -iquote .
  CLASSIC_FLAGS = -Wall -std=c++23
  CLASSIC_LIBS = -L$(DEPS_BMIN_DIR) -lbmin
  AR ?= ar
  ifeq ($(OS),Windows_NT)
    CLASSIC_LIBS += -mconsole -lmingw32 -lSDL2main -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lSDL2_gfx
  else
    ifeq ($(SDL2W_HOST_OS),Darwin)
      CLASSIC_LIBS += -L/opt/homebrew/lib -L/usr/local/lib -lSDL2main -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lSDL2_gfx
      CLASSIC_INCLUDES += -I/opt/homebrew/include -I/usr/local/include
    else
      CLASSIC_LIBS += -lSDL2main -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lSDL2_gfx
    endif
  endif
  ifeq ($(DEBUG),true)
    CLASSIC_FLAGS += -g
  endif
endif

# The native layout (build/obj, build/lib/libsdl2w.a) is consumed in place by
# pinned classic-header consumers; other targets get their own directories so
# objects are never shared between toolchains.
ifeq ($(TARGET),native)
  TARGET_DIR_SUFFIX =
else
  TARGET_DIR_SUFFIX = -$(TARGET)
endif
OBJ_OUTPUT_DIR = $(BASE_BUILD_DIR)/obj$(TARGET_DIR_SUFFIX)
LIB_OUTPUT_DIR = $(BASE_BUILD_DIR)/lib$(TARGET_DIR_SUFFIX)
TOOLS_OUTPUT_DIR = $(BASE_BUILD_DIR)/tools
OBJECTS = $(patsubst %.cpp,$(OBJ_OUTPUT_DIR)/%.o,$(CODE))
DEPENDS = $(patsubst %.cpp,$(OBJ_OUTPUT_DIR)/%.d,$(CODE))
LIB_SDL2W = $(LIB_OUTPUT_DIR)/libsdl2w.a
HEADER_SRC_DIR = lib

.PHONY: all native wasm vita install-vita files test dist install-headers install-modules clean clean-deps \
  bmin modules tools $(OBJ_OUTPUT_DIR) $(LIB_OUTPUT_DIR) $(TOOLS_OUTPUT_DIR)

$(BMIN_REPO)/.git:
	@mkdir -p $(dir $(BMIN_REPO))
	@if [ ! -d "$(BMIN_REPO)/.git" ]; then \
		echo "Cloning bmin from $(BMIN_URL) ($(BMIN_REF))..."; \
		git clone --depth 1 --branch $(BMIN_REF) $(BMIN_URL) $(BMIN_REPO); \
	fi

$(BMIN_BUILT_HEADER_LIB): $(BMIN_REPO)/.git $(BMIN_HEADER_INPUTS)
	@echo "Building both bmin APIs for the SDL2W bundle..."
	@$(MAKE) -C $(BMIN_SRC) native \
		CXX="$(CXX)" \
		BMIN_MODULE_CXXFLAGS="$(SDL2W_MODULE_CXXFLAGS)" \
		BMIN_MODULE_INTERFACE_FLAGS="$(SDL2W_MODULE_INTERFACE_FLAGS)"

$(BMIN_BUILT_MODULE_LIB): $(BMIN_BUILT_HEADER_LIB) $(BMIN_MODULE_INPUTS)
	@$(MAKE) -C $(BMIN_SRC)/modules install \
		CXX="$(CXX)" \
		BMIN_MODULE_CXXFLAGS="$(SDL2W_MODULE_CXXFLAGS)" \
		BMIN_MODULE_INTERFACE_FLAGS="$(SDL2W_MODULE_INTERFACE_FLAGS)"
	@test -f $@

$(DEPS_BMIN_STAMP): $(BMIN_BUILT_HEADER_LIB) $(BMIN_BUILT_MODULE_LIB)
	rm -rf $(DEPS_BMIN_DIR)
	@mkdir -p $(DEPS_BMIN_DIR)/modules
	cp -R $(BMIN_BUILT_INCLUDE)/* $(DEPS_BMIN_DIR)/
	cp -f $(BMIN_BUILT_HEADER_LIB) $(DEPS_BMIN_HEADER_LIB)
	cp -f $(BMIN_BUILT_MODULE_LIB) $(DEPS_BMIN_MODULE_LIB)
	cp -R $(BMIN_BUILT_MODULES)/* $(DEPS_BMIN_MODULES)/
	@touch $@

bmin: $(DEPS_BMIN_STAMP)

ifeq ($(TARGET),vita)
$(OBJECTS): | $(VITA_BMIN_STAMP)
else
$(OBJECTS): | $(DEPS_BMIN_STAMP)
endif

native:
	@$(MAKE) all TARGET=native

# The classic wasm API remains available through TARGET=wasm. The existing
# named-module wasm bundle is also produced from the same checked-out sources.
wasm: $(DEPS_BMIN_STAMP)
	@$(MAKE) $(BASE_BUILD_DIR)/lib-wasm/libsdl2w.a TARGET=wasm
	@$(MAKE) -C modules lib TARGET=wasm
	@$(MAKE) -C $(BMIN_SRC) clean
	@$(MAKE) -C $(BMIN_SRC) all TARGET=wasm
	@mkdir -p $(INSTALL_DIR)/lib/wasm
	@cp -f $(BASE_BUILD_DIR)/lib-wasm/libsdl2w.a $(INSTALL_DIR)/lib/wasm/
	@cp -f $(BMIN_BUILT_HEADER_LIB) $(INSTALL_DIR)/lib/wasm/libbmin.a
	@cp -f modules/build-wasm/libsdl2w_modules.a $(INSTALL_DIR)/lib/wasm/
	@cp -f modules/build-wasm/libbmin_modules.a $(INSTALL_DIR)/lib/wasm/
	@mkdir -p $(INSTALL_DIR)/include/bmin
	@cp -f $(HEADER_SRC_DIR)/*.h $(INSTALL_DIR)/include/
	@cp -R $(DEPS_BMIN_DIR)/internal $(INSTALL_DIR)/include/bmin/
	@cp -f $(DEPS_BMIN_DIR)/*.h $(INSTALL_DIR)/include/bmin/
	@$(MAKE) -C modules install-files
	@# The wasm bmin build reused the native bmin output paths; drop them so the
	@# next native build rebuilds (and re-stages) native bmin archives.
	@$(MAKE) -C $(BMIN_SRC) clean
	@echo "Created classic and module wasm archives at $(INSTALL_DIR)/lib/wasm"

# Vita support is classic-header only; it is carried from main and is not built on Windows.
# Output: ../sdl2w/lib/vita/{libsdl2w.a,libbmin.a} plus the shared headers.
vita: $(BMIN_REPO)/.git
	@$(MAKE) install-vita TARGET=vita

$(VITA_BMIN_STAMP): $(BMIN_REPO)/.git $(BMIN_HEADER_INPUTS)
	@rm -rf $(VITA_BMIN_INC)
	@mkdir -p $(VITA_BMIN_INC)/bmin
	cp -R $(BMIN_SRC)/lib/*.h $(BMIN_SRC)/lib/internal $(VITA_BMIN_INC)/bmin/
	@touch $@

$(VITA_BMIN_OBJ_DIR)/%.o: $(BMIN_SRC)/lib/%.cpp $(VITA_BMIN_STAMP)
	@mkdir -p $(@D)
	$(CXX) $(CLASSIC_FLAGS) -I$(VITASDK)/arm-vita-eabi/include -iquote $(VITA_BMIN_INC)/bmin -c $< -o $@

$(VITA_BMIN_LIB): $(VITA_BMIN_OBJECTS)
	@mkdir -p $(@D)
	$(AR) rcs $@ $(VITA_BMIN_OBJECTS)

install-vita: $(LIB_SDL2W) $(VITA_BMIN_LIB)
	@mkdir -p $(INSTALL_DIR)/lib/vita $(INSTALL_DIR)/include/bmin
	cp -f $(LIB_SDL2W) $(VITA_BMIN_LIB) $(INSTALL_DIR)/lib/vita/
	cp -f $(HEADER_SRC_DIR)/*.h $(INSTALL_DIR)/include/
	cp -R $(VITA_BMIN_INC)/bmin/* $(INSTALL_DIR)/include/bmin/
	@echo "Created classic-only Vita archives at $(INSTALL_DIR)/lib/vita"

files:
	@echo $(CODE)

all: dist

test: native
	@$(MAKE) -C $(BMIN_SRC)/modules check \
		CXX="$(CXX)" \
		BMIN_MODULE_CXXFLAGS="$(SDL2W_MODULE_CXXFLAGS)" \
		BMIN_MODULE_INTERFACE_FLAGS="$(SDL2W_MODULE_INTERFACE_FLAGS)"
	@$(MAKE) -C modules check
	@$(MAKE) -C ../example clean
	@$(MAKE) -C ../example all
	@$(MAKE) -C ../tests clean
	@$(MAKE) -C ../tests all
	@$(MAKE) -C ../tests run

$(OBJ_OUTPUT_DIR) $(LIB_OUTPUT_DIR) $(TOOLS_OUTPUT_DIR):
	@mkdir -p $@

$(LIB_SDL2W): $(OBJECTS) | $(LIB_OUTPUT_DIR)
	$(AR) rcs $@ $(OBJECTS)

install-headers: $(LIB_SDL2W) $(DEPS_BMIN_STAMP)
	@echo "Installing classic SDL2W headers and libraries at $(INSTALL_DIR)"
	@mkdir -p $(INSTALL_DIR)/lib $(INSTALL_DIR)/include/bmin
	cp -f $(LIB_SDL2W) $(INSTALL_DIR)/lib/
	cp -f $(DEPS_BMIN_HEADER_LIB) $(INSTALL_DIR)/lib/
	cp -f $(HEADER_SRC_DIR)/*.h $(INSTALL_DIR)/include/
	cp -R $(DEPS_BMIN_DIR)/internal $(INSTALL_DIR)/include/bmin/
	cp -f $(DEPS_BMIN_DIR)/*.h $(INSTALL_DIR)/include/bmin/

install-modules: $(DEPS_BMIN_STAMP)
	@$(MAKE) -C modules install TARGET=native \
		CXX="$(CXX)" \
		SDL2W_MODULE_CXXFLAGS="$(SDL2W_MODULE_CXXFLAGS)" \
		SDL2W_MODULE_INTERFACE_FLAGS="$(SDL2W_MODULE_INTERFACE_FLAGS)"
	@mkdir -p $(INSTALL_DIR)/lib $(INSTALL_DIR)/modules/bmin
	cp -f $(DEPS_BMIN_MODULE_LIB) $(INSTALL_DIR)/lib/
	cp -R $(DEPS_BMIN_MODULES)/* $(INSTALL_DIR)/modules/bmin/

dist: install-headers install-modules
	@echo "Created dual-ship SDL2W bundle at $(INSTALL_DIR)"

modules: $(DEPS_BMIN_STAMP)
	@$(MAKE) -C modules all \
		CXX="$(CXX)" \
		SDL2W_MODULE_CXXFLAGS="$(SDL2W_MODULE_CXXFLAGS)" \
		SDL2W_MODULE_INTERFACE_FLAGS="$(SDL2W_MODULE_INTERFACE_FLAGS)"

tools: $(DEPS_BMIN_STAMP)
	@$(MAKE) -C modules lib
	@$(MAKE) -C tools

-include $(DEPENDS)

$(OBJ_OUTPUT_DIR)/%.o: %.cpp | $(OBJ_OUTPUT_DIR)
	@mkdir -p $(@D)
	$(CXX) $(CLASSIC_FLAGS) $(CLASSIC_INCLUDES) -MMD -MP -c $< -o $@

clean:
	@echo "Cleaning SDL2W build outputs..."
	rm -rf $(BASE_BUILD_DIR)
	rm -rf $(DEPS_BMIN_DIR)
	rm -rf $(INSTALL_DIR)
	@if [ -f modules/Makefile ]; then $(MAKE) -C modules clean; fi
	@if [ -f "$(BMIN_SRC)/Makefile" ]; then $(MAKE) -C $(BMIN_SRC) clean; fi

clean-deps: clean
	@echo "Removing bmin clone at $(BMIN_REPO)..."
	rm -rf $(BMIN_REPO)
