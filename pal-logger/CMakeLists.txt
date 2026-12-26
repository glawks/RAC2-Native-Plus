# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 glawks
cmake_minimum_required(VERSION 3.21)
project(native_plus_pal_logger LANGUAGES C CXX)
find_package(OpenRACMod 1.42 REQUIRED)
openrac_add_mod(native_plus_pal_logger MANIFEST openrac-mod.json SOURCES src/logger.cpp)
