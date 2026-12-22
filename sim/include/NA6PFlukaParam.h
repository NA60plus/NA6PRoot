// NA6PCCopyright

#ifndef NA6P_FLUKA_PARAMS_H_
#define NA6P_FLUKA_PARAMS_H_

#include "ConfigurableParam.h"
#include "ConfigurableParamHelper.h"

// settings for the FLUKA transport engine (used only with na6psim --engine TFluka)

struct NA6PFlukaParam : public na6p::conf::ConfigurableParamHelper<NA6PFlukaParam> {
  std::string coreInputFile = "$(NA6PROOT_ROOT)/share/data/coreFlukaVmc.inp"; // template of FLUKA core input, copied to work dir
  std::string workDir = "";                                                   // FLUKA working directory, if empty: <output_dir>/fluka_run, otherwise <workDir>/fluka_run_<pid>
  std::string scoringFile = "";                                               // optional user scoring input file (activation studies)
  bool lowNeutron = false;                                                    // low energy neutron transport
  bool activationSimulation = false;                                          // activation studies (requires scoringFile)
  bool userStepping = true;                                                   // call user stepping (hits) in activation mode
  float activationHadronCut = 0.003;                                          // hadron kinetic energy cut for activation studies
  float decayerTau0Max = 10.;                                                 // external (Pythia8) decayer does not decay daughters with c*tau0 > this value [mm], leaving them to FLUKA

  NA6PParamDef(NA6PFlukaParam, "fluka");
};

#endif
