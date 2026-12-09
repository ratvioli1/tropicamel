.PHONY: build oz64 clean

OZ64_CXX ?= riscv64-linux-gnu-g++

build:
	cmake -S . -B build
	cmake --build build

oz64:
	cmake -S . -B build/oz64 -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=riscv64 \
		-DCMAKE_CXX_COMPILER="$(OZ64_CXX)" -DCMAKE_EXE_LINKER_FLAGS=-static \
		-DCMAKE_BUILD_TYPE=Release
	cmake --build build/oz64

clean:
	rm -rf build
