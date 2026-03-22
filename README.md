# PDA HW3 - Fixed-outline Slicing Floorplan Design
112078502 楊婷婷

In this homework, you are asked to adapt and implement an existing algorithm, published in the DAC-86 paper entitled <i>“A New Algorithm for Floorplan Design” by Wong and Liu</i>, for solving the fixed-outline slicing floorplan design problem with a set of hard blocks.

Requirements refer to CS6135_HW3_spec.pdf

# 1. How to compile, run and verify
Details can be found in the repository's README.
```bash
### [ How to compile and clean]
cd HW3/src
make # to compile (HW5/bin generated)
make clean # to clean compiled files

### [ How to run ]
# HW3/src as current directory <testcases> <generated output> <dead ratio>
../bin/hw3 ../testcase/public3.txt ../output/public3.out 0.15; 
# Run with script, -j can be added or not
./run.sh -3 -0.15 -j 
./run.sh -0 -j # to run all
### [ How to verify ]
../verifier/verify ../testcase/public3.txt ../output/public3.out 0.15 # use verifier for each testcase
./judge.sh # verify all directory structure (details refer to repo README)
```

# 2. Final Reesult
below is the current github commitment
![image](../images/hw3_2-1.png)
(run for 5.5 min)

# 3. Details of Implementation(Overview of the Code)
(previous commit, flow for the current is roughly the same)
* Create initial expression -> call the SA (converge through temparture decresing and the accept bad ans also decrease) 
* inside each iteration of SA:
perturb expression -- call get cost 
* inside the get cost function:
    1. Build tree that return the root of the tree Node * root = buildtree(E) 
    each node of tree stores “areaChoices area” and it’s O(m+n-1) as the stockmeyer algorithm. 
    2.get the best area choice in the root node   getChoiceIndex(root)
    improve here: I swap the best choice to the front, so always use 0 as best area choice,
    and 
    3. Use the tree from top down to recursive to get the actual position of block
    (as each node record I should take which choice id of its left and right child)
    4. use the position to calculate the WL    setposition(root, choice_id) 
* after getting cost -> have delta cost to apply to each iteration in SA

# 4. How small the dead ratio could be?
(current version result)
Need further experiment to show how small the dead ratio could be 
![image](../images/hw3_4.png)


# 5. All things about Simulated Annealing(SA)
## 5.1. Basic:
* Critical Note:
As the normal SA it starts with random placement, so the uphill_rate started with higher, which means the probability to accept the bad answer (deltaCost >0) is close to 1 when T is big, and decreasing the acceptance while T is decreasing. 
accept rate: exp(-deltaCost / T)
exponent: (-deltaCost / T) are always negative as deltaCost is positive when considering accept bad answer. 
    <img src="../images/hw3_51-1.png" width="300">
when 
T close to +infinite -> exponent(x) close to -0 -> accept rate(y) near to 1
T close to +0 -> exponent(x) close to -infinite -> accept rate(y) near to 0
**The SA make it to accept the bad answer to escape the local minimum at the start, and converge not accepting in the later phase

* How to set the initial T?
normal SA: double T = -avg_delta / std::log(P);
-avg_delta is given negative constant
P = (0,1) possibility of accepting bad answer. (also the initial accept)
ln(P) is negative. Value of ln(P) is in the green range . P = x axis
when P close to 1 -> ln(P) close to -0 -> T close to +infinite
when P close to 0 -> ln(P) close to -infinite -> T close to 0 , 
<img src="../images/hw3_51-2.png" width="300">

## 5.2. Important finding, and current v.s previous commit comparison 
1. In the previous, I allocate (new a Node) during buildTree. 
In the current, it pre-allocate the array of Node * in the solver constructer ! in the buildtreee, it just take the existing Node* instead of allocate one by one on the tree
<font color="red">-> significant increase run time !!! (for approximate 5x speedup for each iteration)</font>

2. For initial placing:
In the previous, I rotate block to taller shape, and aligning them perfectly. -> It leads to inconsistent logic of initial placement and SA. (The regular one is based on random initial placement). The inconsistent make it hard to find the parameter of SA for all testcases. (public1 intial is fit in the area, so P(accept rate) should be smaller) but public 2 initial is not fit in the area, P should be large), and it became hugely relying on the lucky seed. <br>
In the current version, it rotate block to wider shape, and allowing some of them out of line.
<font color="red">-> grant initial some randomness, make it easier to perturb. As previous one it’s too tightly align, it’s hard to have valid perturb so often fail (reach the reject rate). Even if I delete the reject rate, it still hard to find the valid perturb and fail for case 2. </font> 

3. Luck sometime still matter!
In the current version, for the tightest public case, sometime changing the random seed, it fail to find the solution within outline. However, with proper seed, we can find the solution even within second. (but we can try if initial is total random, we can not rely on the lucky seed)
<font color="red">Although the luck for randomness matters, we can make our program run faster to try more random perturb to get the answer ! </font>
* Note: timer is for finding solution within outline. timeforWL argument pass to floorplanning is for optimizing WL after finding valid solutions.

# 6. Method of initial floorplan
* Previous commit version: Convert each block to narrow and tall shape -> sort by the height  use grid to place from bottom to top -> create the expression
(too tight initial with little entropy is the bad initial)

* Current: 
In the current version, it rotate block to wider shape, and allowing some of them out of line.
<font color="green">//TODO: </font> We can try total random as initial to see the result.(maybe is better)
<img src="../images/hw3_6.png" width="400">


# 7. What trick to enhance the solution quality

1. (in prev commit) Add new perturb type:
When the reject rate is higher than 0.4
-> add the M4 type when perturbs: swap the random operands ->as reject many times, we stuck at local optimum, trying to swap with two far way blocks to make it more random
    ```cpp
    // See: (previous commit) ./solver/Solver.cpp  // M4
    std::vector<int> Solver::perturbOpt(std::vector<int> expression, int type)
    ```

2. (in prev commit) Assigning the different distribution of Mi type 
-> switch modeofCost = 0 /1;
When T is reaching the end of 0.4 (dist_rate) of initial T
-> adjust the distribution occurs for type of perturb
    ```cpp
    // See: (previous commit) ./solver/Solver.cpp  // M4
    int Solver::getRandomIndex(int size, std::mt19937 &rng, int mode)
    // As I see the log chances of perturb type:
    // the final m1,2,3,4: 299123 300374 298906 298597
    // m1_ok, m2_ok, m3_ok, m4-ok: 270521 1198 2669 27655
    ```
3. (in prev commit) Once the area is valid, set alpha = 0 (weight for area), only care for WL
-> can greatly reduce the WL, <font color="red">about decreasing 10k for each test case.</font>
4. (in prev commit) Multiple SA pass round:
the result of the SA passed to the next round of SA. 
-> Also greatly reducing the WL, <font color="red">about decreasing 10k – 30 k for each test case. </font>

5. (in prev commit)Increase each SA round’s time limit 
Only slightly improve, so each SA run time and round not the critical thing


# 4. What have you learned?

(from prev commit)
(1) When I wrote the perturb operation function of M3, I got the segmentation Fault. As seg fault related to memory, it should be on the process afterwards not relate to the simple vector exchange operation. I started to track the building tree and set position. In the end, it turns out that Balloting properties is # operands > # operator not >=.  I spend one days wasting time = =

(from prev commit) 
(2)  I found that as dividing ln(P), avg_cost should be negative. I start to print out to track the change of each temperature, and another big issue is that if using the same bad answer accepting ratio (exp(-deltaCost / T)), it cannot converge due to the initial planning is not random (see the Critical Note). 

# 5. Future Work
Use random initial (with more degree of entropy), and use the regular calculated SA paremeter settings.
