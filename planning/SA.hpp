// #pragma once
// #include "../data/Data.hpp"
// #include "../BStarTree/BStarTree.hpp"
// #include "Floorplan.hpp"
// #include <vector>
// #include <stack>
// #include <random>
// #include <memory>

// class SA
// {
//     using Node = ::Node<int>;
//     BStarTree<int> tree;
//     FP *fp;

//     std::vector<int> getInitialExpression() const;
//     // mine:
//     // int getRandomIndex(int size, std::mt19937 &rng, int mode);
//     // double getRandomNum(std::mt19937 &rng);
//     //
//     Node *buildTreePostfix(const std::vector<int> &expression);
//     // void setPosition(Node *node, size_t choice, int x, int y); // call the tree
//     std::pair<bool, int> getCost(const std::vector<int> &expression, bool withWirelength);
//     std::pair<std::vector<int>, int> simulatedAnnealing(std::vector<int> expression, bool withWirelength, double T_init, double epsilon, double r, int k, double maxRejectRatio);

// public:
//     SA(FP *fp); //* create node for tree in advance
//     void run_SA(int timeforWL);
// };