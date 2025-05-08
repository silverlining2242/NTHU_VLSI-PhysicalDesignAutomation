// #include "SA.hpp"

// // refer to the pseudo-code of the class lecture
// std::pair<std::vector<int>, int> SA::simulatedAnnealing(std::vector<int> expression, double T_init, double epsilon, double r, int k, double maxRejectRatio)
// {
//     int cost = getCost(expression).second;
//     std::vector<int> bestExpression = expression;
//     int bestCost = cost;
//     if (bestCost == 0)
//         return {bestExpression, bestCost};

//     double T = T_init;
//     int MT = 0, uphill = 0, reject = 0;
//     int N = k * input->blocks.size();
//     do
//     {
//         MT = uphill = reject = 0;
//         do
//         {
//             if (timer.overTime())
//                 return {bestExpression, bestCost};

//             int type = (withWirelength) ? 0 : rand() % 3;
//             std::vector<int> newExpression = perturb(expression, type);

//             ++MT;
//             auto [inOutline, newCost] = getCost(newExpression, withWirelength);
//             if (withWirelength && !inOutline)
//             {
//                 ++reject;
//                 continue;
//             }

//             int deltaCost = newCost - cost;
//             if (deltaCost < 0 || static_cast<double>(rand()) / RAND_MAX < exp(-deltaCost / T))
//             {
//                 if (deltaCost > 0)
//                     ++uphill;

//                 expression = newExpression;
//                 cost = newCost;
//                 if (cost < bestCost)
//                 {
//                     bestExpression = expression;
//                     bestCost = cost;
//                     if (bestCost == 0)
//                         return {bestExpression, bestCost};
//                 }
//             }
//             else
//             {
//                 ++reject;
//             }
//         } while (uphill <= N && MT <= 2 * N);
//         T *= r;
//     } while (static_cast<double>(reject) / MT <= maxRejectRatio && T >= epsilon);
//     return {bestExpression, bestCost};
// }
