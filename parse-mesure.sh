#!/bin/sh
# Usage : ./bilan.sh <fichier_mojitos>
[ $# -eq 1 ] && [ -r "$1" ] || {
  echo "Usage: $0 <fichier_mojitos>" >&2
  exit 1
}

awk 'NR==1{for(i=2;i<=NF;i++)n[i]=$i; c=NF; next}
NR==2{t0=$1; next}
NF==c{for(i=2;i<=c;i++)s[i]+=$i; t=$1}
END{d=t-t0; if(d<=0){print "pas assez de mesures"; exit 1}
 printf "fenetre %.3f s\n", d
 for(i=2;i<=c;i++)
  if(n[i]~/^(package|core|uncore|dram|psys)/) printf "%s %.3f J %.2f W\n", n[i], s[i]/1e6, s[i]/1e6/d
  else printf "%s %.0f\n", n[i], s[i]}' "$1"
