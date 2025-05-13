#!/bin/bash
# It should ONLY RUN ON REMOTE !!!!!!!
# Empty or create the output file
echo -n "" > tryIter.txt

for iterCnt in {30..32}
do
    echo "============================================================Running with seed $iterCnt..."

    # 1. Run your program
    ../bin/hw4 ../testcase/public3.txt ../output/public3-${iterCnt}.out $iterCnt

    # # 2. Extract the Area value from the first line of the output file
    # # Example line: Area 624298
    result=$(head -n 1 ../output/public3-${iterCnt}.out | awk '{print $2}')

    # # 3. Append the result to tryIter.txt
    echo "$iterCnt $result" >> tryIter.txt
done
