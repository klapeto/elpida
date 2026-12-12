#!/bin/sh
# Control for run-all.sh: input 0 alone, 8 separate copies of input 0 cycled (the pool's buffers and footprint,
# identical content), and the pool of 8 different inputs. 3 rounds, 3 s, CPU 0, perf stat. Uses one() of run-all.sh.
cd ~/pool2 || exit 1
OUT=${OUT:-out-copies}; mkdir -p $OUT
sed -n '/^EV=/,/^singles()/p' run-all.sh | sed '$d' > /tmp/one.sh; . /tmp/one.sh
echo "round,workload,mode,files,result" > $OUT/results.csv
for round in 1 2 3; do
	for w in ${WORKLOADS:-zlibdec b64dec matmul}; do
		one $w single 0; one $w copies 0,0,0,0,0,0,0,0; one $w pool 0,1,2,3,4,5,6,7
	done
done
touch $OUT/done
