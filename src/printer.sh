#!/bin/bash

# curr_dir in HW3/src

# -1 to pull file from remote
# ./printer.sh -1  

# -1 to copy the result of generated png to named_dir, in case of being replaced
# ./printer.sh -2 named_dir
case "$1" in
  -1)
    echo "from remote, pull output to local printer"
    rsync -avz ttyang24@ic53:~/HW3/output/ ../../HW3_printer/output/
    ;;
  -2)
    if [ -z "$2" ]; then
      echo "Error: missing directory name"
      echo "Usage: $0 -2 <dir_name>"
      exit 1
    fi
    dir_name="$2"
    echo "copy figure to ../../HW3_printer/$dir_name"
    mkdir -p ../../HW3_printer/$dir_name
    cp -r ../../HW3_printer/figure/ ../../HW3_printer/$dir_name/
    ;;
  *)
    echo "Usage:"
    echo "  $0 -1                # pull output from remote"
    echo "  $0 -2 <dir_name>     # copy figure to named directory"
    ;;
esac
