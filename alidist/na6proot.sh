package: NA6PRoot
version: "%(short_hash)s"
tag: main
source: https://github.com/NA60plus/NA6PRoot.git
valid_defaults:
  - o2
requires:
  - ROOT
  - GEANT4
  - VMC
  - GEANT4_VMC
  - vgm
  - HepMC3
  - FairLogger
  - fmt
  - boost
  - hdf5
  - pythia
build_requires:
  - CMake
  - ninja
  - alibuild-recipe-tools
  - "GCC-Toolchain:(?!osx.*)"
prepend_path:
  ROOT_INCLUDE_PATH: "$NA6PROOT_ROOT/include"
  CMAKE_PREFIX_PATH: "$NA6PROOT_ROOT"
---
#!/bin/bash -e

# Some dependencies do not publish their prefix in CMAKE_PREFIX_PATH.
# Undefined roots are allowed when aliBuild selects a system package.
prefixes="${ROOT_ROOT:-};${GEANT4_ROOT:-};${VMC_ROOT:-};${GEANT4_VMC_ROOT:-};${VGM_ROOT:-};${HEPMC3_ROOT:-};${FAIRLOGGER_ROOT:-};${FMT_ROOT:-};${BOOST_ROOT:-};${HDF5_ROOT:-};${PYTHIA_ROOT:-}"
prefixes="${prefixes}${CMAKE_PREFIX_PATH:+;${CMAKE_PREFIX_PATH//:/;}}"

cmake_args=(
  -G Ninja
  -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-RelWithDebInfo}"
  -DCMAKE_INSTALL_PREFIX="$INSTALLROOT"
  -DCMAKE_PREFIX_PATH="$prefixes"
  -DWITH_GEANT4_UIVIS=OFF
  -DWITH_FLUKA=OFF
)
[[ ! ${C_COMPILER:-} ]] || cmake_args+=(-DCMAKE_C_COMPILER="$C_COMPILER")
[[ ! ${CXX_COMPILER:-} ]] || cmake_args+=(-DCMAKE_CXX_COMPILER="$CXX_COMPILER")

cmake "$SOURCEDIR" "${cmake_args[@]}"
cmake --build . --parallel "${JOBS:-1}"
cmake --install .

mkdir -p "$INSTALLROOT/etc/modulefiles"
alibuild-generate-module --bin --lib --cmake --root > "$INSTALLROOT/etc/modulefiles/$PKGNAME"
cat >> "$INSTALLROOT/etc/modulefiles/$PKGNAME" <<'EOF'
setenv NA6PROOT_ROOT $PKG_ROOT
EOF
