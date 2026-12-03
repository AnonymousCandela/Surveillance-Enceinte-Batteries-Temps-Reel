cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(gen1483_noeud_b_projet)
target_sources(app PRIVATE src/main.c)
