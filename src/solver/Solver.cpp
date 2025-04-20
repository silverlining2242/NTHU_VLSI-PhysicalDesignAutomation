#include "Solver.hpp"
#include "../db/Block.hpp"
#include "../db/Node.hpp"
#include "../timer.hpp"
#include <vector>
#include <algorithm>
#include <climits>
#include <random>
#include <chrono>
#include <cassert>
#include <memory>
// #define PRINT

// expression is the idx numbr for data->blocks
std::vector<int> Solver::getInitialExpression()
{
    // all wider switch to taller block, and sort by height
    for (auto &block : data->blocks)
    {
        if (block->w > block->h)
            block->rotateBlock();
    }
    std::sort(data->blocks.begin(), data->blocks.end(), [](Block *a, Block *b)
              { return a->h_curr > b->h_curr; });

    // use grid to place all blocks' relative position
    std::vector<std::vector<int>> grid;
    grid.emplace_back();
    int accuRowWidth = 0;
    for (size_t i = 0; i < data->blocks.size(); i++)
    {

        if (accuRowWidth + data->blocks[i]->w_curr > data->len_area)
        {
            // std::cout << accuRowWidth << ' ' << data->len_area << " len_area\n";
            grid.emplace_back();
            accuRowWidth = 0;
        }
        grid.back().emplace_back(i);
        accuRowWidth += data->blocks[i]->w_curr;
    }
    // create expression
    std::vector<int> expression;
    expression.reserve(data->blocks.size() * 2 - 1);

    for (size_t r = 0; r < grid.size(); r++)
    {
        for (size_t c = 0; c < grid[r].size(); c++)
        {
            expression.emplace_back(grid[r][c]);
            if (c >= 1)
                expression.emplace_back(Type::V_CUT); // -1: VERTICAL CUT
        }
        if (r >= 1)
            expression.emplace_back(Type::H_CUT); // -2: HOROZONTAL CUT
    }
#ifdef PRINT
    printcheck_all(1, &expression);
#endif

    return expression;
}

std::shared_ptr<Node> Solver::buildTreePostfix(std::vector<int> &expression)
{
    // std::stack<Node *> st;
    std::stack<std::shared_ptr<Node>> st;
    for (auto &id : expression)
    {
        if (id < 0) // H or V
        {
            // Node *opNode = new Node(id, nullptr);
            auto opNode = std::make_shared<Node>(id, nullptr); // std::shared_ptr<Node>
            opNode->right = st.top();
            st.pop();
            opNode->right->parent = opNode.get(); // set parent

            opNode->left = st.top();
            st.pop();
            opNode->left->parent = opNode.get(); // set parent

            opNode->updateNodeChoices(); //** get all possible choices of area
            // std::cout << opNode->areaChoices.size() << " check each node choices #\n";
            st.push(opNode);
        }
        else
        {
            // Node *blockNode = new Node(Type::BLOCK, data->blocks[id]);
            auto blockNode = std::make_shared<Node>(Type::BLOCK, data->blocks[id]);
            // new create will also have insert 2 blocks to areaChoices
            st.push(blockNode);
        }
    }

    return st.top(); // root of the tree = stack top
}

void Solver::setPosition(const std::shared_ptr<Node> &node, size_t choice_id, int x, int y) // change Node *node-> shared_ptr<Node> & node
{
    Node::Choice &choice = node->areaChoices[choice_id];
    //
    if (node->type == Type::BLOCK)
    {
        node->node_block->updateBlock(choice.w_Node, choice.h_Node, x, y);
        return;
    }
    //
    setPosition(node->left, choice.fromL_id, x, y);
    if (node->type == Type::V_CUT)
        x += node->left->areaChoices[choice.fromL_id].w_Node;
    else
        y += node->left->areaChoices[choice.fromL_id].h_Node;
    setPosition(node->right, choice.fromR_id, x, y);
}

/*perturb*/
int Solver::getRandomIndex(int size, unsigned int seed)
{
    // std::random_device rd; // non-deterministic seed
    // std::cout << "Seed: " << rd() << "\n";
    // std::default_random_engine rng(rd());
    //
    if (size <= 0)
        assert(false && "random is wrong\n");
    seed = std::random_device{}();
    std::cout << "seed: " << seed << "\n";
    std::mt19937 rng(seed);
    return rng() % size; // **Fix: if size=0 will error

    // std::default_random_engine rng(seed);
    // std::uniform_int_distribution<int> dist(0, size - 1);
    // return dist(rng);
}

std::vector<int> Solver::perturbOpt(std::vector<int> expression, int type)
{
    int len = expression.size();
    int seed = 0;

    std::vector<int> opt_ids;
    std::vector<int> num_ids;
    for (size_t i = 0; i < expression.size(); ++i)
    {
        if (expression[i] < 0)
            opt_ids.push_back(i);
        else
            num_ids.push_back(i);
    }
    if (type == 0)
    {                                            // M1: Num(Operand) swap
        int rnd = rand() % (num_ids.size() - 1); // getRandomIndex(num_ids.size() - 1, 0);
        int id_1 = num_ids[rnd];
        int id_2 = num_ids[rnd + 1];
        std::swap(expression[id_1], expression[id_2]);
    }
    if (type == 1) // M2: Complment a subchain // use one
    {
        int rnd = rand() % opt_ids.size(); // getRandomIndex(opt_ids.size(), 0); // in the list where it is H/V
        int e = opt_ids[rnd];              // end idx of exp 4 6 7  -> opt 1 2 3 HVHV
        int s = e, t = e;                  // s/ t idx of exp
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
                    // std::cout << "PASS the polish/Baloot\n";
                    break;
                }
                else
                {
                    // std::cout << "fail the polish/Baloot\n";
                    std::swap(expression[e_idx], expression[e_idx + 1]); // revert
                }

                // std::cout << "swap with e_idx +1 is done \n";
            }
            else if (swapped == false && e_idx - 1 >= 0 && expression[e_idx - 1] >= 0)
            {
                std::swap(expression[e_idx], expression[e_idx - 1]);
                if (isPolish_Ballot(expression))
                {
                    swapped = true;
                    // std::cout << "PASS the polish/Baloot-2\n";
                    break;
                }
                else
                {
                    // std::cout << "fail the polish/Baloot-2\n";
                    std::swap(expression[e_idx], expression[e_idx - 1]); // revert
                }
            }
            // if no num on H/V OR index is at the start and end
            // std::cout << "before the erase\n";
            if (!swapped)
            {
                opt_ids.erase(opt_ids.begin() + id_3);
            }
        }
        // std::cout << "jumpt of the while loop okay\n";
    }
    // printcheck_all(2, &expression);
    return expression;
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
                // std::cout << "violate Polish, is: " << expression[i] << ", " << expression[i + 1] << "\n";
                isPolish = false;
                break;
            }
        }
        else
            cnt_num++;

        // check Ballot
        if (cnt_num <= cnt_opt)
        {
            // std::cout << "violate Ballot, the i is: " << i << "\n";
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
        // std::cout << "violate Ballot, the i is: " << expression.size() - 1 << "\n";
        isBallot = false;
    }

    // std::cerr << "checking isPolish_Ballot is done\n";
    return (isPolish && isBallot);
}

/**/

int Solver::getChoiceIdex(const std::shared_ptr<Node> &root) // also get the minArea
{
    long long minArea = LLONG_MAX;
    int choice_id = -1;

    for (size_t i = 0; i < root->areaChoices.size(); ++i)
    {
        int w = (root->areaChoices[i].w_Node - data->len_area) ? root->areaChoices[i].w_Node : data->len_area;
        int h = (root->areaChoices[i].h_Node - data->len_area) ? root->areaChoices[i].h_Node : data->len_area;
        long long calc = w * h;
        // int w = root->areaChoices[i].w_Node - data->len_area;
        // int h = root->areaChoices[i].h_Node - data->len_area;
        // long long calc = w + h;
        if (calc < minArea)
        {
            minArea = calc;
            choice_id = int(i);
            // std::cout <<"update the choice_id: " << minArea << ' ' << choice_id <<"\n";
        }
    }
    // std::cout << "getChoiceIdex final minArea, choice_id: " << minArea << ' ' << choice_id << "\n";
    return choice_id;
}
std::pair<bool, double> Solver::getCost(std::vector<int> &expression, double alpha, double beta, int mode) // and update Data
{
    // Node *root = buildTreePostfix(expression); // also calc area choices vector
    std::shared_ptr<Node> root = buildTreePostfix(expression);
    int choice_id = getChoiceIdex(root);
    data->total_area = root->areaChoices[choice_id].h_Node * root->areaChoices[choice_id].w_Node;
    double minArea = double(data->total_area);

    setPosition(root, choice_id, 0, 0);
    double wireLength = double(getWirelength());
    data->total_wirelen = wireLength;

    bool AreaFit = false;
    if (root->areaChoices[choice_id].w_Node <= data->len_area && root->areaChoices[choice_id].h_Node <= data->len_area)
        AreaFit = true;
    if (mode == 1)
        std::cout << root->areaChoices[choice_id].w_Node << ' ' << root->areaChoices[choice_id].h_Node << "\n";
    // print check
    printcheck_BlkOverlap();
    return {AreaFit, minArea + wireLength};
    // return alpha * minArea + beta * wireLength;
}

bool Solver::Simulated_Annealing(bool prev, double P, double epsilon, double r, int k, double alpha, double beta, int timeLimit)
{
    // Initial
    std::vector<int> E = getInitialExpression(); // initial solution

    if (prev)
    {
        E.clear();
        E = this->E_class;
    }
    std::cout << "init expression :\n";
    printcheck_all(1, &E);
    if (!isPolish_Ballot(E))
        assert(false && "E is not valid\n");

    std::vector<int> IE = E;
    // double cost_E = getCost(E, alpha, beta).second;
    double cost_E = getCost(E, alpha, beta, 0).second;
    double cost_IE = cost_E;
    std::cout << "initial cost: " << cost_E << "\n";
    // record the best
    std::vector<int> Best = E;
    double cost_Best = cost_E;

    double avg_delta = 220000; // 1000; // 1e-3; // assume small initial avg delta (or precompute)
    double T = -avg_delta / std::log(P);
    std::cout << "T / P / ln P/ avg_delta is  " << T << ' ' << P << ' ' << std::log(P) << ' ' << avg_delta << "\n";

    int N = k * E.size(); // total iterations per temperature
    std::cout << " N is : " << N << "\n";

    // std::vector<int> NE;
    int MT, uphill, reject;
    int count = k;
    bool outOfTime = false;
    int m1 = 0, m2 = 0, m3 = 0;
    int m2_ok, m3_ok;

    Timer timer(timeLimit);
    do
    {
        MT = uphill = reject = 0;
        do
        {
            int type = rand() % 3;
            // std::cout << "perturb begin with type " << type << "\n";
            std::vector<int> NE = perturbOpt(E, type);
            if (type == 0)
                m1++;
            else if (type == 1)
                m2++;
            else if (type == 2)
                m3++;
            double cost_NE = getCost(NE, alpha, beta, 0).second; // calc area , WL and set position
            double deltaCost = cost_NE - cost_E;

            MT++;
            bool accept = false;

            if (deltaCost <= 0)
                accept = true;
            else if (((double)rand() / RAND_MAX) < 0.00000000001) // std::exp(-deltaCost / T)) // std::exp(-deltaCost / T)) // escape local minima
            {
                // std::cout << "bad ans but accept as random < exp " << (double)rand() / RAND_MAX << ' ' << std::exp(-deltaCost / T) << "\n";
                std::cout << "accept bas ans at T/ exp( )" << T << ' ' << std::exp(-deltaCost / T) << "\n";
                accept = true;
                uphill++;
            }

            if (accept) // record the best E and use NE for next round
            {
                // debug
                // if (prev)
                // {
                //     if (cost_NE >= cost_IE)
                //         assert(false && " this is error\n");
                // }
                if (type == 1)
                    m2_ok++;
                if (type == 2)
                    m3_ok++;
                //
                E = NE;
                cost_E = cost_NE;
                if (cost_E < cost_Best)
                {
                    std::cout << "cost are updated " << cost_E << ' ' << cost_Best << "\n";
                    printcheck_all(1, &E);
                    Best = E;
                    cost_Best = cost_E;
                }
            }
            else
            {
                reject++;
            }
            // std::cout << uphill << "<- uphill \n";

        } while (uphill < N && MT < 2 * N);
        count = r * k;
        T = r * T; // temparature reduced
        std::cout << "current T is " << T << "\n";
        if (timer.overTime())
            outOfTime = true;

    } while ((double)reject / MT <= 0.95 && T > epsilon && !outOfTime);

    // double final = getCost(Best, alpha, beta);
    std::pair<int, double> final = getCost(Best, alpha, beta, 1);
    this->E_class = Best;
    std::cout << "after SA, the cost Best: " << final.second << "\n";
    if (IE == Best)
        std::cout << "it's the same!!\n";
    std::cout << " the final m1,2,3 " << m1 << ' ' << m2 << ' ' << m3 << "\n";
    std::cout << " m2_ok, m3_ok : " << m2_ok << ' ' << m3_ok << "\n";

    printcheck_all(1, &Best);
    std::cout << "SA finished. Best cost: " << cost_Best << "  Init Cost: " << cost_IE << "\n";

    if (final.first > data->len_area || final.second > data->len_area)
        return false;
    else
        return true;
}

long long Solver::getWirelength()
{
    long long totalWirelen = 0;

    for (auto &net : data->nets)
    {
        int minX = INT_MAX, minY = INT_MAX;
        int maxX = INT_MIN, maxY = INT_MIN;

        for (auto &block : net->blocks)
        {
            int x = block->Pcoord.first;
            int y = block->Pcoord.second;

            minX = std::min(minX, x);
            minY = std::min(minY, y);
            maxX = std::max(maxX, x);
            maxY = std::max(maxY, y);
        }

        totalWirelen += (maxX - minX) + (maxY - minY);
    }

    return totalWirelen;
}

/*print*/
void Solver::printcheck_all(int type, std::vector<int> *arr)
{
    if (arr != nullptr)
    {
        switch (type)
        {
        case 1:
            for (auto &e : *arr)
            {
                if (e == -1)
                    std::cout << "V";
                else if (e == -2)
                    std::cout << "H";
                else
                    std::cout << e;
            }
            std::cout << "\n";
            break;
        case 2:
            std::cout << "{ ";
            for (auto &e : *arr)
            {
                std::cout << e << ",";
            }
            std::cout << "}\n";
            break;
        default:
            break;
        }
    }
}
bool Solver::printcheck_BlkOverlap()
{
    bool hasOverlap = false;
    std::vector<Block *> &blocks = data->blocks;
    for (size_t i = 0; i < blocks.size(); ++i)
    {
        const Block *a = blocks[i];
        int ax1 = a->Bcoord.first;
        int ay1 = a->Bcoord.second;
        int ax2 = a->Bcoord.first + a->w_curr;
        int ay2 = a->Bcoord.second + a->h_curr;

        for (size_t j = i + 1; j < blocks.size(); ++j)
        {
            const Block *b = blocks[j];
            int bx1 = b->Bcoord.first;
            int by1 = b->Bcoord.second;
            int bx2 = b->Bcoord.first + b->w_curr;
            int by2 = b->Bcoord.second + b->h_curr;

            // Check for overlap (AABB)
            bool x_overlap = ax1 < bx2 && ax2 > bx1;
            bool y_overlap = ay1 < by2 && ay2 > by1;

            if (x_overlap && y_overlap)
            {
                std::cout << " Overlap between block " << a->name
                          << " and block " << b->name << '\n';
                hasOverlap = true;
            }
        }
    }

    // if (!hasOverlap)
    //     std::cout << "No overlap detected among blocks.\n";

    return hasOverlap;
}
