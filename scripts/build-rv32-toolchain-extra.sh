#!/usr/bin/env bash

# exit script if any command fails
set -e
set -o pipefail

RDIR=$(git rev-parse --show-toplevel)

# get helpful utilities
source $RDIR/scripts/utils.sh

common_setup

# Allow user to override MAKE
[ -n "${MAKE:+x}" ] || MAKE=$(command -v gnumake || command -v gmake || command -v make)
readonly MAKE

usage() {
    echo "usage: ${0} [OPTIONS] [riscv-tools]"
    echo ""
    echo "Installation Types"
    echo "   riscv-tools: if set, builds the riscv toolchain (this is also the default)"
    echo ""
    echo "Options"
    echo "   --prefix -p PREFIX    : Install destination."
    echo "   --clean-after-install : Run make clean in calls to module_make and module_build"
    echo "   --help -h             : Display this message"
    exit "$1"
}

TOOLCHAIN="riscv-tools"
CLEANAFTERINSTALL=""
RISCV=""
FORCE=false

# getopts does not support long options, and is inflexible
while [ "$1" != "" ];
do
    case $1 in
        -h | -H | --help | help )
            usage 3 ;;
        -p | --prefix )
            shift
            RISCV=$(realpath $1) ;;
        --clean-after-install )
            CLEANAFTERINSTALL="true" ;;
        riscv-tools )
            TOOLCHAIN=$1 ;;
        * )
            error "invalid option $1"
            usage 1 ;;
    esac
    shift
done

if [ -z "$RISCV" ] ; then
    error "ERROR: Prefix not given. If conda is sourced, do you mean $CONDA_PREFIX/$TOOLCHAIN?"
fi

XLEN=32

echo "Installing extra toolchain utilities/tests to $RISCV"

# install risc-v tools
export RISCV="$RISCV"

cd "${RDIR}"

SRCDIR="$(pwd)/toolchains/${TOOLCHAIN}"
[ -d "${SRCDIR}" ] || die "unsupported toolchain: ${TOOLCHAIN}"
. ./scripts/build-util.sh

echo '==>  Installing Spike'
# disable boost explicitly for https://github.com/riscv-software-src/riscv-isa-sim/issues/834
# since we don't have it in our requirements
module_all riscv-isa-sim --prefix="${RISCV}" --with-boost=no --with-boost-asio=no --with-boost-regex=no
# build static libfesvr library for linking into firesim driver (or others)
echo '==>  Installing libfesvr static library'
OLDCLEANAFTERINSTALL=$CLEANAFTERINSTALL
CLEANAFTERINSTALL=""
module_make riscv-isa-sim libfesvr.a
#cp -p "${SRCDIR}/riscv-isa-sim/build/libfesvr.a" "${RISCV}/lib/"
CLEANAFTERINSTALL=$OLDCLEANAFTERINSTALL

echo '==>  Installing Proxy Kernel'
CC= CXX= module_all riscv-pk --prefix="${RISCV}" --host=riscv${XLEN}-unknown-elf --with-arch=rv${XLEN}gc_zifencei_zicsr

echo '==>  Installing RISC-V tests'
module_prepare riscv-tests
pushd "${SRCDIR}/riscv-tests"
if [ -f .patched ]; then
    echo 'patched'
else
    echo starting patch
    cat <<EOF | git apply && touch .patched
diff --git a/benchmarks/Makefile b/benchmarks/Makefile
index d38f8af..8d2d875 100644
--- a/benchmarks/Makefile
+++ b/benchmarks/Makefile
@@ -41,7 +41,6 @@ bmarks = \\
 	pmp \\
 	vec-memcpy \\
 	vec-daxpy \\
-	vec-sgemm \\
 	vec-strcmp \\

 #--------------------------------------------------------------------

EOF
fi
popd
module_all riscv-tests --prefix="${RISCV}/riscv${XLEN}-unknown-elf" --with-xlen=${XLEN}

echo '==> Installing espresso logic minimizer'
(
    cd $RDIR
    git submodule update --init --checkout generators/constellation
    cd generators/constellation
    scripts/install-espresso.sh $RISCV
)

# Common tools (not in any particular toolchain dir)

echo '==>  Installing libgloss'
SRCDIR="$RDIR/toolchains" module_prepare libgloss
pushd "$RDIR/toolchains/libgloss"
if [ -f .patched ]; then
    echo "libgloss: already patched"
else
    cat << EOF | git apply && touch .patched
diff --git a/Makefile.in b/Makefile.in
index 78dc947..2ac75bf 100644
--- a/Makefile.in
+++ b/Makefile.in
@@ -129,8 +129,9 @@ endef
 
 define libgloss_multilib
 \$(eval arch := \$(patsubst %/,%,\$(dir \$(1))))
+\$(eval march := \$(if \$(findstring _zicsr, \$(arch)), \$(arch), \$(arch)_zicsr))
 \$(eval abi := \$(notdir \$(1)))
-\$(call libgloss,\$(1),_\$(arch)_\$(abi),-march=\$(arch) -mabi=\$(abi))
+\$(call libgloss,\$(1),_\$(arch)_\$(abi),-march=\$(march) -mabi=\$(abi))
 endef
 
 \$(eval \$(call libgloss))

EOF
fi
popd
CC= CXX= SRCDIR="$RDIR/toolchains" module_all libgloss --prefix="${RISCV}/riscv${XLEN}-unknown-elf" --host=riscv${XLEN}-unknown-elf

cd $RDIR
if [ $TOOLCHAIN == "riscv-tools" ]; then
    echo '==> Installing gemmini spike extensions'
    git submodule update --init generators/gemmini
    cd generators/gemmini
    git submodule update --init software/libgemmini
    make -C $RDIR/generators/gemmini/software/libgemmini install
fi

echo '==>  Installing DRAMSim2 Shared Library'
cd $RDIR
git submodule update --init tools/DRAMSim2
cd tools/DRAMSim2
make clean
make libdramsim.so
cp libdramsim.so $RISCV/lib/

echo '==>  Installing uart_tsi bringup utility'
cd $RDIR
git submodule update --init generators/testchipip
cd generators/testchipip/uart_tsi
make
cp uart_tsi $RISCV/bin

echo '==>  Installing spike-devices'
cd $RDIR
git submodule update --init toolchains/riscv-tools/riscv-spike-devices
cd toolchains/riscv-tools/riscv-spike-devices
make install

echo "Extra Toolchain Utilities/Tests Build Complete!"
