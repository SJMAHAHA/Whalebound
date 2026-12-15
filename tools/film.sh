#!/usr/bin/env bash
# Run from the project root. With an argument, render from the specified shot number.
set -euo pipefail
begin=${1:-1}
render() {
 local number=$1; shift
 if [[ $number -ge $begin ]]; then
   echo "Rendering $1"
   bash tools/render.sh "$@"
 fi
}
render 1 01_compass 0 156 12 1 1 3
render 2 02_flight 156 366 12 .74 1 3
render 3 03_chase 366 564 12 .69 1 3
render 4 04_rise 564 804 14 .76 1 3
render 5 05_eye 804 966 12 1 1 3
render 6 06_sunrise 966 1200 14 .76 1 3

