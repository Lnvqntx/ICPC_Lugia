#!/bin/bash
# 42 local tests: 7 families x 6 sizes
mkdir -p tests
i=0
for fam in loose tight gain risk dense free mixed; do
  for n in 20 80 150 250 400 500; do
    i=$((i+1))
    python3 gen.py $((1000+i)) $n $fam tests/t$(printf %02d $i)_${fam}_${n}.txt &
    if (( i % 2 == 0 )); then wait; fi
  done
done
wait
