#!/bin/bash

# --How to print result in local printer
# cp ../output/public1.out ../../HW4_printer/output/ #move output to use printer

# --How to pull remote's .out to local to use local printer
# $ cd HW4/src
# $ ./printer.sh -1
# wtih -2, can copy the local's figure result to another folder
# ./printer.sh -2 {dir_name}

# curr_dir in HW4/src
case "$1" in
  -1)
    echo "pull from remote, pull output to local printer"
    rsync -avz ttyang24@ic53:~/HW4/output/ ../../HW4_printer/output/
    ;;
  -2)
    if [ -z "$2" ]; then
      echo "Error: missing directory name"
      echo "Usage: $0 -2 <dir_name>"
      exit 1
    fi
    dir_name="$2"
    echo "copy figure to ../../HW4_printer/$dir_name"
    mkdir -p ../../HW4_printer/$dir_name
    cp -r ../../HW4_printer/figure/ ../../HW4_printer/$dir_name/
    ;;
  *)
    echo "Usage:"
    echo "  $0 -1                # pull output from remote"
    echo "  $0 -2 <dir_name>     # copy figure to named directory"
    ;;
esac
