#!/bin/sh
# fetch-musl.sh: download musl 1.2.5 (MIT licence) into third_party/musl-1.2.5 and
# generate the two i386 headers that nxcc-musl needs (obj/include/bits).
set -e
top="$(cd "$(dirname "$0")" && pwd)"
v=1.2.5
sum=a9a118bbe84d8764da0ea0d28b3ab3fae8477fc7e4085d90102b8596fc7c75e4
mkdir -p "$top/third_party"
cd "$top/third_party"
[ -f musl-$v.tar.gz ] || curl -fsSLO https://musl.libc.org/releases/musl-$v.tar.gz
echo "$sum  musl-$v.tar.gz" | shasum -a 256 -c -
rm -rf musl-$v
tar xzf musl-$v.tar.gz
cd musl-$v
mkdir -p obj/include/bits
sed -f tools/mkalltypes.sed arch/i386/bits/alltypes.h.in include/alltypes.h.in > obj/include/bits/alltypes.h
cp arch/i386/bits/syscall.h.in obj/include/bits/syscall.h
echo "musl $v ready in $top/third_party/musl-$v"
