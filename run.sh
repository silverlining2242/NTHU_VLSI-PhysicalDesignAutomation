#!/bin/bash
# Default values
RUN_VERIFIER=false
TESTCASES=()

# Parse options
while [[ "$#" -gt 0 ]]; do
    case "$1" in
        -1) TESTCASES+=("public1"); shift ;;
        -2) TESTCASES+=("public2"); shift ;;
        -3) TESTCASES+=("public3"); shift ;;
        -4) TESTCASES+=("public4"); shift ;;
        -5) TESTCASES+=("public5"); shift ;;
        -6) TESTCASES+=("public6"); shift ;;
        -0) TESTCASES=("public1" "public2" "public3" "public4" "public5" "public6"); shift ;;
        -j) RUN_VERIFIER=true; shift ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

# Check if any testcase selected
if [[ ${#TESTCASES[@]} -eq 0 ]]; then
    echo "Please specify a testcase using -1, -2, -3, (-4, -5, -6) or -0 for all."
    exit 1
fi

# Execute each selected testcase
for TESTCASE in "${TESTCASES[@]}"; do
    echo " "
    echo "------------------- $TESTCASE -------------------"
    ../bin/hw4 ../testcase/${TESTCASE}.txt ../output/${TESTCASE}.out 

    if $RUN_VERIFIER; then
        ../verifier/verify ../testcase/${TESTCASE}.txt ../output/${TESTCASE}.out 
    fi

    echo "copy output to ../../HW4_printer/output/"
    cp ../output/${TESTCASE}.out ../../HW4_printer/output/
done

