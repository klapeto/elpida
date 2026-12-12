#!/bin/sh
# Downloads the LLVM release archives for aarch64 Linux and extracts only the clang binary of each.
mkdir -p ~/oldclang && cd ~/oldclang || exit 1
for v in 19.1.7 14.0.0 10.0.0; do
	n=clang+llvm-$v-aarch64-linux-gnu
	curl -sSL -o $n.tar.xz "https://github.com/llvm/llvm-project/releases/download/llvmorg-$v/$n.tar.xz" || exit 1
	mkdir -p $v
	tar xf $n.tar.xz -C $v --strip-components=2 --wildcards "$n/bin/clang-[0-9]*" || exit 1
	echo "$v $(sha256sum $n.tar.xz | cut -c1-64)" >> sha256.txt
	rm $n.tar.xz
done
touch got
