#include "Net.hpp"

Net::Net() = default;

Net::Net(const std::string &name, const int numCell, const int netWt) : name(name), numCell(numCell), netWt(netWt) {
    
};
