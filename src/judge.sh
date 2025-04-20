#!/bin/bash
# run in the src directory

student_id="112078502"

cd ../../HW3_grading
mkdir -p student/$student_id

cd .. # go one level to tar all
tar -zcvf CS6135_HW3_$student_id.tar.gz HW3

mv CS6135_HW3_$student_id.tar.gz HW3_grading/student/$student_id/

cd HW3_grading
bash HW3_grading.sh
