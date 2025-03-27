#!/bin/bash
# run in the src directory

student_id="112078502"

cd ../HW2_grading
mkdir -p student/$student_id

cd ../.. # go one level above HW2 to tar all
tar -zcvf CS6135_HW2_$student_id.tar.gz HW2

mv CS6135_HW2_$student_id.tar.gz HW2/HW2_grading/student/$student_id/
cd HW2

cd HW2_grading
bash HW2_grading.sh
