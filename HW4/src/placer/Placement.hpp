#pragma once
#include "../data/Data.hpp"
#include "../BStarTree/BStarTree.hpp"
#include <vector>
#include <stack>
#include <random>
#include <memory>
#include <cmath>
#include <climits>

class FP
{
    using Node = ::Node<int>;
    Data *data;                                 // use pointer to get all input data
    std::vector<Node *> nodes;                  // include block + symgroups
    std::vector<std::vector<Node *>> sym_nodes; // the order is the same as data->symGroups!! so can use
    std::vector<int> arr_self;                  // store each sym_nodes has how many number of self sym block
    BStarTree<int> treeNode;                    // node
    BStarTree<int> treeSym;                     // block within sym
    void preAllocateNodes();                    // **critical for optimize
    std::unordered_map<Node *, int> idxPreMap;  // key: Nodes* , value: idx of currArrs.first(preorder)
    std::unordered_map<Node *, int> idxInMap;
 

public:
    bool symPenalty = false;
    // int seed = 0;
    /* regular tree operation */
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> traverseGetArrays(Node *root); // compiler see return value first than FP
    void getPreorder(Node *node, std::vector<Node *> &out);
    void getInorder(Node *node, std::vector<Node *> &out);

    /* sym_nodes*/
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> getInitArrays_sym(int idx);
    std::pair<int, int> perturb_sym(int idx, std::vector<Node *> &preorder, std::vector<Node *> &ineorder, int type, int mode, int id_1, int id_2, std::unordered_map<Node *, int> &idxPreMap_sym, std::unordered_map<Node *, int> &idxInMap_sym);
    int getCost_sym(std::pair<std::vector<Node *>, std::vector<Node *>> &arrs, const int &minArea);
    void simulatedAnnealing_sym(int idx, std::pair<std::vector<Node *>, std::vector<Node *>> &arrs, std::pair<std::vector<Node *>, std::vector<Node *>> &bestArrs, int &bestCost, std::unordered_map<Node *, int> &idxPreMap_sym, std::unordered_map<Node *, int> &idxInMap_sym, const int &minArea, double T_init, double epsilon, double r, int k, double maxRejectRatio, int time_oneSA);
    void placement_sym(int timeLimit, int time_oneSA, int iter_sym);
    void finalSetPosition_sym(int idx, std::pair<std::vector<Node *>, std::vector<Node *>> &arrs);

    /* nodes */
    // the global variable for nodes operate
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> bestArrs;
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> currArrs;
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> getInitArrays();
    std::pair<int, int> perturb(int type, int mode, int id_1, int id_2);
    void simulatedAnnealing(int &bestCost, double T_init, double epsilon, double r, int k, double maxRejectRatio, int time_oneSA);
    int getCost(std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &arrs);
    void placement(int timeLimit, int time_oneSA);
    void finalSetPosition();
    // update arrs WH
    void updateArrsWH(std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &arrs);

    /* run_all */
    void placement_all(int seed, int symTime, int symTimeOneSA, int time, int timeOneSA, int iter_sym);

    /* constructer and destructor*/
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
    /* printcheck */
    void printcheck_NodeArray(const std::vector<Node *> &arr);
    void printcheck_PreInArrs(const std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &arrs);
    void printcheck_NodesAll();
    void printcheck_oneBlockNode(const Node *node, const Block *block);
};
