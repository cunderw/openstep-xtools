#!/bin/sh
# fetch-sysroot.sh: copy the OPENSTEP 4.2 developer headers from your own running guest
# into sysroot/, make them usable by clang, and list the guest library symbols.
# The headers are NeXT/Apple property. This repository does not include them.
#
# Needs: a running guest with Developer Tools, and the guest control script from
# openstep-qemu-env. NXGUEST: path to that script (default: ../openstep-qemu-env/guest).
set -e
top="$(cd "$(dirname "$0")" && pwd)"
guest="${NXGUEST:-$top/../openstep-qemu-env/guest}"
out="${NXSYSROOT:-$top/sysroot}"
[ -x "$guest" ] || { echo "fetch-sysroot: set NXGUEST to the guest control script" >&2; exit 1; }
mkdir -p "$out"
out="$(cd "$out" && pwd)"

# 1. Headers. /usr/include is a symbolic link to /NextDeveloper/Headers.
GUEST_TIMEOUT=600 "$guest" 'cd / && tar cf /tmp/hdrs.tar usr/include NextDeveloper/Headers'
"$guest" get /tmp/hdrs.tar "$out/hdrs.tar" >/dev/null
tar xf "$out/hdrs.tar" -C "$out"
rm -f "$out/hdrs.tar"

# 2. clang cannot expand the NeXT ARCH_INCLUDE(prefix/, file.h) macro inside #include.
#    Replace each such include with the explicit i386 path: <prefix/i386/file.h>.
cd "$out/NextDeveloper/Headers"
grep -rlE '^\s*#\s*(include|import)\s+ARCH_INCLUDE' . | xargs perl -pi -e \
  's/^(\s*#\s*(?:include|import))\s+ARCH_INCLUDE\(\s*([^,]*?)\s*,\s*([^)]*?)\s*\)/$1 <$2i386\/$3>/'

# 3. Symbol lists, to check which C library functions the guest has.
"$guest" 'nm -g /NextLibrary/Frameworks/System.framework/System > /tmp/sys.nm 2>&1; nm -g /usr/lib/libm.a > /tmp/libm.nm 2>&1; nm /lib/libcc.a > /tmp/libcc.nm 2>&1; true'
for f in sys libm libcc; do "$guest" get /tmp/$f.nm "$out/$f.nm" >/dev/null; done
echo "sysroot ready in $out"
