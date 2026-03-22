#pragma once
#include "../data/Data.hpp"
#include "../db/Node.hpp"
#include "../db/Block.hpp"
#include "../db/Net.hpp"
#include "../timer.hpp"
#include <utility>
#include <vector>
#include <random>

class Solver
{
    Input *input;
    Timer &timer;

    std::vector<Node::ptr> blockNodes, cutNodes;
    int outline;

    std::vector<int> getInitialExpression() const;
    // mine:
    int getRandomIndex(int size, std::mt19937 &rng, int mode);
    double getRandomNum(std::mt19937 &rng);
    bool isPolish_Ballot(std::vector<int> &expression);
    std::vector<int> perturb_mine(std::vector<int> expression, int type);

    //
    bool isCut(int id) const; // for expression
    bool isSkewed(const std::vector<int> &expression, size_t idx) const;
    bool isBallot(const std::vector<int> &expression, size_t idx) const;
    std::vector<int> perturb(std::vector<int> expression, int type) const;
    //
    Node *buildTreePostfix(const std::vector<int> &expression);
    void setPosition(Node *node, size_t choice, int x, int y);
    std::pair<bool, int> getCost(const std::vector<int> &expression, bool withWirelength);
    int getWirelength(const std::vector<int> &expression);
    std::pair<std::vector<int>, int> simulatedAnnealing(std::vector<int> expression, bool withWirelength, double T_init, double epsilon, double r, int k, double maxRejectRatio);

public:
    Solver(Input *input, Timer &timer); //* create node for tree in advance
    void floorPlanning(int timeforWL);
};

enum Type
{
    H_CUT = -2,
    V_CUT = -1,
    BLOCK = 0
};