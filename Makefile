CMAKE ?= cmake
CTEST ?= ctest
BUILD_DIR ?= build
CMAKE_ARGS ?=

.PHONY: all configure build test benchmark clean

all: build

configure:
	$(CMAKE) -S . -B "$(BUILD_DIR)" $(CMAKE_ARGS)

build: configure
	+$(CMAKE) --build "$(BUILD_DIR)"

test: build
	cd "$(BUILD_DIR)" && $(CTEST) --output-on-failure

benchmark: build
	"$(abspath $(BUILD_DIR))/ae_benchmark"

clean:
	$(CMAKE) -E remove_directory "$(BUILD_DIR)"
