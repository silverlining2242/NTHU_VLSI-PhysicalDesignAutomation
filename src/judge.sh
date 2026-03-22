#!/bin/bash
# run in the src directory

student_id="112078502"

cd ../../HW4_grading
mkdir -p student/$student_id

cd .. # go one level to tar all
tar -zcvf CS6135_HW4_$student_id.tar.gz HW4

mv CS6135_HW4_$student_id.tar.gz HW4_grading/student/$student_id/

cd HW4_grading
bash HW4_grading.sh
