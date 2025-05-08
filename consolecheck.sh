#!/bin/bash
echo " "
# echo "-------------------public1 "
echo "-------------------public1 "
../bin/hw4 ../testcase/public1.txt ../output/public1.out 
../verifier/verify  ../testcase/public1.txt ../output/public1.out 
cp ../output/public1.out ../../HW4_printer/output/


echo " "
# echo "-------------------public2 "
echo "-------------------public2 "
../bin/hw4 ../testcase/public2.txt ../output/public2.out 
../verifier/verify  ../testcase/public2.txt ../output/public2.out 
cp ../output/public2.out ../../HW4_printer/output/


echo " "
# echo "-------------------public3 "
echo "-------------------public3 "
../bin/hw4 ../testcase/public3.txt ../output/public3.out 
../verifier/verify  ../testcase/public3.txt ../output/public3.out 
cp ../output/public3.out ../../HW4_printer/output/
