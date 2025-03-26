#include "Cell.hpp"
Cell::Cell() = default;
Cell::Cell(const std::string &name, int sizeA, int sizeB) : name(name){
    sizes.resize(2);
    sizes[0] = sizeA;
    sizes[1] = sizeB;
}