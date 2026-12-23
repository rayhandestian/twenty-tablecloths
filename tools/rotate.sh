#!/bin/bash
# Long evolutionary runs in turn: rotate.sh <seconds per run> <rounds> n n n ...   (squares covering squares)
cd "$(dirname "$0")/.." || exit 1
sec=$1; rounds=$2; shift 2
for ((r = 1; r <= rounds; r++)); do for n in "$@"; do
  f=runs/square-square_$n.txt; best=$(awk '{if($4>b)b=$4} END{printf "%.9f", b}' "$f")
  mode=none; [ $((r % 3)) -eq 2 ] && mode=c2
  if [ $((RANDOM % 3)) -gt 0 ]; then start=$f; else start=; fi
  OPENSIDES=1 build/evolve 4 4 "$n" "$best" "$sec" $RANDOM$RANDOM "$f" "$(awk -v b="$best" 'BEGIN{print b*0.99}')" $mode $start > /dev/null
  now=$(awk '{if($4>b)b=$4} END{printf "%.9f", b}' "$f")
  echo "$(date +%T) n=$n $mode ${start:+seeded} $best -> $now"
done; done
