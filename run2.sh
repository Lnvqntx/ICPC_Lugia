#!/bin/bash
# two-seed evaluation: ./run2.sh SRC LABEL ; prints average total
SRC=$1; L=$2
A=$(FLAGS="$FLAGS -DSEED=88172645463325252ULL" ./run.sh $SRC ${L}_s1 | grep -o 'TOTAL=[0-9.]*' | cut -d= -f2)
Bv=$(FLAGS="$FLAGS -DSEED=1234567891234567ULL" ./run.sh $SRC ${L}_s2 | grep -o 'TOTAL=[0-9.]*' | cut -d= -f2)
echo "$L [$FLAGS] AVG2=$(echo "($A + $Bv)/2" | bc -l | cut -c1-10) ($A, $Bv)" | tee -a experiments/results2.log
