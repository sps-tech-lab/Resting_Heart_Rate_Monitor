#include "logger.hpp"

int main(int argc, char **argv) { return argc == 2 && logger::record(argv[1]) ? 0 : 1; }
