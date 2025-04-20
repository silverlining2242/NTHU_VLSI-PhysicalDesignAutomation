#!/bin/bash
# Default values
RUN_VERIFIER=false
TESTCASES=()
DEADSPACE="0.1"

# Parse options
while [[ "$#" -gt 0 ]]; do
    case "$1" in
        -1) TESTCASES+=("public1"); shift ;;
        -2) TESTCASES+=("public2"); shift ;;
        -3) TESTCASES+=("public3"); shift ;;
        -0) TESTCASES=("public1" "public2" "public3"); DEADSPACE="0.1"; shift ;;
        -0.1) DEADSPACE="0.1"; shift ;;
        -0.15) DEADSPACE="0.15"; shift ;;
        -j) RUN_VERIFIER=true; shift ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

# Check if any testcase selected
if [[ ${#TESTCASES[@]} -eq 0 ]]; then
    echo "Please specify a testcase using -1, -2, -3, or -0 for all."
    exit 1
fi

# Execute each selected testcase
for TESTCASE in "${TESTCASES[@]}"; do
    echo " "
    echo "------------------- $TESTCASE  dead space = $DEADSPACE -------------------"
    ../bin/hw3 ../testcase/${TESTCASE}.txt ../output/${TESTCASE}.out $DEADSPACE

    if $RUN_VERIFIER; then
        ../verifier/verify ../testcase/${TESTCASE}.txt ../output/${TESTCASE}.out $DEADSPACE
    fi

    echo "copy output to ../../HW3_printer/output/"
    cp ../output/${TESTCASE}.out ../../HW3_printer/output/
done

