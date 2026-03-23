#!/bin/bash

# Extract results and store them in variables
result1=$(grep "create_clock -name " ../sdc/sha256.sdc)
result2=$(grep "floorPlan -coreMarginsBy die -site" ./full_script.tcl)
result3=$(grep "Verification Complete :" reports/r1/drc.rpt)
result4=$(grep "= Slack Time" reports/r1/timing.rpt)
result5=$(grep "Total area of Chip:" reports/r1/summary.rpt)
result6=$(grep "Total wire length:" reports/r1/summary.rpt)

# Print the results in order
echo "Result 1: $result1"
echo "Result 2: $result2"
echo "Result 3: $result3"
echo "Result 4: $result4"
echo "Result 5: $result5"
echo "Result 6: $result6"

