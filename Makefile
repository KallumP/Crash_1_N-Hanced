# c1 Makefile

# sources
SRC =	src/ns.cpp \
	src/pad.cpp \
	src/math.cpp \
	src/audio.cpp \
	src/midi.cpp \
	src/cam.cpp \
	src/solid.cpp \
	src/slst.cpp \
	src/level.cpp \
	src/misc.cpp \
	src/gfx.cpp \
	src/gool.cpp \
	src/pbak.cpp \
	src/title.cpp \
	src/main.cpp \
	src/pc/init.cpp \
	src/pc/math.cpp \
	src/pc/pad.cpp \
	src/pc/controls.cpp \
	src/pc/gamepad.cpp \
	src/pc/config.cpp \
	src/pc/settings.cpp \
	src/pc/speed.cpp \
	src/pc/loading.cpp \
	src/pc/time.cpp \
	src/pc/replay.cpp \
	src/pc/recording_files.cpp \
	src/pc/slide_files.cpp \
	src/pc/new_recording.cpp \
	src/pc/release_version.cpp \
	src/pc/follow.cpp \
	src/pc/tween.cpp \
	src/pc/fps.cpp \
	src/pc/spin.cpp \
	src/pc/jumpgrace.cpp \
	src/pc/doublejump.cpp \
	src/pc/hyperspin.cpp \
	src/pc/slide.cpp \
	src/pc/islandcam.cpp \
	src/pc/mapfollow.cpp \
	src/pc/playerlayout.cpp \
	src/pc/coop.cpp \
	src/pc/coop_respawn.cpp \
	src/pc/fade.cpp \
	src/pc/ghost.cpp \
	src/pc/ride.cpp \
	src/pc/borrow.cpp \
	src/pc/outfit.cpp \
	src/pc/standin.cpp \
	src/pc/standin_model.cpp \
	src/pc/standin_retarget.cpp \
	src/pc/standin_walk.cpp \
	src/pc/sequel_convert.cpp \
	src/pc/sequel_level.cpp \
	src/pc/sequel_model.cpp \
	src/pc/sequel_parts.cpp \
	src/pc/sequel_resample.cpp \
	src/pc/coop_game.cpp \
	src/pc/levelfloor_game.cpp \
	src/pc/mapfollow_game.cpp \
	src/pc/playerlayout_game.cpp \
	src/pc/titlestate_game.cpp \
	src/pc/ride_game.cpp \
	src/pc/borrow_game.cpp \
	src/pc/standin_game.cpp \
	src/pc/slst_wide.cpp \
	src/pc/slst_wide_game.cpp \
	src/pc/shadow_depth.cpp \
	src/pc/shadow_outline.cpp \
	src/pc/shadow_outline_game.cpp \
	src/pc/firstperson.cpp \
	src/pc/firstperson_game.cpp \
	src/pc/thirdperson.cpp \
	src/pc/levelahead_game.cpp \
	src/pc/levelworlds_game.cpp \
	src/pc/level_polygon.cpp \
	src/pc/boulder_pits_and_pillars.cpp \
	src/pc/boulder_walls.cpp \
	src/pc/widescreen.cpp \
	src/pc/widescreen_game.cpp \
	src/pc/levelend.cpp \
	src/pc/audiosong.cpp \
	src/pc/boxhud.cpp \
	src/pc/enhancedtitle.cpp \
	src/pc/custommenu.cpp \
	src/pc/custom_levels_continue.cpp \
	src/pc/boxtotals.cpp \
	src/pc/card.cpp \
	src/pc/cardicon.cpp \
	src/pc/card_game.cpp \
	src/pc/savepoint.cpp \
	src/pc/bonus_return.cpp \
	src/pc/title_map.cpp \
	src/pc/first_zone.cpp \
	src/pc/gemless_saving.cpp \
	src/pc/gemless_saving_game.cpp \
	src/pc/gool_paging.cpp \
	src/pc/slash.cpp \
	src/pc/screen_fit.cpp \
	src/pc/fullscreen.cpp \
	src/pc/replay_speed.cpp \
	src/pc/death_proof_gems.cpp \
	src/pc/time_trial.cpp \
	src/pc/trial_clock_model.cpp \
	src/pc/made_model.cpp \
	src/pc/levelfloor.cpp \
	src/pc/death_proof_gems_game.cpp \
	src/pc/dark_level_masks.cpp \
	src/pc/dark_object_light.cpp \
	src/pc/dark_map_light.cpp \
	src/pc/dark_level_masks_game.cpp \
	src/pc/trial_clock_game.cpp \
	src/pc/gool_children.cpp \
	src/pc/gool_link.cpp \
	src/pc/gool_position.cpp \
	src/pc/main_entity.cpp \
	src/pc/doublejump_game.cpp \
	src/pc/hyperspin_game.cpp \
	src/pc/playerlook_game.cpp \
	src/pc/slide_game.cpp \
	src/pc/boxhud_game.cpp \
	src/pc/enhancedtitle_game.cpp \
	src/pc/custommenu_game.cpp \
	src/pc/custom_levels_continue_game.cpp \
	src/pc/savepoint_game.cpp \
	src/pc/cardicon_game.cpp \
	src/pc/gfx/tex.cpp \
	src/pc/gfx/texcopy.cpp \
	src/pc/gfx/uvmap.cpp \
	src/pc/gfx/sheet.cpp \
	src/pc/gfx/soft.cpp \
	src/pc/gfx/gl.cpp \
	src/pc/gfx/ghost_prims.cpp \
	src/pc/gfx/shadow_order.cpp \
	src/pc/sound/util.cpp \
	src/pc/sound/midi.cpp \
	src/pc/sound/stream.cpp \
	src/pc/sound/audio.cpp \
	src/pc/object_pool.cpp \
	src/pc/sound/mix.cpp \
	src/ext/gui.cpp

# test sources (run with utest.h), plus the game sources they test
TEST_SRC = $(wildcard tests/*.c tests/*.cpp) \
	src/pc/gfx/ghost_prims.cpp \
	src/pc/gfx/shadow_order.cpp \
	src/pc/gfx/sheet.cpp \
	src/pc/slst_wide.cpp \
	src/pc/shadow_depth.cpp \
	src/pc/shadow_outline.cpp \
	src/pc/firstperson.cpp \
	src/pc/thirdperson.cpp \
	src/pc/level_polygon.cpp \
	src/pc/boulder_pits_and_pillars.cpp \
	src/pc/boulder_walls.cpp \
	src/pc/preview.cpp \
	src/pc/gfx/uvmap.cpp \
	src/pc/gfx/texcopy.cpp \
	src/ns.cpp \
	src/pad.cpp \
	src/pbak.cpp \
	src/math.cpp \
	src/audio.cpp \
	src/midi.cpp \
	src/pc/math.cpp \
	src/pc/pad.cpp \
	src/pc/controls.cpp \
	src/pc/gamepad.cpp \
	src/pc/config.cpp \
	src/pc/settings.cpp \
	src/pc/speed.cpp \
	src/pc/loading.cpp \
	src/pc/time.cpp \
	src/pc/replay.cpp \
	src/pc/recording_files.cpp \
	src/pc/slide_files.cpp \
	src/pc/new_recording.cpp \
	src/pc/follow.cpp \
	src/pc/tween.cpp \
	src/pc/fps.cpp \
	src/pc/spin.cpp \
	src/pc/jumpgrace.cpp \
	src/pc/doublejump.cpp \
	src/pc/hyperspin.cpp \
	src/pc/slide.cpp \
	src/pc/islandcam.cpp \
	src/pc/mapfollow.cpp \
	src/pc/playerlayout.cpp \
	src/pc/coop.cpp \
	src/pc/coop_respawn.cpp \
	src/pc/fade.cpp \
	src/pc/ghost.cpp \
	src/pc/ride.cpp \
	src/pc/borrow.cpp \
	src/pc/outfit.cpp \
	src/pc/standin.cpp \
	src/pc/standin_model.cpp \
	src/pc/standin_retarget.cpp \
	src/pc/standin_walk.cpp \
	src/pc/sequel_convert.cpp \
	src/pc/sequel_level.cpp \
	src/pc/sequel_model.cpp \
	src/pc/sequel_parts.cpp \
	src/pc/sequel_resample.cpp \
	src/pc/levelend.cpp \
	src/pc/audiosong.cpp \
	src/pc/boxhud.cpp \
	src/pc/enhancedtitle.cpp \
	src/pc/custommenu.cpp \
	src/pc/custom_levels_continue.cpp \
	src/pc/boxtotals.cpp \
	src/pc/card.cpp \
	src/pc/cardicon.cpp \
	src/pc/savepoint.cpp \
	src/pc/bonus_return.cpp \
	src/pc/title_map.cpp \
	src/pc/first_zone.cpp \
	src/pc/gemless_saving.cpp \
	src/pc/gool_paging.cpp \
	src/pc/slash.cpp \
	src/pc/screen_fit.cpp \
	src/pc/widescreen.cpp \
	src/pc/fullscreen.cpp \
	src/pc/replay_speed.cpp \
	src/pc/death_proof_gems.cpp \
	src/pc/time_trial.cpp \
	src/pc/trial_clock_model.cpp \
	src/pc/made_model.cpp \
	src/pc/levelfloor.cpp \
	src/pc/dark_level_masks.cpp \
	src/pc/dark_object_light.cpp \
	src/pc/dark_map_light.cpp \
	src/pc/gool_children.cpp \
	src/pc/gool_link.cpp \
	src/pc/gool_position.cpp \
	src/pc/main_entity.cpp \
	src/pc/sound/audio.cpp \
	src/pc/object_pool.cpp \
	src/pc/sound/midi.cpp \
	src/pc/sound/mix.cpp \
	src/pc/sound/stream.cpp \
	src/pc/sound/util.cpp \
	src/launcher/process.cpp \
	src/launcher/paths.cpp \
	src/launcher/recording_folders.cpp \
	src/launcher/old_recordings.cpp \
	src/launcher/game.cpp \
	src/launcher/settings_file.cpp \
	src/launcher/outfit_edit.cpp \
	src/launcher/model_list.cpp \
	src/launcher/text_file.cpp \
	src/launcher/controls_file.cpp \
	src/launcher/levels.cpp \
	src/launcher/level_title.cpp \
	src/launcher/level_version.cpp \
	src/launcher/streams.cpp \
	src/launcher/extract.cpp \
	src/launcher/disc_image.cpp \
	src/launcher/extraction.cpp \
	src/launcher/command.cpp \
	src/launcher/level_editor.cpp \
	src/launcher/tools.cpp \
	src/launcher/level_build.cpp \
	src/launcher/newer_release.cpp \
	src/launcher/release_download.cpp \
	src/launcher/online_levels.cpp \
	src/launcher/days.cpp \
	src/launcher/announcements.cpp \
	src/launcher/dismissed_announcements.cpp \
	src/launcher/level_updates.cpp \
	src/launcher/tool_output.cpp \
	src/launcher/version.cpp \
	src/launcher/help.cpp

# the launcher (see doc/launcher.md), plus the game sources it uses
LAUNCHER_SRC = src/launcher/main.cpp \
	src/launcher/version.cpp \
	src/launcher/process.cpp \
	src/launcher/paths.cpp \
	src/launcher/recording_folders.cpp \
	src/launcher/old_recordings.cpp \
	src/launcher/game.cpp \
	src/launcher/game_section.cpp \
	src/launcher/help.cpp \
	src/launcher/help_section.cpp \
	src/launcher/settings_file.cpp \
	src/launcher/outfit_edit.cpp \
	src/launcher/model_list.cpp \
	src/launcher/model_preview.cpp \
	src/launcher/text_file.cpp \
	src/launcher/controls_file.cpp \
	src/launcher/controls_section.cpp \
	src/launcher/settings_section.cpp \
	src/launcher/levels.cpp \
	src/launcher/level_title.cpp \
	src/launcher/level_version.cpp \
	src/launcher/streams.cpp \
	src/launcher/extract.cpp \
	src/launcher/disc_image.cpp \
	src/launcher/extraction.cpp \
	src/launcher/extract_section.cpp \
	src/launcher/file_dialog.cpp \
	src/launcher/command.cpp \
	src/launcher/ui.cpp \
	src/launcher/level_editor.cpp \
	src/launcher/tools.cpp \
	src/launcher/level_build.cpp \
	src/launcher/levels_section.cpp \
	src/launcher/online_levels_section.cpp \
	src/launcher/level_download_section.cpp \
	src/launcher/level_delete_section.cpp \
	src/launcher/editor_section.cpp \
	src/launcher/newer_release.cpp \
	src/launcher/release_download.cpp \
	src/launcher/online_levels.cpp \
	src/launcher/days.cpp \
	src/launcher/announcements.cpp \
	src/launcher/dismissed_announcements.cpp \
	src/launcher/announcements_section.cpp \
	src/launcher/level_updates.cpp \
	src/launcher/tool_output.cpp \
	src/launcher/version_corner.cpp \
	src/pc/release_version.cpp \
	src/pc/recording_files.cpp \
	src/pc/slide_files.cpp \
	src/pc/settings.cpp \
	src/pc/outfit.cpp \
	src/pc/standin.cpp \
	src/pc/standin_model.cpp \
	src/pc/standin_retarget.cpp \
	src/pc/standin_walk.cpp \
	src/pc/sequel_convert.cpp \
	src/pc/sequel_level.cpp \
	src/pc/sequel_model.cpp \
	src/pc/sequel_parts.cpp \
	src/pc/sequel_resample.cpp \
	src/pc/controls.cpp \
	src/pc/gamepad.cpp \
	src/pc/config.cpp \
	src/pc/borrow.cpp \
	src/pc/preview.cpp \
	src/pc/gfx/uvmap.cpp \
	src/pc/gfx/texcopy.cpp

OBJ = $(call objects,$(SRC))
OUT = build/Crash_1_N-Hanced_game
TEST_OUT = build/tests
# the launcher, in the top folder: the first thing a player opens
LAUNCHER_OUT = Crash_1_N-Hanced
# c1x's tools with node built in, for the launcher: the level build, the level
# editor and the check for a newer release (see doc/building.md)
TOOLS_OUT = build/c1x_tools

# include dirs.
INCLUDE = -I./src/

# C compiler flags (-g -O3 -Wall)
DEFS = -DCFLAGS_GFX_SW_PERSP -DCFLAGS_GUI
OPT ?= -O2
CFLAGS = -g $(OPT) -fplan9-extensions -m32 -std=gnu17 -Wno-error=incompatible-pointer-types
TEST_CFLAGS = -g -fplan9-extensions -m32 -std=gnu17
TEST_LDLIBS = -lSDL2 -lsndfile -lm -lstdc++
ifeq ($(OS),Windows_NT)
LDLIBS = -lmingw32 -lSDL2main -lSDL2 -lopengl32 -lfluidsynth-3 -lsndfile -lm -lstdc++
# fluidsynth's calls aren't marked as a dll's, so the tests can link their fake ones (tests/fake_fluidsynth.cpp).
# the game is built with this too, and still gets them from the dll
DEFS += -DFLUIDSYNTH_NOT_A_DLL
OUT = build/Crash_1_N-Hanced_game.exe
TEST_OUT = build/tests.exe
LAUNCHER_OUT = Crash_1_N-Hanced.exe
TOOLS_OUT = build/c1x_tools.exe
# linked statically, so the launcher needs no dlls beside it in the top folder
LAUNCHER_LDLIBS = -static -lmingw32 -lSDL2main -lSDL2 -lopengl32 -lws2_32 -lcomdlg32 -lm -lstdc++ -mwindows \
	-lkernel32 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi -lshell32 -ldinput8
# each exe's icon (res/*.ico), linked in as a windows resource
GAME_ICON_OBJ = res/c1x_icon.o
LAUNCHER_ICON_OBJ = res/c1x_launcher_icon.o
else
LDLIBS = -lSDL2 -lGL -lfluidsynth -lsndfile -lm -lstdc++
LAUNCHER_LDLIBS = -lSDL2 -lGL -lm -lstdc++
endif
CFLAGS += $(LDLIBS) $(DEFS)

# compiler/make
CC = gcc
CXX = g++
MAKE = make

# [c]imgui
CIMGUI_PATH = ./src/ext/lib/cimgui
CIMGUI_OBJ = $(CIMGUI_PATH)/imgui/backends/imgui_impl_opengl2.o \
	$(CIMGUI_PATH)/imgui/backends/imgui_impl_sdl.o \
	$(CIMGUI_PATH)/imgui/imgui_draw.o \
	$(CIMGUI_PATH)/imgui/imgui_tables.o \
	$(CIMGUI_PATH)/imgui/imgui_widgets.o \
	$(CIMGUI_PATH)/imgui/imgui.o \
	$(CIMGUI_PATH)/cimgui.o
INCLUDE += -I$(CIMGUI_PATH) -I$(CIMGUI_PATH)/imgui
OBJ = $(CIMGUI_OBJ)
OBJ += $(call objects,$(SRC))
# a source's object, and the list of headers it includes, whether it's C or C++
objects = $(addsuffix .o,$(basename $(1)))
dependencies = $(addsuffix .d,$(basename $(1)))
LAUNCHER_OBJ = $(CIMGUI_OBJ) $(call objects,$(LAUNCHER_SRC))

# C++ sources build with g++, and -iquote rather than -I for src/, so its math.h
# doesn't stand in for the system's <math.h>, which C++ headers include
CXX_INCLUDE = -iquote ./src/ -I$(CIMGUI_PATH) -I$(CIMGUI_PATH)/imgui
# g++ drops the code after a function that returns nothing where it should, so that fails the build
CXXFLAGS = -g $(OPT) -m32 -std=gnu++17 -Werror=return-type $(DEFS)
# the tests build their C sources in one go; their C++ sources are linked in as objects
TEST_OBJ = $(call objects,$(filter %.cpp,$(TEST_SRC)))
TEST_C_SRC = $(filter-out %.cpp,$(TEST_SRC))

# the tools' sources: the level build, the editor's server, the editor's code
# they share, the scripts, and the launcher's commands (downloads and sign-in)
EDITOR_PATH = tools/level_editor
TOOLS_SRC = $(wildcard \
	$(EDITOR_PATH)/builder/*.ts \
	$(EDITOR_PATH)/src/*.ts \
	$(EDITOR_PATH)/server/*.ts \
	$(EDITOR_PATH)/scripts/*.ts \
	$(EDITOR_PATH)/launcher/*.ts) \
	$(EDITOR_PATH)/package.json
# the level editor's page, built by vite into build/editor for the tools to serve, and its sources
EDITOR_PAGE = build/editor/index.html
EDITOR_PAGE_SRC = $(wildcard $(EDITOR_PATH)/src/*.ts $(EDITOR_PATH)/src/*.tsx $(EDITOR_PATH)/src/*/*.ts $(EDITOR_PATH)/src/*/*.tsx) \
	$(EDITOR_PATH)/index.html $(EDITOR_PATH)/vite.config.ts $(EDITOR_PATH)/package.json
# making the tools needs node; without it make builds the rest and says so
HAVE_NODE := $(shell node --version 2>/dev/null)

all: $(SRC) $(OUT) $(LAUNCHER_OUT) tools

clean:
	rm -r $(OBJ) $(OUT)
	rm -f $(TEST_OUT) $(LAUNCHER_OUT) $(call objects,$(LAUNCHER_SRC)) \
		$(call dependencies,$(SRC) $(LAUNCHER_SRC)) $(TEST_OBJ) $(call dependencies,$(TEST_OBJ))
ifeq ($(OS),Windows_NT)
	rm -rf $(dir $(OUT))
endif

# every object file of c1x's own, and the header lists beside them, to build them
# all fresh. src/ext's are left, as they don't include c1x's headers
remove-objects:
	find src tests res \( -name '*.o' -o -name '*.d' \) -not -path 'src/ext/*' -delete

.PHONY: remove-objects

#install:
#	...

$(CIMGUI_OBJ):
	cd $(CIMGUI_PATH) && $(MAKE)

OBJECT_SRC = $(sort $(SRC) $(LAUNCHER_SRC) $(TEST_SRC))

# each object with a .d file beside it naming the headers it includes (-MMD), so
# changing a header rebuilds every object that uses it; -MP keeps a deleted header
# from stopping the build. each C object names its source, or make would try the
# .cpp named below for it first
$(call objects,$(filter %.c,$(OBJECT_SRC))): %.o: %.c
	$(CC) $(INCLUDE) -MMD -MP -c $< -o $@ $(CFLAGS)

%.o: %.cpp
	$(CXX) $(CXX_INCLUDE) -MMD -MP -c $< -o $@ $(CXXFLAGS)

# an object built on the other side of its source's move to C++ has a .d naming the
# source it had there; with nothing to make that from, make would stop
$(patsubst %.cpp,%.c,$(filter %.cpp,$(OBJECT_SRC))):
$(patsubst %.c,%.cpp,$(filter %.c,$(OBJECT_SRC))):

-include $(wildcard $(call dependencies,$(SRC) $(LAUNCHER_SRC) $(TEST_OBJ)))

# the launcher's and game's version, for a release (see doc/releasing.md).
# C1X_VERSION comes from the environment, which make reads as its own variables:
# release.bat sets it before it runs rebuild.bat. Or give it to make:
# make C1X_VERSION=1.3. Without it they have no version. the stamp holds the
# version last built, so release_version.cpp is only built again when the
# version changes
VERSION_STAMP = build/release_version.stamp
include version_stamp.mk

# instead of the %.o: %.cpp rule above, for this one file: the same, with the
# version given as a C string
src/pc/release_version.o: src/pc/release_version.cpp src/pc/release_version.h $(VERSION_STAMP)
	$(CXX) $(CXX_INCLUDE) -c $< -o $@ $(CXXFLAGS) -DC1X_VERSION='"$(C1X_VERSION)"'

res/%_icon.o: res/%.rc res/%.ico
	windres -F pe-i386 --include-dir res $< -o $@

$(OUT): $(OBJ) $(GAME_ICON_OBJ)
	@mkdir -p $(dir $(OUT))
	$(CC) $(OBJ) $(GAME_ICON_OBJ) -o $(OUT) $(CFLAGS)
ifeq ($(OS),Windows_NT)
	$(MAKE) dlls

# copy the toolchain dlls the game depends on into build/, so it runs outside msys2
DLLDIR = $(dir $(shell which gcc))
dlls: $(OUT)
	@todo="$(OUT)"; seen=""; \
	while [ -n "$$todo" ]; do set -- $$todo; f=$$1; shift; todo="$$*"; \
	  for d in $$(objdump -p "$$f" | sed -n 's/.*DLL Name: //p' | tr -d '\r'); do \
	    [ -f "$(DLLDIR)$$d" ] || continue; \
	    case " $$seen " in *" $$d "*) ;; *) seen="$$seen $$d"; todo="$$todo $(DLLDIR)$$d";; esac; \
	  done; \
	done; \
	for d in $$seen; do cp -u "$(DLLDIR)$$d" $(dir $(OUT)); done; \
	echo "copied dlls:$$seen"
endif

.PHONY: launcher
launcher: $(LAUNCHER_OUT)

.PHONY: tools
ifneq ($(HAVE_NODE),)
tools: $(TOOLS_OUT) $(EDITOR_PAGE)
else
tools:
	@echo "skipping $(TOOLS_OUT) and the level editor's page: they need Node.js 18 or later (see doc/building.md)"
endif

# both install the editor's packages first if need be
$(TOOLS_OUT): $(TOOLS_SRC)
	cd $(EDITOR_PATH) && { [ -d node_modules ] || npm install; } && npm run tools-exe

$(EDITOR_PAGE): $(EDITOR_PAGE_SRC)
	cd $(EDITOR_PATH) && { [ -d node_modules ] || npm install; } && npm run build

$(LAUNCHER_OUT): $(LAUNCHER_OBJ) $(LAUNCHER_ICON_OBJ)
	@mkdir -p $(dir $(LAUNCHER_OUT))
	$(CC) $(LAUNCHER_OBJ) $(LAUNCHER_ICON_OBJ) -o $(LAUNCHER_OUT) -m32 $(LAUNCHER_LDLIBS)

.PHONY: test
test: $(TEST_OUT)
	./$(TEST_OUT)
	sh tests/version_stamp.sh

# the tests build from the sources in one go, so they're rebuilt when any header changes too
TEST_HEADERS = $(wildcard src/*.h src/*/*.h src/*/*/*.h tests/*.h)

$(TEST_OUT): $(TEST_C_SRC) $(TEST_OBJ) $(TEST_HEADERS)
	@mkdir -p $(dir $(TEST_OUT))
	$(CC) $(INCLUDE) $(TEST_C_SRC) $(TEST_OBJ) -o $(TEST_OUT) $(TEST_CFLAGS) $(TEST_LDLIBS)
