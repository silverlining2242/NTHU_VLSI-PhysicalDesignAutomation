#pragma once
#include "../data/Data.hpp"
#include "../db/Node.hpp"
#include <vector>
#include <stack>
#include <random>

class Node;
class Solver
{
    Data *data; // use pointer to get all input data
    std::vector<int> E_class;

public:
    Solver(Data *data) : data(data) {}
    int total_time = 90;
    // expression stores id of data->blocks array
    std::vector<int> getInitialExpression();
    void setPosition(const std::shared_ptr<Node> &node, size_t choice_id, int x, int y);
    /*get cost */
    std::shared_ptr<Node> buildTreePostfix(std::vector<int> &expression); // also get areaChoice of each node
    int getChoiceIdex(const std::shared_ptr<Node> &root);
    long long getWirelength();
    std::pair<bool, double> getCost(std::vector<int> &expression, double alpha, double beta, int print, int mode);

    /*perturb */
    int getRandomIndex(int size, std::mt19937 &rng, int mode);
    double getRandomNum(std::mt19937 &rng);
    std::vector<int> perturbOpt(std::vector<int> expression, int type);
    void perturb(std::vector<int> expression);
    bool isPolish_Ballot(std::vector<int> &expression);
    //

    //
    void SA_Find(double P, double epsilon, double r, int k, double alpha, double beta, int timeLimit, double uphill_rate, int time_all);
    bool Simulated_Annealing(std::vector<int> &E_init, double P, double epsilon, double r, int k, double alpha, double beta, int timeLimit, int modeofCost, double uphill_rate);

    void Remedy(std::vector<int> &E_re);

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
