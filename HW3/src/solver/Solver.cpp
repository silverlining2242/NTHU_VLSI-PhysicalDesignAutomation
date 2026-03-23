#include "Solver.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stack>
#include <limits>
#include <cassert>
#include <memory>
#include <random>

// Mine:

int Solver::getRandomIndex(int size, std::mt19937 &rng, int mode)
{
    assert(size > 0 && "getRandomIndex: size must be > 0 to generate [0, size-1]"); // if size > 0 is false

    if (mode == 1)
    {
        if (size == 3)
        {
            std::discrete_distribution<int> dist({0.9, 0.05, 0.05});
            return dist(rng);
        }
        else if (size == 4)
        {
            std::discrete_distribution<int> dist({0.4, 0.1, 0.1, 0.4});
            return dist(rng);
        }
    }
    std::uniform_int_distribution<> dist(0, size - 1); // included both end [0, size - 1]
    return dist(rng);
}
double Solver::getRandomNum(std::mt19937 &rng)
{
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    double val;
    do
    {
        val = dist(rng);
    } while (val <= 0.0 || val >= 1.0); // exclude 0 and 1
    return val;
}

bool Solver::isPolish_Ballot(std::vector<int> &expression)
{
    // std::cerr << "checking isPolish_Ballot on swapped expression...\n";
    int cnt_num = 0, cnt_opt = 0;
    bool isPolish = true;
    bool isBallot = true;
    assert(!expression.empty() && "isPolish_Ballot failed");
    for (size_t i = 0; i < expression.size() - 1; ++i)
    {
        // check Polish(no consecutive opt)
        if (expression[i] < 0) // H and V separate
        {
            cnt_opt++;
            if (expression[i] == expression[i + 1])
            {
                isPolish = false;
                break;
            }
        }
        else
            cnt_num++;
        // check Ballot
        if (cnt_num <= cnt_opt)
        {
            isBallot = false;
            break;
        }
    }
    if (expression[expression.size() - 1] < 0) // last element
        cnt_opt++;
    else
        cnt_num++;
    if (cnt_num <= cnt_opt) //**must <=!!!
    {
        isBallot = false;
    }
    return (isPolish && isBallot);
}
std::vector<int> Solver::perturb_mine(std::vector<int> expression, int type)
{
    int len = expression.size();
    std::vector<int> opt_ids;
    std::vector<int> num_ids;
    for (size_t i = 0; i < expression.size(); ++i) // Time: O(n), where n <=300
    {
        if (expression[i] < 0)
            opt_ids.push_back(i);
        else
            num_ids.push_back(i);
    }
    //
    if (type == 0) // M4: random Num swap
    {
        int rnd = 0;
        int rnd_2 = 0;
        while (rnd == rnd_2)
        {
            rnd = rand() % (num_ids.size() - 1);
            rnd_2 = rand() % (num_ids.size() - 1);
        }
        int id_1 = num_ids[rnd];
        int id_2 = num_ids[rnd_2];
        std::swap(expression[id_1], expression[id_2]);
    }
    if (type == 0) // M1: adjacent Num(Operand) swap
    {
        int rnd = rand() % (num_ids.size() - 1);
        int id_1 = num_ids[rnd];
        int id_2 = num_ids[rnd + 1];
        std::swap(expression[id_1], expression[id_2]);
    }
    if (type == 1) // M2: Complment a subchain
    {
        int rnd = rand() % opt_ids.size();
        int e = opt_ids[rnd];
        int s = e, t = e;
        while (s - 1 >= 0 && expression[s - 1] < 0)
            --s;
        while (t + 1 < len && expression[t + 1] < 0)
            ++t;
        for (int i = s; i <= t; ++i)
            expression[i] = (expression[i] == Type::V_CUT) ? Type::H_CUT : Type::V_CUT;
    }
    if (type == 2) // M3: Operand Operator swap
    {
        while (true)
        {
            if (opt_ids.empty())
            {
                std::cerr << "opt_ids is empty, breaking loop\n";
                break;
            }
            int id_3 = rand() % (opt_ids.size());

            int e_idx = opt_ids[id_3];

            bool swapped = false;
            if (e_idx + 1 < len && expression[e_idx + 1] >= 0)
            {
                std::swap(expression[e_idx], expression[e_idx + 1]);

                if (isPolish_Ballot(expression))
                {
                    swapped = true;
                    break;
                }
                else
                {
                    std::swap(expression[e_idx], expression[e_idx + 1]); // revert
                }
            }
            else if (swapped == false && e_idx - 1 >= 0 && expression[e_idx - 1] >= 0)
            {
                std::swap(expression[e_idx], expression[e_idx - 1]);
                if (isPolish_Ballot(expression))
                {
                    swapped = true;
                    break;
                }
                else
                {
                    std::swap(expression[e_idx], expression[e_idx - 1]); // revert
                }
            }
            if (!swapped)
            {
                opt_ids.erase(opt_ids.begin() + id_3);
            }
        }
    }
    return expression;
}

// Makeup:
std::vector<int> Solver::getInitialExpression() const
{
    for (auto &block : input->blocks)
    {
        if (block->width < block->height)
            block->update(block->height, block->width, 0, 0);
    }
    std::sort(input->blocks.begin(), input->blocks.end(), [](const Block *a, const Block *b)
              { return a->currWidth() > b->currWidth(); });
    // **use blocks array index for expression, so not changing the order of the input->blocks after sort

    std::vector<std::vector<int>> grid;
    grid.emplace_back();
    int rowWidth = 0;
    for (size_t i = 0; i < input->blocks.size(); ++i)
    {
        if (rowWidth > outline)
        {
            grid.emplace_back();
            rowWidth = 0;
        }
        grid.back().emplace_back(i);
        rowWidth += input->blocks[i]->currWidth();
    }

    std::vector<int> expression;
    expression.reserve(input->blocks.size() * 2 - 1);
    for (size_t r = 0; r < grid.size(); ++r)
    {
        for (size_t c = 0; c < grid[r].size(); ++c)
        {
            expression.emplace_back(grid[r][c]);
            if (c >= 1)
                expression.emplace_back(Node::VERTICAL_CUT);
        }
        if (r >= 1)
            expression.emplace_back(Node::HORIZONTAL_CUT);
    }
    return expression;
}

bool Solver::isCut(int id) const
{
    return id < Node::HARDBLOCK;
}

bool Solver::isSkewed(const std::vector<int> &expression, size_t idx) const
{
    if (isCut(expression[idx]))
    {
        if (idx + 2 < expression.size() && expression[idx] == expression[idx + 2])
            return false;
    }
    else if (isCut(expression[idx + 1]))
    {
        if (idx > 0 && expression[idx - 1] == expression[idx + 1])
            return false;
    }
    return true;
}

bool Solver::isBallot(const std::vector<int> &expression, size_t idx) const
{
    if (isCut(expression[idx + 1]))
    {
        size_t cutCnt = 1;
        for (size_t i = 0; i < idx + 1; ++i)
            if (isCut(expression[i]))
                ++cutCnt;
        if (2 * cutCnt >= idx + 1)
            return false;
    }
    return true;
}

std::vector<int> Solver::perturb(std::vector<int> expression, int type) const
{
    if (type == 0)
    {
        std::vector<size_t> indices;
        for (size_t i = 0; i < expression.size(); ++i)
            if (!isCut(expression[i]))
                indices.emplace_back(i);

        size_t r1 = rand() % indices.size();
        size_t r2 = rand() % indices.size();
        while (r1 == r2)
            r2 = rand() % indices.size();
        std::swap(expression[indices[r1]], expression[indices[r2]]);
    }
    else if (type == 1)
    {
        std::vector<size_t> indices;
        for (size_t i = 1; i < expression.size(); ++i)
            if (!isCut(expression[i - 1]) && isCut(expression[i]))
                indices.emplace_back(i);

        size_t r = rand() % indices.size();
        for (size_t i = indices[r]; i < expression.size(); ++i)
        {
            if (!isCut(expression[i]))
                break;
            expression[i] = (expression[i] == Node::HORIZONTAL_CUT) ? Node::VERTICAL_CUT : Node::HORIZONTAL_CUT;
        }
    }
    else if (type == 2)
    {
        std::vector<size_t> indices;
        for (size_t i = 0; i + 1 < expression.size(); ++i)
            if ((!isCut(expression[i]) && isCut(expression[i + 1])) ||
                (isCut(expression[i]) && !isCut(expression[i + 1])))
                indices.emplace_back(i);

        while (!indices.empty())
        {
            size_t r = rand() % indices.size();
            if (isSkewed(expression, indices[r]) && isBallot(expression, indices[r]))
            {
                std::swap(expression[indices[r]], expression[indices[r] + 1]);
                break;
            }
            else
            {
                std::swap(indices[r], indices.back());
                indices.pop_back();
            }
        }
    }
    return expression;
}

Node *Solver::buildTreePostfix(const std::vector<int> &expression)
{
    size_t cutIdx = 0;
    std::stack<Node *> nodeStack;
    for (int id : expression)
    {
        if (!isCut(id))
        {
            nodeStack.emplace(blockNodes[id].get());
        }
        else
        {
            Node::ptr &cutNode = cutNodes[cutIdx++];
            cutNode->type = id;
            cutNode->rchild = nodeStack.top();
            nodeStack.pop();
            cutNode->lchild = nodeStack.top();
            nodeStack.pop();
            cutNode->updateChoice();
            nodeStack.emplace(cutNode.get());
        }
    }
    return nodeStack.top();
}

void Solver::setPosition(Node *node, size_t choice_id, int x, int y)
{
    const Node::Choice &record = node->choices[choice_id];
    if (node->type == Node::HARDBLOCK)
    {
        node->block->update(record.width, record.height, x, y);
    }
    else
    {
        setPosition(node->lchild, record.leftChoice, x, y);
        if (node->type == Node::HORIZONTAL_CUT)
            y += node->lchild->choices[record.leftChoice].height;
        else
            x += node->lchild->choices[record.leftChoice].width;
        setPosition(node->rchild, record.rightChoice, x, y);
    }
}

std::pair<bool, int> Solver::getCost(const std::vector<int> &expression, bool withWirelength)
{
    Node *root = buildTreePostfix(expression);
    int minAreaCost = std::numeric_limits<int>::max();
    size_t choice_id = 0;
    for (size_t i = 0; i < root->choices.size(); ++i)
    {
        int areaCost = 0;
        Node::Choice &record = root->choices[i];
        if (record.width > outline && record.height > outline)
            areaCost = record.width * record.height - outline * outline;
        else if (record.width > outline)
            areaCost = (record.width - outline) * outline;
        else if (record.height > outline)
            areaCost = outline * (record.height - outline);

        if (minAreaCost > areaCost)
        {
            minAreaCost = areaCost;
            choice_id = i;
        }
    }

    int wirelength = 0;
    if (withWirelength)
    {
        setPosition(root, choice_id, 0, 0);
        for (const auto &net : input->nets)
            wirelength += net->wirelength();
    }
    return {minAreaCost == 0, minAreaCost * 10 + wirelength};
}

int Solver::getWirelength(const std::vector<int> &expression)
{
    Node *root = buildTreePostfix(expression);
    size_t choice_id = 0;
    for (size_t i = 0; i < root->choices.size(); ++i)
    {
        const Node::Choice &record = root->choices[i];
        if (record.width <= outline && record.height <= outline)
        {
            choice_id = i;
            break;
        }
    }

    setPosition(root, choice_id, 0, 0);
    int wirelength = 0;
    for (const auto &net : input->nets)
        wirelength += net->wirelength();
    return wirelength;
}

// refer to the pseudo-code of the class lecture
std::pair<std::vector<int>, int> Solver::simulatedAnnealing(std::vector<int> expression, bool withWirelength, double T_init, double epsilon, double r, int k, double maxRejectRatio)
{
    int cost = getCost(expression, withWirelength).second;
    std::vector<int> bestExpression = expression;
    int bestCost = cost;
    if (bestCost == 0)
        return {bestExpression, bestCost};

    double T = T_init;
    int MT = 0, uphill = 0, reject = 0;
    int N = k * input->blocks.size();
    do
    {
        MT = uphill = reject = 0;
        do
        {
            if (timer.overTime())
                return {bestExpression, bestCost};

            int type = (withWirelength) ? 0 : rand() % 3;
            std::vector<int> newExpression = perturb(expression, type);

            ++MT;
            auto [inOutline, newCost] = getCost(newExpression, withWirelength);
            if (withWirelength && !inOutline)
            {
                ++reject;
                continue;
            }

            int deltaCost = newCost - cost;
            if (deltaCost < 0 || static_cast<double>(rand()) / RAND_MAX < exp(-deltaCost / T))
            {
                if (deltaCost > 0)
                    ++uphill;

                expression = newExpression;
                cost = newCost;
                if (cost < bestCost)
                {
                    bestExpression = expression;
                    bestCost = cost;
                    if (bestCost == 0)
                        return {bestExpression, bestCost};
                }
            }
            else
            {
                ++reject;
            }
        } while (uphill <= N && MT <= 2 * N);
        T *= r;
    } while (static_cast<double>(reject) / MT <= maxRejectRatio && T >= epsilon);
    return {bestExpression, bestCost};
}

Solver::Solver(Input *input, Timer &timer) : input(input), timer(timer)
{
    int totalArea = 0;
    // * critical opt: create the node in advance and renew instead of new each in buildtree
    for (size_t i = 0; i < input->blocks.size(); ++i)
    {
        const auto &block = input->blocks[i];
        blockNodes.emplace_back(new Node(Node::HARDBLOCK, block));
        totalArea += block->width * block->height;
    }
    for (size_t i = 1; i < input->blocks.size(); ++i)
        cutNodes.emplace_back(new Node(Node::HORIZONTAL_CUT));

    // outline = input->len_area;
    outline = sqrt(totalArea * (1 + input->deadRatio));
}

void Solver::floorPlanning(int timeforWL)
{
    // can set the random seed for different testcases
    int seed = 5487;
    srand(seed);

    std::vector<int> expression = getInitialExpression();
    int cost = getCost(expression, false).second;
    std::cout << "---------- SA FOR AREA ----------\n";
    int iter = 0;
    while (cost != 0 && !timer.overTime())
    {
        std::tie(expression, cost) = simulatedAnnealing(expression, false, 1000, 0.1, 0.9, 10, 1);
        printf("Iteration %2d - area cost: %d\n", ++iter, cost);
    }

    if (cost != 0)
    {
        std::cout << "No feasible solution is found!\n";
        return;
    }
    else
    {
        int wirelength = getWirelength(expression);
        std::cout << "A feasible solution is found!\n"
                  << "Wirelength: " << wirelength << "\n"
                  << "\n";

        std::cout << "------- SA FOR WIRELENGTH -------\n";
        double start_time = clock(); // timer: all
        int cnt_WL = 0;
        (void)cnt_WL;
        while (true)
        {
            // std::cout << "Iteration " << cnt_WL << " to minimize WL\n";
            cnt_WL++;
            std::tie(expression, cost) = simulatedAnnealing(expression, true, 1000, 1, 0.95, 5, 1);
            double curTime = (clock() - start_time) / (long double)CLOCKS_PER_SEC;
            if (curTime > timeforWL)
            {
                std::cout << "time up for WL !!\n";
                break;
            }
        }
        // get final WL
        wirelength = getWirelength(expression);
        std::cout << "A minimum wirelength solution is found!\n"
                  << "Wirelength: " << wirelength << "\n"
                  << "\n";

        // updat WL
        input->WL_final = wirelength;
    }
}
