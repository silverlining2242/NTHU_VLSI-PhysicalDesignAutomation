#pragma once
#include "../data/Data.hpp"
#include "../BStarTree/BStarTree.hpp"
#include <vector>
#include <stack>
#include <random>
#include <memory>

class FP
{
    using Node = ::Node<int>;
    Data *data;                                 // use pointer to get all input data
    std::vector<Node *> nodes;                  // include block + symgroups
    std::vector<std::vector<Node *>> sym_nodes; // the order is the same as data->symGroups!! so can use
    std::vector<int> arr_self;                  // store each sym_nodes has how many number of self sym block
    BStarTree<int> tree;
    void preAllocateNodes();

public:
    std::vector<Node *> init_preorder, init_inorder;

    // tree
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> traverseGetArrays(Node *root); // compiler see return value first than FP
    void getPreorder(Node *node, std::vector<Node *> &out);
    void getInorder(Node *node, std::vector<Node *> &out);
    // Deal with block inside each symGroup
    void reshapeSymGroups();
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> getInitArrays_sym(int idx);

    // Deal with all nodes
    void getInitArrays();
    // void finalPlace();
    void perturbPreorder(std::vector<Node *> &preorder, const std::vector<Node *> &inorder, int optType, std::mt19937 &rng);
    void floorplanning();
    void finalPlace();

    FP(Data *data) : data(data)
    {
        preAllocateNodes();
    }
    ~FP()
    {
        for (auto &node : nodes)
            delete node;
        for (auto &arr : sym_nodes)
        {
            for (auto &node : arr)
                delete node;
        }
    }
    //
    void printcheck_NodeArray(std::vector<Node *> &arr);
};
