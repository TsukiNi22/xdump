#**************************************************************#
#Edition:
#**  23/12/2026 by Tsukini
#
#File Name:
#**  Makefile
#
#File Description:
#**  Shortcuts around CMake: build modes, tests, packages
#**************************************************************#

BUILD_DIR := build
JOBS ?= 2

all: optimized

debug:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

asan:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Asan
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

optimized:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Optimized
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

tests:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
	cmake --build $(BUILD_DIR) --parallel $(JOBS)
	ctest --test-dir $(BUILD_DIR) --output-on-failure --timeout 60

package: optimized
	cd $(BUILD_DIR) && cpack

clean:
	cmake --build $(BUILD_DIR) --target clean

fclean:
	rm -rf $(BUILD_DIR) xdump xdump-gui unit_tests

re: fclean all

.PHONY: all debug asan optimized tests package clean fclean re
