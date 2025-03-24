#include "Cell.hpp"
Cell::Cell() = default;
Cell::Cell(const std::string &name, int sizeA, int sizeB) : name(name), sizeA(sizeA), sizeB(sizeB) {}