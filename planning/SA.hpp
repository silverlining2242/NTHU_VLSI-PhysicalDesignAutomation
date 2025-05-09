#pragma once
#include "../data/Data.hpp"
#include "../BStarTree/BStarTree.hpp"
#include "Floorplan.hpp"
#include <vector>
#include <stack>
#include <random>
#include <memory>

class SA
{
    using Node = ::Node<int>;
    BStarTree<int> tree;
    FP *fp;

    std::pair<bool, int> getCost(const std::vector<int> &expression, bool withWirelength);
    std::pair<std::vector<int>, int> simulatedAnnealing(std::vector<int> expression, bool withWirelength, double T_init, double epsilon, double r, int k, double maxRejectRatio);

public:
    SA(FP *fp); //* create node for tree in advance
    void run_SA(int timeforWL);
};