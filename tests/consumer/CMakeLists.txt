# SPDX-FileCopyrightText: 2026 James Baldwin
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20)
project(consumer LANGUAGES CXX)
find_package(microfplib CONFIG REQUIRED)
add_executable(consumer ../embedded.cpp)
target_link_libraries(consumer PRIVATE microfplib::microfplib)
