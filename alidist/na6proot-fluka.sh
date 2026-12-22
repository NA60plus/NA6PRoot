package: NA6PRoot-FLUKA
version: v1.0
valid_defaults:
  - o2
requires:
  - NA6PRoot
  - FLUKA_VMC
---
#!/bin/bash -e

# Meta-package: NA6PRoot plus the FLUKA transport engine (FLUKA_VMC), so that
# na6psim --engine TFluka works after "alienv enter NA6PRoot-FLUKA/latest".
# NA6PRoot itself does not depend on FLUKA (libflukavmc is loaded at runtime).
# FLUKA and FLUKA_VMC sources are private: building this package needs access
# to their CERN GitLab repositories (FLUKA licence).
# Modelled on alidist/simulation.sh: the modulefile loads all dependencies.

MODULEFILE_REQUIRES=""
for PKG in $REQUIRES; do
  [[ $PKG != defaults* ]] || continue
  PKG_UP=$(echo $PKG|tr '[:lower:]' '[:upper:]'|tr '-' '_')
  MODULEFILE_REQUIRES="$MODULEFILE_REQUIRES $PKG/$(eval echo \$${PKG_UP}_VERSION-\$${PKG_UP}_REVISION)"
done
MODULEFILE_REQUIRES=$(echo $MODULEFILE_REQUIRES)

# Modulefile
MODULEDIR="$INSTALLROOT/etc/modulefiles"
MODULEFILE="$MODULEDIR/$PKGNAME"
mkdir -p "$MODULEDIR"
cat > "$MODULEFILE" <<EoF
#%Module1.0
proc ModulesHelp { } {
  global version
  puts stderr "Modulefile for $PKGNAME $PKGVERSION-@@PKGREVISION@$PKGHASH@@"
}
set version $PKGVERSION-@@PKGREVISION@$PKGHASH@@
module-whatis "Modulefile for $PKGNAME $PKGVERSION-@@PKGREVISION@$PKGHASH@@"
# Dependencies
module load BASE/1.0 $MODULEFILE_REQUIRES
# Our environment
set NA6PROOT_FLUKA_ROOT \$::env(BASEDIR)/$PKGNAME/\$version
setenv NA6PROOT_FLUKA_ROOT \$NA6PROOT_FLUKA_ROOT
EoF
