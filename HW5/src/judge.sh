#!/bin/bash
# run in the src directory

student_id="112078502"

cd ../../HW5_grading
mkdir -p student/$student_id

cd .. # go one level to tar all
tar -zcvf CS6135_HW5_$student_id.tar.gz HW5

mv CS6135_HW5_$student_id.tar.gz HW5_grading/student/$student_id/

cd HW5_grading
bash HW5_grading.sh
