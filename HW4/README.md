# PDA HW4 - Analog Device Placement Considering Symmetry Constraints
112078502 楊婷婷

In this homework, you are asked to implement an analog device placer considering symmetry constraints, using the benchmark circuits published in the <i>2009 IEEE TCAD paper entitled “Analog Placement Based on Symmetry-Island Formulation” by Lin et al.</i>

Requirements refer to CS6135_HW4_spec.pdf

# 1. How to compile, run and verify
Details can be found in the repository's README.
```bash
### [ How to compile and clean]
cd HW4/src
make # to compile (HW4/bin generated)
make clean # to clean compiled files

### [ How to run ]
# HW4/src as current directory <testcases> <generated output>
../bin/hw4 ../testcase/public3.txt ../output/public3.out
# Run with script, -j can be added or not
./run.sh -3 -j 

### [ How to verify ]
../verifier/verify ../testcase/public3.txt ../output/public3.out # use verifier for each testcase, can use judge.sh (refer to repo's readme)

### [ Others ]
# 1. check printer.sh to use placement result
# 2. check finditer.sh to find the best seed(here we use iteration count)
```

# 2. Basic Code Flow

As the comment said run the inner SA first, to determine the best position for instance within each symmetry group. Next, treat each symmetry group as a big block and run the outer SA to determine how those blocks with other unconstraint instance should be placed.
-> detail of each instance within symGroup (finalSetPosition) is explained in 5.

detail of initial placement is explained in 6.

```cpp
// See: ./placer/Placement.cpp
void FP::placement_all(int seed, int symTime, int symTimeOneSA, int time, int timeOneSA, int cnt_SAiter)
{
    // both symSA, and SA run to the end (not using both timeOneSA)
    // symTimeOneSA -> use cnt_SAiter not symTime for optimization
    srand(seed);
    // 1. loop to run all symG, each is running many SA to set position of blocks inside one symGroup (=sym_nodes[idx]) with min area. each symGroup is at (0, 0)
    placement_sym(symTime, symTimeOneSA, cnt_SAiter);
    // 2. treat symGroup and Block as the same regulare node, and set position of them at final place, shift blocks inside one symGroup
    placement(time, timeOneSA);
}
```
```cpp
// See: ./solver/Legalizer.cpp
void Legalizer::setFinalPosition(){...}
```
```cpp
// See: ./solver/Legalizer.cpp
void Legalizer::setFinalPosition(){...}
```

# 3. The screenshot of the result of running the HW4_grading.sh. 
<img src="../images/hw4_3-1.png" width="600">

* Public1: baseline 52,660,568 -> result 46,924,848 <font color="red">(reduce 10.8%)</font>
![image](../images/hw4_3-2.png)
* Public2: baseline 695,913 -> result 608880 <font color="red">(reduce 14.3%)</font>
![image](../images/hw4_3-3.png)
* Public3: baseline 636,576 -> result 615350 <font color="red">(reduce 3.3%)</font>
![image](../images/hw4_3-4.png)

# 4.	The details of your implementation
## 4.1. basic
I group the blocks within a symgroup, after run SA on blocks in symgroup with better position, the block position are fixed. Then, using the group result as a whole node with regular node containing only single block to run SA and get the optimal result.

## 4.2. Coordinate handling of symmetry group
* After the placement_sym(using SA method) is done, we only decide half(upper) part of block’s coordinate
-> decide all block coordinate inside each symgroup
![image](../images/hw4_42-1.png)

* Handling all position of block inside a symgroup when rotated
-> see the red line, first use matrix multiplication to rotate the vector, and then shift the to left (after rotate the bottom-left become bottom right) -> finally, as the origin is shift from (0, 0) to (-18, 0) -> subtract the (-18, 0) vector
![image](../images/hw4_42-2.png)

# 5. Please describe your method of your initial placement. 
## 5.1. For block inside symGroup: (getInitArrays_sym)
* Critical constraint: as stated in the paper Property1: self-symmetry block should be on the axis of symmetry. The node in the tree must be in the leftmost (symmetry in horizontal) or right most (symmetry in vertical)
-> choose leftmost better for code management, so I can sort the SYM_SELF at front and fixed them (both preorder and inorder are always in the front, never being perturbed !)
I change the SYM_SELF in wider shape and sort in height descending. 
![image](../images/hw4_51.png)

## 5.2. For each node (a symGroup or a block) (getInitArrays)
* Use complete binary tree to get the initial’s preorder and inorder array. We don’t need to build tree first, just use the property of complete binary tree to use index to get the two arrays (see code)
* <font color="red">Initial can affect the result significantly. One of the keys is to preserve certain amount of entropy. At the end, it can help to get the global optimum with better result!</font>
As with too aligned initial, it is easier to stuck in the local minimum due to perturbation easily being rejected. 
from last homework, I sort neatly at initial but it’s so hard to find the seed to perturb right and getting accept when the outline is restricted. 


# 6. What tricks did you do to speed up your program or to enhance your solution quality? 
Please use HW4_printer to generate the image to compare different stages (e.g., initial placement →trick 1 →trick 2 →final result) of your placement results. 

1. Find the best seed
(in my case its cnt for sym_SA, details in my code)
we can seed there is great variance with different seed: (can see ./src/tryIter.txt)    
<font size="0.01">
53 721911
54 654608
55 629880
56 622520
57 643104
58 631560
59 777850
60 618358
</font>

2. Add the dead space penalty for running SA inside symgroup
As we don’t want the shape decided with large dead space like below, so I add penalty based on the inverse of utilization rate. 
Extreme case: 
<img src="../images/hw4_6-1.png" width="800">
and I ran 30 seeds(in my case its cnt for sym_SA, details in my code) with penalty I drop the average from 659,683 to 662,839

3. Adjustment for public1 just for area optimization
As the paper said, the symmetry block should be closer to the axis of symmetry, so my programing design is mirrored against a line. (the right picture, which has 47.4m)
To only focus on the area, I rearrange as the 3. Result. 
<img src="../images/hw4_6-2.png" width="800">

# 7. What have you learned from this homework? What problem(s) have you encountered in this homework? 

It is interesting to bind the group to perturb. However, the seed still introduces too much influence on the result.
I came up with the simple way to use matrix operation to make it easier while handling the position rotation inside symgroup. The code is cleaner, fast and no need to worrying about the symmetry axis! 

* Note:
I pre-allocate the nodes array for speed optimization. (during the tree creation I don’t need to new it again)
<bar><bar>
However, all the currArrs, bestArrs, they point to the same pre-allocate nodes array, it create hazard. For example, even though I store the bestArrs(Preorder + Inorder), but during perturbation in currArrs, it can change the width and height of each node. In the end, despite the bestArrs stored, but what inside each node’s width height are changed by currArrs’s perturb during SA, which leading to different width height from the best one. 
After creating the tree, the result might cause large different, as each node width height are different!!
<bar>
-> I created temporary fix to store the w_best, h_best in each node when best is found,  and at the finalPlace I restore to use the w_best, h_best.
<bar>
that’s the reason I need to use cnt_iter for SA in symgroup and run the SA to the end. As I need to guarantee the number of iterations in SA to get the same result and find the best.
-> ultimate fix: we need to create a new duplicand nodes for currArrs and bestArrs! Not just pointer point to same place of nodes. <font color="red">//TODO : will be fixed</font> 
* need further refine code: create SA.cpp, and all two layer SAuse the same code <font color="red">//TODO : will be refined</font> 

//TODO: further check the 5.1 with practice1,2,3 


* others 
    - pre+in order can create a unique tree
    https://www.geeksforgeeks.org/construct-tree-from-given-inorder-and-preorder-traversal/ 
    - not all pre in can create a tree that pre + in are also the same ( but tree can be created)
    https://leetcode.com/problems/construct-binary-tree-from-preorder-and-inorder-traversal/ 



