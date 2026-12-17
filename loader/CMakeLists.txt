cmake_minimum_required(VERSION 3.28)

project(nos_loader VERSION 0.0.1 LANGUAGES C CXX)

find_package(nos-base REQUIRED)

add_subdirectory(src/)
