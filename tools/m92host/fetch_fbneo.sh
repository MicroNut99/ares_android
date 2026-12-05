#!/bin/bash
# fetch_fbneo.sh <dir> - FBNeo at the commit m92host was built and checked with (5 Dec 2026), only the parts it needs.
set -e
D=${1:-fbneo}; C=75aa6e9abf1cf4d8a4c2a4fce45fddd8c6a3c32d
git clone --filter=blob:none --no-checkout https://github.com/finalburnneo/FBNeo.git "$D"
cd "$D"; git sparse-checkout set --no-cone /src/burn/drv/irem/ /src/burn/devices/ /src/burn/snd/ /src/cpu/nec/ '/src/burn/*.cpp' \
  '/src/burn/*.h' '/src/cpu/*.h' '/src/cpu/*.cpp' /src/burner/ /src/intf/ '/src/burn/drv/*.h' /src/license.txt
git checkout -q $C; echo "FBNeo $C in $D"
