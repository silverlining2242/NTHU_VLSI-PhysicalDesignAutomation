# PDA HW5 - Placement Legalization (Abacus)
112078502 楊婷婷

In this homework, you are asked to adapt and implement an existing algorithm, published in the ISPD-08 paper entitled “Abacus: fast legalization of standard cell circuits with minimal movement” by Spindler, Schlichtmann and Johannes, to
legalize a given global placement result with minimal total displacement (measured by Euclidean distance)

Requirements refer to CS6135_HW5_spec.pdf

# 1. How to compile, run and verify
Details can be found in the repository's README.
```bash
### [ How to compile and clean]
cd HW5/src
make # to compile (HW5/bin generated)
make clean # to clean compiled files

### [ How to run ]
# HW5/src as current directory <testcases> <generated output>
../bin/hw5 ../testcase/public3.txt ../output/public3.out
# Run with script, -j can be added or not
./run.sh -3 -j 

### [ How to verify ]
../verifier/verify ../testcase/public3.txt ../output/public3.out # use verifier for each testcase, can use judge.sh (refer to repo's readme)
```
# 2. Result of running HW5_grading.sh
![image](../images/hw5_2.png)

# 3. The details of your implementation. 
If there is anything different between your
implementation and the algorithm in the ISPD-08 paper, please reveal the difference(s) and explain the reasons.

* How to find the ideal placement for cluster. (Self note from the paper)
![image](../images/hw5_3-1.png)

* Paper has no blockage (Macros)
-> we need to handle dividing rows -> see 4.

* Paper does not required aligning to row site, it is set the x upon finding the cluster optimal placement

    (1) Need to check and adjust the cell width:
    will run placeRowTrial we checking the row left space, we need to take account of the case when cell->w is not the multiple of siteW, if cell-> w larger, adjust to the multiple of siteW, if smaller, adjust to siteW
    ```cpp
    // See: ./db/Row.hpp
    bool Row::hasLeftSpace(double cell_w){...}
    ```
    example:
    <img src="../images/hw5_3-2.png" width="600">
    (2) Final setting cell position to align with row site:
    after we run trial and final place, cluster_x still not align -> align the cluster and put its cell member one by one
    ```cpp
    // See: ./solver/Legalizer.cpp
    void Legalizer::setFinalPosition(){...}
    ```
* Implementation:
    In main create a safety version in case of TLE (details refer to 6.)
    ```cpp
    // See: ./main.cpp
    int main(int argc, char *argv[]){
    ...
        Legalizer legalizer_safe(&data);(void)legalizer_safe.run_Legalizer(true);
        // run for opt result
        Legalizer legalizer_opt(&data_opt);
        bool isFinish_opt = legalizer_opt.run_Legalizer(false);
    ...
    }
    ```
    Row all valid rows, and within each rows , only place Trial with closes subrows (Greedy-> see 7. For future work)
    ```cpp
    // See: ./solver/Legalizer.cpp
    bool Legalizer::abacus(bool tryLessRow){
        ...
        int subId = getSubRowIdx(rowIdx, cell.get());
        ...
    }
    ```
    Two function has similar structure. Trial is to simulate cluster and add penalty; Final is to actually place the row and update
    ```cpp
    // See: ./solver/Legalizer.cpp
    double Legalizer::placeRowTrial(Row *row, Cell *cell){...}
    void Legalizer::placeRowFinal(Row *row, Cell *cell){...}
    ```

# 4. How did you handle the row if it is divided by the blockage?

ASSUME: each row y-coordinate is unique!
<case 1> check vertical overlap, if not can skip
<case 2> if has vertical overlap -> then check horizontal overlap
2-1: if no horizontal overlap -> can skip
2-2: if has both vertical and horizontal overlap
2-2-1: row_x on the left of blk_x. -> case (a): divide into many rows (b) trim the end
2-2-2: row_x on the right of ->case (a) trim the front (b) delete as completely overlap
    • To align with the site: take floor if row on the left of blk, ceil if row on the right.
    • <u><b>Where Can further optimize:</b></u> pull all subrow inside each row to a 2D rows vector if two row have same coord.y -> we can merge it and it’s easier to access any of them (need aware of segfault, for the 2-2-2-b case, can see the branch commit in Git)

![image](../images/hw5_4.png)

```cpp
// The label number is the same as the coding comment:
// See: ./solver/Legalizer.cpp
void Legalizer::divideRow(...)
```

# 5. What methods did you use to handle the max displacement constraint?

In the placeRowTrial, we place the cell to the selected row’s last cluster. Then, we calculate the optimal x of the selected cluster, if the optimal x is overlapped with its previous cluster, we simulate the merged cluster value of q, weight, width and calculate the optimal x for
(not insert cell to cluster member) to place the merged cluster (update merged x coordinate) and keep doing the same thing if overlapping with the previous.

During the process, we traverse from last to front of cluster (that has overlapped) and also push them to the stack.

In penalty, we take top from stack (which the leftmost cluster) and check its member cell one by one if the new place violating the max displacement constraints.

** Benefit of using stack to store the cluster: can only check the cluster has been moved, not all of previous clusters
```cpp
// The label number is the same as the coding comment:
// See: ./solver/Legalizer.cpp
double Legalizer::placeRowTrial(Row *row, Cell *cell){
        ...
       // [Cost Penalty Apply]: check if violates the max disp constraint after adding a cell to the cl
        ...
        while (!clusterStack.empty()) ...
}
```

# 6. What tricks did you do to speed up your program or to enhance your solution quality?
*  Narrow the checking rows: Use the max displacement for upper and lower bound of
row index.
* Enable Early Break for different scenarios:
When the y offset is larger than previous found cost, terminate the abacus loop. It can optimize significantly for the runtime, but the sacrificing the quality. Since seeing less rows, the row may not be the most optimal one.
-> in main. I run the safety version (optimize for time) to generate a valid result in the time range and then run the optimized version (optimize for quality) and timing it , if it failed to run in time, use the safety version in the end.(code in the 2.)
![image](../images/hw5_6.png)
if TryLessRow, for public2 there is one cell violating the max displacement causing very bad quality.
Check more rows requires about x2 to x5 run time depends on the number of rows size.

* After running all, to determined align x for row, I try with std::round and std::floor,some cases better some cases not, with less than 1% different, so choose round in the end.

# 7. What have you learned from this homework? What problem(s) have you encountered in this homework?
While implementing, I can understand further about how in paper’s method of abutting the cluster and moving it to find the optimal displacement.
I make sure the code for placeRowTrial and placeRowFinal implement has same logic ,easier to manage them at the same time.

## Future Work

We can further try below: 
1. Change the abacus from go down to go up first and see the result -> choose the best one
2. Assign cost the the row with smaller left space
3. <u><b>Where Can further optimize:</b></u> pull all subrow inside each row to a 2D rows vector if two row have same coord.y -> we can merge it and it’s easier to access any of them (need aware of segfault, for the 2-2-2-b case, can see the branch commit in Git) -> done
4. As current is using like Manhattan distance, we greedy to pick the subrow with closes x coordinate, combined with above point, it may overlook some row with better candidates ! be aware of the coord_opt x that will use for next round if already run the placeRowTrial and go to the next iteration should revert to the original.