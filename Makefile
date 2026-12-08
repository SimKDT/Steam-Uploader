.PHONY: help linux windows test
.ONESHELL:

SHELL := /bin/bash

BUILD_DIR := build

help:
	@echo "Steam Uploader"
	@echo "Available targets:"
	@echo "  linux       Build Steam Uploader for Linux"
	@echo "  windows     Build Steam Uploader for Windows"
	@echo "  release     Create a new release with the specified VERSION"
	@echo "      VERSION=v<version>  The version of the release to create"
	@echo "  test        Run the test suite"

linux:
	cmake -S . -B $(BUILD_DIR) -G Ninja -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD_DIR)

windows:
	mkdir -p $(BUILD_DIR)/bin
	g++ -O2 $$(find ./src -name '*.cpp') \
		-o $(BUILD_DIR)/bin/SteamUploader.exe \
		-I. \
		-I./packages/steam/public \
		-I./packages/spdlog/include \
		-I./curl-prebuilt/include \
		-I./packages/json/single_include \
		-I./packages/cxxopts/include \
		-L./packages/steam/redistributable_bin/win64 -lsteam_api64 \
		-L./curl-prebuilt/lib -lcurl \
		-lws2_32 -lwldap32 -lwinmm -lcrypt32 \
		-Wl,-rpath,'$$ORIGIN' \
		-static-libgcc -static-libstdc++ \
		-pthread \
		-DPROJECT_NAME="\"SteamUploader\"" \
		-DPROJECT_DESCRIPTION="\"A CLI tool to update UGC on the Steam workshop\"" \
		-DPROJECT_VERSION="\"1.0.0\"" \
		-DPROJECT_VERSION_MAJOR=1 \
		-DPROJECT_VERSION_MINOR=0 \
		-DPROJECT_VERSION_PATCH=0

release:
	$(if $(strip $(VERSION)),,$(error VERSION is not set. Please provide a VERSION, e.g., make release VERSION=v1.0.0))
	echo "Creating release for version $(VERSION)"
	git tag -d $(VERSION)
	git push --delete origin $(VERSION)
	gh release delete $(VERSION) --yes
	git tag $(VERSION)
	git push origin $(VERSION)

test:
	uv run pytest