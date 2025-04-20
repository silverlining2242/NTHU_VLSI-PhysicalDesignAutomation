#pragma once
#include "../data/Data.hpp"
#include "../db/Node.hpp"
#include <vector>
#include <stack>

class Node;
class Solver
{
    Data *data; // use pointer to get all input data
    std::vector<int> E_class;

public:
    Solver(Data *data) : data(data) {}

    // expression stores id of data->blocks array
    std::vector<int> getInitialExpression();
    void setPosition(const std::shared_ptr<Node> &node, size_t choice_id, int x, int y);
    /*get cost */
    std::shared_ptr<Node> buildTreePostfix(std::vector<int> &expression); // also get areaChoice of each node
    int getChoiceIdex(const std::shared_ptr<Node> &root);
    long long getWirelength();
    std::pair<bool, double> getCost(std::vector<int> &expression, double alpha, double beta, int mode);

    /*perturb */
    int getRandomIndex(int size, unsigned int seed);
    std::vector<int> perturbOpt(std::vector<int> expression, int type);
    void perturb(std::vector<int> expression);
    bool isPolish_Ballot(std::vector<int> &expression);
    //

    //
    // k: constant -> N = kn, P: initial T
    // void Simulated_Annealing(std::vector<int> &expression, double T_init, double T_end, int k, double ratio_Temp, double ratio_fail);
    bool Simulated_Annealing(bool prev, double P, double epsilon, double r, int k, double alpha, double beta, int timeLimit);

    /*print*/
    void printcheck_all(int type, std::vector<int> *arr);
    bool printcheck_BlkOverlap();
};

enum Type // can convert to int automatically
{
    H_CUT = -2,
    V_CUT = -1,
    BLOCK = 0
};