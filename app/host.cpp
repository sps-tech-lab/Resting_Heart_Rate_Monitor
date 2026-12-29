//
// Created by :: SPS :: on 27.12.2026
//
#include "bsp.hpp"

int main(int argc, char **argv) {
    bsp::Fixture fixture;
    logger::Stats stats;
    return argc == 2 && logger::record(argv[1], fixture, stats) == logger::Result::complete ? 0 : 1;
}
