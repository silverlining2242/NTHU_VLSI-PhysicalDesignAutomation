#pragma once
#include "../data/Data.hpp"
#include "../BStarTree/BStarTree.hpp"
#include <vector>
#include <stack>
#include <random>
#include <memory>
#include <cmath>

class FP
{
    using Node = ::Node<int>;
    Data *data;                                 // use pointer to get all input data
    std::vector<Node *> nodes;                  // include block + symgroups
    std::vector<std::vector<Node *>> sym_nodes; // the order is the same as data->symGroups!! so can use
    std::vector<int> arr_self;                  // store each sym_nodes has how many number of self sym block
    BStarTree<int> treeNode;                    // node
    BStarTree<int> treeSym;                     // block within sym
    void preAllocateNodes();
    std::unordered_map<Node *, int> idxPreMap;  // key: Nodes* , value: idx of currArrs.first(preorder)
    std::unordered_map<Node *, int> idxInMap;

public:
    std::vector<Node *> init_preorder, init_inorder;
    int initCost = INT_MAX;
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> bestArrs;
    int bestCost = INT_MAX;
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> currArrs;
    //

    // tree
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> traverseGetArrays(Node *root); // compiler see return value first than FP
    void getPreorder(Node *node, std::vector<Node *> &out);
    void getInorder(Node *node, std::vector<Node *> &out);
    // Deal with block inside each symGroup
    void reshapeSymGroups();
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> getInitArrays_sym(int idx);

    // Deal with all nodes
    void getInitArrays();
    // void buildInitTree();
    std::pair<int, int> perturb(int type, int mode, int id_1, int id_2);
    
    void finalPlace();

    // SA
    int getCost();
    void simulatedAnnealing(double T_init, double epsilon, double r, int k, double maxRejectRatio);
    void floorplanning(int timeLimit);

    //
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
    void printcheck_NodesAll();
};

