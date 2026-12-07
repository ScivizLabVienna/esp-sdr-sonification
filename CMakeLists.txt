cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sdr_sonification)
target_sources(app PRIVATE src/main.c src/spectrum.c src/capture.c)
