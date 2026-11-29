# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

.DEFAULT_GOAL := all

ifeq ($(origin CXX),default)
  CXX := clang++
endif

BUILD_DIR ?= build
PREFIX ?= /usr/local
CXXFLAGS ?= -O2
SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,$(BUILD_DIR)/static/%.o,$(SOURCES))
SHARED_OBJECTS := $(patsubst src/%.cpp,$(BUILD_DIR)/shared/%.o,$(SOURCES))
COMPILE_FLAGS := -Iinclude -std=c++14 -Wall -Wextra -Wpedantic
TEST_RUNNER ?=

ifeq ($(OS),Windows_NT)
  SHELL := sh
  ifeq ($(origin AR),default)
    AR := llvm-ar
  endif
  STATIC := staticJCL.lib
  SHARED := JCL.dll
  IMPORT := JCL.lib
  EXE := .exe
  COMPILE_FLAGS += --target=$(or $(TARGET),x86_64-pc-windows-msvc) -D_WIN32_WINNT=0x0A00 -fms-runtime-lib=dll
  SHARED_FLAGS := -Xlinker /implib:$(BUILD_DIR)/$(IMPORT)
  TEST_LINK := $(BUILD_DIR)/$(IMPORT)
  TEST_FLAGS := -DJCL_USE_SHARED
else
  STATIC := libJCL.a
  COMPILE_FLAGS += -fPIC -fvisibility=hidden
  TEST_LINK = $(BUILD_DIR)/$(SHARED) $(TEST_RPATH)
  ifeq ($(shell uname -s),Darwin)
    SHARED := libJCL.dylib
    SHARED_FLAGS := -dynamiclib -Wl,-install_name,@rpath/$(SHARED)
    TEST_RPATH := -Wl,-rpath,@loader_path
    export MACOSX_DEPLOYMENT_TARGET ?= 14.0
  else
    SHARED := libJCL.so
    SHARED_FLAGS := -shared -Wl,-soname,$(SHARED) -Wl,-z,defs
    TEST_RPATH := -Wl,-rpath,'$$ORIGIN'
  endif
endif

.PHONY: all check test install docs clean

all: $(BUILD_DIR)/$(STATIC) $(BUILD_DIR)/$(SHARED) $(addprefix $(BUILD_DIR)/,$(IMPORT))

$(BUILD_DIR)/static/%.o: src/%.cpp
	mkdir -p "$(@D)"
	$(CXX) $(CPPFLAGS) $(COMPILE_FLAGS) $(CXXFLAGS) -MMD -MP -c "$<" -o "$@"

$(BUILD_DIR)/shared/%.o: src/%.cpp
	mkdir -p "$(@D)"
	$(CXX) $(CPPFLAGS) $(COMPILE_FLAGS) $(CXXFLAGS) -DJCL_BUILD_SHARED -MMD -MP -c "$<" -o "$@"

$(BUILD_DIR)/$(STATIC): $(OBJECTS)
	$(AR) rcs "$@" $(OBJECTS)

ifneq ($(IMPORT),)
$(BUILD_DIR)/$(SHARED) $(BUILD_DIR)/$(IMPORT) &: $(SHARED_OBJECTS)
	$(CXX) $(COMPILE_FLAGS) $(CXXFLAGS) $(LDFLAGS) -shared $(SHARED_FLAGS) -o "$(BUILD_DIR)/$(SHARED)" $(SHARED_OBJECTS) $(LDLIBS)
else
$(BUILD_DIR)/$(SHARED): $(SHARED_OBJECTS)
	$(CXX) $(COMPILE_FLAGS) $(CXXFLAGS) $(LDFLAGS) $(SHARED_FLAGS) -o "$@" $(SHARED_OBJECTS) $(LDLIBS)
endif

$(BUILD_DIR)/test-static$(EXE): tests/lang.cpp $(BUILD_DIR)/$(STATIC)
	$(CXX) $(CPPFLAGS) $(COMPILE_FLAGS) $(CXXFLAGS) $(LDFLAGS) -MMD -MP "$<" "$(BUILD_DIR)/$(STATIC)" $(LDLIBS) -o "$@"

$(BUILD_DIR)/test-shared$(EXE): tests/lang.cpp $(BUILD_DIR)/$(SHARED) $(addprefix $(BUILD_DIR)/,$(IMPORT))
	$(CXX) $(CPPFLAGS) $(COMPILE_FLAGS) $(CXXFLAGS) $(LDFLAGS) $(TEST_FLAGS) -MMD -MP "$<" $(TEST_LINK) $(LDLIBS) -o "$@"

check test: $(BUILD_DIR)/test-static$(EXE) $(BUILD_DIR)/test-shared$(EXE)
	$(TEST_RUNNER) "$(BUILD_DIR)/test-static$(EXE)"
	$(TEST_RUNNER) "$(BUILD_DIR)/test-shared$(EXE)"

install: all
	install -d "$(DESTDIR)$(PREFIX)/include" "$(DESTDIR)$(PREFIX)/lib" "$(DESTDIR)$(PREFIX)/share/JCL"
	cp -R include/jcl "$(DESTDIR)$(PREFIX)/include/"
	install -m 644 "$(BUILD_DIR)/$(STATIC)" "$(DESTDIR)$(PREFIX)/lib/"
ifneq ($(IMPORT),)
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -m 755 "$(BUILD_DIR)/$(SHARED)" "$(DESTDIR)$(PREFIX)/bin/"
	install -m 644 "$(BUILD_DIR)/$(IMPORT)" "$(DESTDIR)$(PREFIX)/lib/"
else
	install -m 755 "$(BUILD_DIR)/$(SHARED)" "$(DESTDIR)$(PREFIX)/lib/"
endif
	install -m 644 README.md VERSION "$(DESTDIR)$(PREFIX)/share/JCL/"
	cp -R LICENSES "$(DESTDIR)$(PREFIX)/share/JCL/"

docs:
	mkdir -p build/docs
	JCL_DOC_VERSION="$$(cat VERSION)" doxygen Doxyfile

clean:
	$(RM) -- $(OBJECTS) $(SHARED_OBJECTS) $(OBJECTS:.o=.d) $(SHARED_OBJECTS:.o=.d) \
		"$(BUILD_DIR)/$(STATIC)" "$(BUILD_DIR)/$(SHARED)" $(addprefix $(BUILD_DIR)/,$(IMPORT)) \
		"$(BUILD_DIR)/test-static$(EXE)" "$(BUILD_DIR)/test-shared$(EXE)" \
		"$(BUILD_DIR)/test-static.d" "$(BUILD_DIR)/test-shared.d"

-include $(OBJECTS:.o=.d) $(SHARED_OBJECTS:.o=.d) $(BUILD_DIR)/test-static.d $(BUILD_DIR)/test-shared.d
