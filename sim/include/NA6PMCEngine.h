// NA6PCCopyright

#ifndef NA6P_MCENGINE_H_
#define NA6P_MCENGINE_H_

// Transport engine selection and engine-specific setup.
// FLUKA (TFluka from FLUKA_VMC) is never linked: it is loaded at runtime, so a build without FLUKA
// can still use it once libflukavmc and $FLUKADATA are available in the environment.

#include <string>
#include <TVirtualMCDecayer.h>
#include <memory>

class TVirtualMC;
class TClonesArray;
class TLorentzVector;
namespace Pythia8
{
class Pythia;
}

namespace na6p::mcengine
{

enum class MCEngine { Geant4,
                      Fluka };

MCEngine parseEngine(const std::string& name); // accepts TGeant4|Geant4|G4 and TFluka|Fluka (case-insensitive), fatal otherwise
const char* engineName(MCEngine e);
bool isFluka(); // is the currently instantiated VMC engine TFluka?

/// apply forced decay modes via TVirtualMC::SetDecayMode (engines with internal decayer, i.e. Geant4)
void applyForcedDecaysVMC();

/// create FLUKA working directory (links to $FLUKADATA files, private random seed file, copy of the core input
/// with a RANDOMIZ card derived from seed), return its absolute path
std::string prepareFlukaWorkDir(const std::string& outputDir, long seed);

/// load libflukavmc, create TFluka configured from NA6PFlukaParam and attach the Pythia8 external decayer.
/// Must be called from within the FLUKA working directory.
TVirtualMC* createFluka(long seed);

/// report the RANDOMIZ card(s) of the FLUKA input files in the current directory (to verify per-job seeding)
void reportFlukaSeed();

/// External decayer for engines without built-in decays of heavy flavour (FLUKA).
/// Owns its own Pythia8 instance (TPythia8 is a singleton and may be used by generators).
/// Applies the same forced decay modes as applyForcedDecaysVMC().
class NA6PPythia8Decayer : public TVirtualMCDecayer
{
 public:
  NA6PPythia8Decayer(long seed, float tau0Max);
  ~NA6PPythia8Decayer() override;

  void Init() override {}
  void Decay(Int_t pdg, TLorentzVector* p) override;
  Int_t ImportParticles(TClonesArray* particles) override;
  void SetForceDecay(Int_t) override {}
  void ForceDecay() override {}
  Float_t GetPartialBranchingRatio(Int_t) override { return 0.f; }
  Float_t GetLifetime(Int_t pdg) override;
  void ReadDecayTable() override {}

 private:
  std::unique_ptr<Pythia8::Pythia> mPythia;
};

} // namespace na6p::mcengine

#endif
