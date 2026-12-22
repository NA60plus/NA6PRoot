# NA6PRoot recipe overlay

See the top-level [installation instructions](../README.md#installation-with-alibuild)
for `BITS_PATH` setup and build commands. This directory supplies the
NA6PRoot recipe and the `NA6PRoot-FLUKA` meta-package (`na6proot-fluka.sh`,
NA6PRoot plus `FLUKA_VMC`, see
[Installation with FLUKA](../README.md#installation-with-fluka)); upstream
dependency recipes remain in alisw/alidist.

## Dependency choices

The recipe declares the packages found by NA6PRoot's CMake configuration,
including Pythia8 (`pythia`), and the build tools. It does not depend on O2,
FairRoot or O2PDPSuite. `o2` defaults enable VMC and use C++20. Direct dependencies
are declared even when they are also transitive dependencies.

FLUKA is not a build dependency: `na6psim --engine TFluka` loads FLUKA_VMC at
runtime (see [sim/README.md](../sim/README.md)). The standard recipe does not
install FLUKA or its private VMC backend.

The installed top-level `init.sh` determines its prefix from its own location,
so it can also be sourced after aliBuild stages or relocates the installation.
Runtime dependency activation is handled by the generated module and aliBuild's
dependency profiles, not by that standalone script.

## Validation still required

Preparation checks passed: aliBuild parsed the recipe and resolved its overlay
through `BITS_PATH`; static traversal of the local alidist recipes found 56
packages including `pythia`, without O2 or FLUKA. Package probes were stubbed,
so this did not run compiler checks or validate host prerequisites. The recipe's
shell syntax and repeat sourcing of `init.sh` from a prefix containing spaces
were also checked, using a stub for `geant4-config`. No build was configured or
executed.

Run these checks when no other build is using the selected work directory:

1. Resolve the graph with
   `aliBuild deps NA6PRoot --defaults o2 -c "$ALIBUILD_CONFIG_DIR" --output "$NA6P_WORKSPACE/na6proot-deps.dot"`
   and confirm that Pythia8 is included and O2/FLUKA are absent.
2. Build in an existing compatible O2 work directory. Inspect aliBuild's
   dependency reuse and check that NA6PRoot compiles and installs its executables,
   libraries, headers, ROOT dictionaries and data.
3. Repeat with an empty, separate work directory, without loading O2PDPSuite.
   Confirm automatic installation of the dependency chain.
4. Enter `NA6PRoot/latest` in a fresh shell. Check `NA6PROOT_ROOT`, Geant4 data
   paths and ROOT dictionary loading, then run the documented box simulation
   and the reconstruction workflow in [rec/README.md](../rec/README.md).
5. Check an installation relocated by aliBuild: module activation and the
   installed `init.sh` must reference the relocated prefix. Check both executable
   library resolution and ROOT dictionary loading.
6. Without FLUKA in the environment, `na6psim --engine TFluka` must stop with
   a clear message that FLUKA_VMC / `FLUKADATA` is not available.

These are integration checks, not guarantees established by static recipe
validation. No dependency versions are overridden by this overlay; retain the
upstream alidist revision used for validation when publishing a release.
