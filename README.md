# NA6PRoot framework

## Scope

NA6P framework for detector geometry definition, VMC-based simulation (and simulated data export for external packages) and reconstruction.
It can be installed in two ways:

1. Using Alice aliBuild software build, either reusing already preinstalled (with the same aliBuild, during e.g. O2 installation) packages it depends on
or installing obligatory packages from scracth.

2. Manually, building with the CMake on top of existing O2 installation.


## Installation with aliBuild

The recipe at `$NA6PRootSrc/alidist/na6proot.sh` builds NA6PRoot
with the dependency recipes from [alisw/alidist](https://github.com/alisw/alidist).
O2 and O2PDPSuite are not dependencies. Pythia8 is mandatory (its alidist package
is named `pythia`). The recipe uses the `o2` defaults for C++20 and VMC support,
and builds NA6PRoot with Geant4 UI/visualisation disabled and without requiring
FLUKA. FLUKA needs separately accessible packages and is outside this recipe;
it is loaded at runtime when `na6psim --engine TFluka` is used (see [sim/README.md](sim/README.md)).
To install NA6PRoot together with FLUKA, use the `NA6PRoot-FLUKA` meta-package,
see [Installation with FLUKA](#installation-with-fluka).

Install aliBuild and the host prerequisites following the
[aliBuild instructions](https://alisw.github.io/alibuild/quick.html).
Use a fresh shell without an O2PDPSuite environment loaded. The following
variables define the paths; existing values are preserved. Run from your chosen
workspace directory, or set `NA6P_WORKSPACE` beforehand:

```bash
export NA6P_WORKSPACE="${NA6P_WORKSPACE:-$PWD}"
export ALIBUILD_WORK_DIR="${ALIBUILD_WORK_DIR:-$NA6P_WORKSPACE/sw}"
export ALIBUILD_CONFIG_DIR="${ALIBUILD_CONFIG_DIR:-$NA6P_WORKSPACE/alidist}"
export NA6PRootSrc="${NA6PRootSrc:-$NA6P_WORKSPACE/NA6PRoot}"
export NA6PRUNDIR="${NA6PRUNDIR:-$NA6P_WORKSPACE/na6p-smoke}"
```

Use absolute paths for these variables. For a new workspace, clone the recipes
and sources into the configured locations:

```bash
mkdir -p "$NA6P_WORKSPACE"
git clone https://github.com/alisw/alidist.git "$ALIBUILD_CONFIG_DIR"
git clone https://github.com/NA60plus/NA6PRoot.git "$NA6PRootSrc"
```

For an existing workspace, use its existing `alidist` and NA6PRoot checkouts
instead, setting the variables above to their locations. The NA6PRoot checkout
must contain the recipe introduced here. For development builds, keep the
checkout named `NA6PRoot` directly inside `NA6P_WORKSPACE`:

```bash
export BITS_PATH="$NA6PRootSrc/alidist${BITS_PATH:+:$BITS_PATH}"

aliBuild build NA6PRoot --defaults o2 -C "$NA6P_WORKSPACE" \
  -c "$ALIBUILD_CONFIG_DIR" -w "$ALIBUILD_WORK_DIR" -j 5
alienv enter NA6PRoot/latest
```

`BITS_PATH` supplies the NA6PRoot recipe first; other recipes fall back to
`ALIBUILD_CONFIG_DIR`. The `-C` option selects the workspace and lets aliBuild
recognise `NA6PRoot/` as a development checkout
and build its local sources. Without a local checkout, the recipe fetches its
`main` branch; pin `tag` to a release tag or commit for a reproducible release.

aliBuild resolves the dependency chain and reuses matching installed packages
or available binary packages, otherwise building the missing packages. To reuse
packages from an existing O2 installation, set `ALIBUILD_WORK_DIR` to that
installation's `sw` directory and use its compatible `alidist` revision,
architecture and defaults. Merely loading O2PDPSuite does not ensure reuse.
Do not run concurrent builds against the same work directory.

The generated module loads runtime dependencies and sets `NA6PROOT_ROOT`,
`PATH`, `LD_LIBRARY_PATH`, `ROOT_INCLUDE_PATH` and `CMAKE_PREFIX_PATH`.
There is no need to source NA6PRoot's `init.sh` after `alienv enter`.
Geant4 runtime data paths are supplied by its dependency environment.

After the build, a small simulation can be run in a separate directory:

```bash
mkdir -p "$NA6PRUNDIR"
cd "$NA6PRUNDIR"
na6psim -n 5 -g "$NA6PROOT_ROOT/share/test/genbox.C+"
```

This recipe is newly prepared; a complete aliBuild build and runtime validation
are still pending. See the [validation checklist](alidist/README.md).

### Compact example: reuse an existing O2 installation

Run from any directory in a fresh shell. This example assumes O2 is installed
in `$HOME/alice/sw`, its recipes are in `$HOME/alice/alidist`, and the NA6PRoot
workspace is `$HOME/na6p`. Adjust these explicit paths if your layout differs.
Keep the alidist revision used for O2 and wait for any build using that work
directory to finish. Skip the clone command if the NA6PRoot checkout exists.

```bash
export ALIBUILD_WORK_DIR="$HOME/alice/sw"
export ALIBUILD_CONFIG_DIR="$HOME/alice/alidist"
export NA6P_WORKSPACE="$HOME/na6p"
export NA6PRootSrc="$NA6P_WORKSPACE/NA6PRoot"
export NA6PRUNDIR="$NA6P_WORKSPACE/na6p-smoke"
mkdir -p "$NA6P_WORKSPACE"
git clone https://github.com/NA60plus/NA6PRoot.git "$NA6PRootSrc"
export BITS_PATH="$NA6PRootSrc/alidist${BITS_PATH:+:$BITS_PATH}"
aliBuild build NA6PRoot --defaults o2 -C "$NA6P_WORKSPACE" -c "$ALIBUILD_CONFIG_DIR" -w "$ALIBUILD_WORK_DIR" -j 5
alienv enter NA6PRoot/latest
```

Note that the installation will appear in the $ALIBUILD_WORK_DIR.

### Compact example: install from scratch

With aliBuild and host prerequisites installed, run from a new, empty workspace
directory in a fresh shell. This example explicitly selects a new work directory
and recipe overlay, independently of any existing O2 installation.

```bash
export NA6P_WORKSPACE="$PWD"
export ALIBUILD_WORK_DIR="$NA6P_WORKSPACE/sw"
export ALIBUILD_CONFIG_DIR="$NA6P_WORKSPACE/alidist"
export NA6PRootSrc="$NA6P_WORKSPACE/NA6PRoot"
export NA6PRUNDIR="$NA6P_WORKSPACE/na6p-smoke"
git clone https://github.com/alisw/alidist.git "$ALIBUILD_CONFIG_DIR"
git clone https://github.com/NA60plus/NA6PRoot.git "$NA6PRootSrc"
export BITS_PATH="$NA6PRootSrc/alidist"
aliBuild build NA6PRoot --defaults o2 -C "$NA6P_WORKSPACE" -c "$ALIBUILD_CONFIG_DIR" -w "$ALIBUILD_WORK_DIR" -j 5
alienv enter NA6PRoot/latest
```

Both examples require `$NA6PRootSrc/alidist/na6proot.sh` to be present in the
checkout. Missing dependencies are installed automatically; existing packages
are reused when their aliBuild configuration matches. Each `export` above is
a separate command, with no trailing backslash.

### Installation with FLUKA

> **Current status:** the build requires read access to the private CERN GitLab
> repositories `ALICEDevOps/FLUKA` and `ALICEPrivateExternals/FLUKA_VMC`
> (see below). With FLUKA 4-5.1 the `--engine TFluka` simulation has been
> run successfully with the box generator (hits and digits produced,
> reproducible with a fixed seed). It is not yet validated physics-wise
> against Geant4.

The FLUKA transport engine (`na6psim --engine TFluka`) is optional and is not a
dependency of the `NA6PRoot` package: NA6PRoot never links FLUKA, it loads
`libflukavmc` at runtime. The meta-package recipe
`$NA6PRootSrc/alidist/na6proot-fluka.sh` (package `NA6PRoot-FLUKA`) builds
NA6PRoot together with the alidist `FLUKA` and `FLUKA_VMC` packages and provides
a module which loads all of them.

FLUKA is proprietary. NA6PRoot needs the ALICE version of FLUKA, adapted for use
with VMC, which the alidist `FLUKA` recipe fetches from
<https://gitlab.cern.ch/ALICEDevOps/FLUKA.git>; the `FLUKA_VMC` recipe fetches the
VMC interface from <https://gitlab.cern.ch/ALICEPrivateExternals/FLUKA_VMC.git>.
Both repositories are private: read access to them has to be requested from their
administrators (ALICE DevOps / ALICE simulation), and a FLUKA licence is
required. Building FLUKA also needs `gfortran`. Users without access keep building
the plain `NA6PRoot` package as described above.

aliBuild clones non-interactively, so the `https://gitlab.cern.ch/...` URLs of the
recipes fail unless git has stored credentials for gitlab.cern.ch. There are two
ways to provide the sources.

**Option A: let git use SSH.** With an SSH key registered in gitlab.cern.ch,
redirect the HTTPS URLs to SSH and check the access:

```bash
git config --global url."ssh://git@gitlab.cern.ch:7999/".insteadOf "https://gitlab.cern.ch/"
git ls-remote https://gitlab.cern.ch/ALICEDevOps/FLUKA.git | head -1
git ls-remote https://gitlab.cern.ch/ALICEPrivateExternals/FLUKA_VMC.git | head -1
```

Both commands must print a commit hash; "project could not be found or you don't
have permission" means that access to this repository has to be requested first.

**Option B: clone the sources manually into `$NA6P_WORKSPACE`.** aliBuild builds
a package from a checkout named after the package in the directory given with
`-C` (development mode), instead of cloning it. Clone both repositories once,
interactively (git asks for your CERN credentials), at the tags used by the
alidist recipes:

```bash
FLUKA_TAG=$(sed -n 's/^tag: *"\{0,1\}\([^"]*\)"\{0,1\}/\1/p' "$ALIBUILD_CONFIG_DIR/fluka.sh")
FLUKA_VMC_TAG=$(sed -n 's/^tag: *"\{0,1\}\([^"]*\)"\{0,1\}/\1/p' "$ALIBUILD_CONFIG_DIR/fluka_vmc.sh")
echo "FLUKA: $FLUKA_TAG  FLUKA_VMC: $FLUKA_VMC_TAG"   # e.g. 4-5.1-vmc1 for both
cd "$NA6P_WORKSPACE"
git clone -b "$FLUKA_TAG" https://gitlab.cern.ch/ALICEDevOps/FLUKA.git FLUKA
git clone -b "$FLUKA_VMC_TAG" https://gitlab.cern.ch/ALICEPrivateExternals/FLUKA_VMC.git FLUKA_VMC
```

The directory names must be exactly `FLUKA` and `FLUKA_VMC`. aliBuild then builds
whatever is checked out there, without checking the recipe tag, so the packages
get versions like `FLUKA_VMC/<hash>-local1`. When alidist moves to a new tag,
update the checkouts with `git -C FLUKA fetch --tags && git -C FLUKA checkout <new tag>`
(and the same for `FLUKA_VMC`). Removing the two directories switches back to the
tagged sources of the recipes (which then require Option A).

With the same variables and `BITS_PATH` as above, build and enter the
meta-package instead of `NA6PRoot`:

```bash
export BITS_PATH="$NA6PRootSrc/alidist${BITS_PATH:+:$BITS_PATH}"
aliBuild build NA6PRoot-FLUKA --defaults o2 -C "$NA6P_WORKSPACE" -c "$ALIBUILD_CONFIG_DIR" -w "$ALIBUILD_WORK_DIR" -j 5
alienv enter NA6PRoot-FLUKA/latest
```

The meta-package uses the same `NA6PRoot` build (same defaults and hash) as the
plain installation: an already built NA6PRoot and its dependencies are reused,
only FLUKA, FLUKA_VMC and the meta-package itself are added. If FLUKA_VMC is
already installed in the work directory, the equivalent alternative is
`alienv enter NA6PRoot/latest FLUKA_VMC/latest`.

The FLUKA_VMC module sets `FLUKADATA` and puts `libflukavmc` in the library path,
which is all `na6psim` needs. A test run in a separate directory:

```bash
mkdir -p "$NA6PRUNDIR"
cd "$NA6PRUNDIR"
na6psim -e TFluka -n 5 -g "$NA6PROOT_ROOT/share/test/genbox.C+"
```

FLUKA runs in its own working directory, by default `fluka_run/` inside
`keyval.output_dir`; see [sim/README.md](sim/README.md) for FLUKA settings and
current limitations.

## Manual CMake installation

For a manual build, it is assumed that the needed third-party packages (see `find_package` directives in [dependencies/Dependencies.cmake](dependencies/Dependencies.cmake) for the list of these packages)
are installed e.g. via [O2](https://github.com/AliceO2Group/AliceO2). Set
`ALIBUILD_WORK_DIR` to the corresponding aliBuild work directory, and define
the path variables above for the source checkout and runtime directory.

After the installation of these packages some paths have to be initialized, e.g. by running (in case of installation via O2, bash shell is assumed)
```
export ALIBUILD_ARCH_PREFIX="$(aliBuild architecture)"
alienv load O2/latest
source "$ALIBUILD_WORK_DIR/$ALIBUILD_ARCH_PREFIX/O2/latest/etc/profile.d/init.sh"
```

Clone the sources if needed, then configure the build and installation paths:
```
git clone https://github.com/NA60plus/NA6PRoot.git "$NA6PRootSrc"
export NA6PBUILDDIR="${NA6PBUILDDIR:-$NA6PRootSrc/build}"
export NA6PINSTALLDIR="${NA6PINSTALLDIR:-$NA6PRootSrc/install}"
cmake -S "$NA6PRootSrc" -B "$NA6PBUILDDIR" \
  -DCMAKE_INSTALL_PREFIX="$NA6PINSTALLDIR"
cmake --build "$NA6PBUILDDIR" --parallel 5
cmake --install "$NA6PBUILDDIR"
```

To run some `NA6PRoot` executable, you need to initialize its paths (as well as those of the packages `NA6PRoot` depends on, see above),
which particularly sets the NA6PROOT_ROOT.

```
source "$NA6PINSTALLDIR/init.sh"
mkdir -p "$NA6PRUNDIR"
cd "$NA6PRUNDIR"
na6psim -n 5 -g "$NA6PROOT_ROOT/share/test/genbox.C+"
```


## Monte Carlo simulation: [sim module](sim)
<!-- doxy
* \subpage refSIM
/doxy -->

## Reconstruction: [rec module](rec)
<!-- doxy
* \subpage refREC
/doxy -->


