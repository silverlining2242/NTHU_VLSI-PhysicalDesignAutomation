#include "Set.hpp"
#include <vector>

Set::Set(Input *input, int setNo) : input(input), setNo(setNo)
{
    totalArea = setArea = numCells= 0;
} // get the input data

