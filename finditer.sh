#!/bin/bash
# It should ONLY RUN ON REMOTE !!!!!!!
# Empty or create the output file
number=2
echo -n "" > tryIter_${number}.txt

for (( iterCnt=30; iterCnt<=60; iterCnt+=1 ))
do
    echo "============================================================Running with seed $iterCnt..."

    # 1. Run your program
    ../bin/hw4 ../testcase/public${number}.txt ../output/public${number}-${iterCnt}.out $iterCnt

    # # 2. Extract the Area value from the first line of the output file
    # # Example line: Area 624298
    result=$(head -n 1 ../output/public${number}-${iterCnt}.out | awk '{print $2}')

    # # 3. Append the result to tryIter.txt
    echo "$iterCnt $result" >> tryIter_${number}.txt
done
