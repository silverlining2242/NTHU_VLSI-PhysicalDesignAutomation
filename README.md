# PDA HW2 - Two-way Min-cut Partitioning
112078502 楊婷婷

In this homework, you are asked to implement an existing algorithm or develop your own algorithm to solve the problem of two-way min-cut partitioning (with balance constraint)

Requirements refer to CS6135_HW2_spec.pdf

# 1. How to compile, run and verify
Details can be found in the repository's README.
```bash
### [ How to compile and clean]
cd HW2/src
make # to compile (HW5/bin generated)
make clean # to clean compiled files

### [ How to run ]
# HW2/src as current directory <testcases> <generated output>
../bin/hw2 ../testcase/public1.txt ../output/public1.out
# Run with script, -j can be added or not
./run.sh -1 -j 

### [ How to verify ]
../verifier/verify ../testcase/public3.txt ../output/public3.out # use verifier for each testcase
./judge.sh # verify all directory structure (details refer to repo README)
```

# 2. Overview of Code Explanation
* initial partition: with optimization -> detail refer to 2.
* update_allNets : check number of cells on two side of the net to determine if it’s cut/Critical
* update_allCellsGain: get the initial gain of each cell
* FM: -> detail refer to 3.
    - (1) get_baseCell in set_0 and then set_1: use below data structure, traverse from top down of the list and then from left to right to get the cell with the biggest gain.(the cell picked as baseCell will be deleted, so traverse will be faster during the process)
    -> refer to 5.
    - (2) update_Gain: use the Algorithm as the course slide,
    -> use O(1) to get delete and add the cell to the bucket of map data structure
    -> refer to 5.
* the last part: Calc_total Cutsize and then WriteOutput
```cpp
// See: ./main.cpp
int main(int argc, char *argv[]){}
```

# 3. Initial Partition Comparison (w/o FM)
3 methods of Initial Partition:
Common idea in all 3 methods:
without any preference, place in the set_0 then set_1

## 3.1. initial_partition_reg:
shuffle the cells to avoid fairness
-> place the cell to the set with favorable space-efficiency, which the smaller ratio of the cell occupying the setArea(remaining space in the set)
-> check if there are missing cells not placed
-> [remedy step] check cells in set_0, if swap it with the unplaced cell can have gain of area, swap them, and then do the same thing to check cells in set_1
## 3.2. initial_partition2:
sort the cell with
* (1) maxNetWt descending (the largest net weight that the cell has), so that the cell with higher possible cut cost will be placed in the same set (as in common idea, we start to place them in set_0 and then set_1)
*note: when sort by maxNetWt, also make it more likely to place the cells with same net at the same set ! just like 3rd method do! (3rd method is more aggressive, that must place them together)
* (2) gain_area ascending(cell sizes in set_0 – cell sizes in set_1). The larger value
means swapping them from 0 to 1 can create more space, which is how much better that cell in set_1 than in set_0. With smaller value on the contrast is judging if cell staying in set_0 is better (plus the common idea, we start to place them in set_0, so ascending to take the smaller value, stay set_0 is better)
-> if fail -> call initial_partition_reg
## 3.3. initial_partition1(Best one): start with the most aggressive one Unlike first two that place in the cell perspective (for loop of input->cells), this place
in the net perspective trying to see if all the cells connected by the net can be placed at either set_0 or set_1 -> if so, place all connected cell to that set -> the net cutCost = 0
-> if there are missing cell, use the [remedy step] in the initial_partition_reg.
-> if fail -> call initial_partition2
-> if fail -> call initial_partition_reg
![image](../images/hw2_3.png)

<u><b> Result Explain: </b></u>
with 2nd method can pass almost all the testcases, and with 3nd method if the testcases can be grouped together to minimize the cut (only t1, t2 is okay, other will have area constraint violations)

# 4. without FM v.s with FM
* FM not yet check all the cell, will break when G <= 0
* //TODO: need to check all cells and find the max partial sum and undo the cell change

* use the init_partition_reg() to compare 
![image](../images/hw2_4-1.png)
* use the init_partitoin_1() to compare 
![image](../images/hw2_4-2.png)

<u><b> Result Explain: </b></u>
With the regular initial partition, we can clearly see the effect of FM that significantly reduces the cut size, even without running the full FM. 
With enhanced initial partition, the public1 and public2 (which successfully adopting only the 3rd method) may slightly worsen cut size, as some grouped cell might be swapped to the other side, causing the net is being cut. However, the other cases are with great cut size reduction (-28% and -11%)

# 5. Final Result
![image](../images/hw2_5.png)

# 6. C++ tips
list ```<Cell *cell>``` can use O(1) to delete rather than O(n) if record the iterator !!!
when add / delete cell in the bucket, it seems to create a pointer (that can be
operate in the ```<list>``` structure), and this pointer will always point to the same
address of what Cell* cell points to
```cpp
// See: ./db/Cell.hpp
class Cell {
    // for bucket management
    std::list<Cell *>::iterator it_c; // use it to delete the cell in bucket
}
// See: ./partition/partition.cpp
void Partition::updateGain_remove(Cell *cell){...}
void Partition::updateGain_add(Cell *cell){...}
```

# 7. Future Work
1. //TODO: need to check all cells and find the max partial sum and undo the cell change (**CRITICAL: will add)
2. //TODO: fix the timer (not use timer.hpp) and the overTime is not stop (**CRITICAL: will fix)
2. Since list is slow, implementing a custom linked list can improve performance.