#!/bin/bash
# usage: ./run.sh SOURCE.cpp [label]   -> compiles, runs all tests (2 parallel), scores, prints total
SRC=$1; LABEL=${2:-$(basename $SRC .cpp)}
BIN=bin/$LABEL; mkdir -p bin out/$LABEL
g++ -O2 -std=c++20 -o $BIN $SRC || exit 1
ls tests/t*.txt | xargs -P 2 -I{} bash -c 'f={}; b=$(basename $f .txt); s=$(date +%s.%N); '"$BIN"' < $f > out/'"$LABEL"'/$b.out 2>/dev/null; e=$(date +%s.%N); r=$(./local_scorer $f out/'"$LABEL"'/$b.out); v=$(echo "$r"|grep -c "valid: yes"); p=$(echo "$r"|grep points|awk "{print \$2}"); printf "%s %s %s %.2f\n" $b $v $p $(echo "$e - $s"|bc)' | sort > out/$LABEL/summary.txt
awk -v L=$LABEL '{t+=$3; if($2!=1) bad++; if($4>m) m=$4} END {printf "%s TOTAL=%.6f invalid=%d maxtime=%.2fs\n", L, t, bad+0, m}' out/$LABEL/summary.txt
