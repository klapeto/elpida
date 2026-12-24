# mix.sh EXE SYMBOL-substring: instruction count and kinds of the first function whose name contains SYMBOL
objdump -d --no-show-raw-insn -C "$1" | awk -v s="$2" -F'\t' '
/^[0-9a-f]+ <.*>:$/ { if (inf) exit; if (index($0, s)) inf=1; next }
inf && NF>=2 { n++; split($2,a," "); m=a[1]; ins=$2
  if (ins ~ /%ymm/) y++; else if (ins ~ /%xmm/) x++
  if (m ~ /gather/) g++; if (m ~ /fmadd|fmsub/) f++; if (m ~ /^(lzcnt|tzcnt|shlx|shrx|sarx|bzhi|andn|rorx)$/) b++; if (m ~ /^bsr$|^bsf$/) bs++
  if (m ~ /^(vpinsr|pinsr|vpextr|pextr|vinsertps|insertps|vextractps|extractps|vpermil|vperm|vshufps|shufps|vunpck|unpck|vmovd|movd|vmovq|movq)/) sh++
  if (m ~ /^(call)/) c++ }
END { printf "%5d insns  ymm %4d  xmm %4d  gather %d  fma %d  bmi %d  bsr/bsf %d  shuffle/move %4d  calls %d\n", n, y, x, g, f, b, bs, sh, c }'
