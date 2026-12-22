// NA6PCCopyright

#include "NA6PMCEngine.h"
#include "NA6PFlukaParam.h"
#include <Pythia8/Pythia.h>
#include <TVirtualMC.h>
#include <TClonesArray.h>
#include <TParticle.h>
#include <TLorentzVector.h>
#include <TSystem.h>
#include <TInterpreter.h>
#include <TClass.h>
#include <fairlogger/Logger.h>
#include <fmt/format.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unistd.h>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace na6p::mcengine
{

namespace
{
// Forced decay modes, defined for the particle; the antiparticle (if any) gets the charge-conjugated modes.
// Used both by the VMC SetDecayMode interface (Geant4) and by the Pythia8 external decayer (FLUKA).
constexpr int MaxModes = 6, MaxProducts = 3; // VMC SetDecayMode limits

struct DecayMode {
  float br;                          // in %
  std::array<int, MaxProducts> prod; // 0-padded
};

struct ForcedDecay {
  int pdg;
  bool selfConjugate;
  int nModes;
  std::array<DecayMode, 2> modes;
};

constexpr std::array<ForcedDecay, 7> ForcedDecays{{
  {421, false, 1, {{{100.f, {-321, 211, 0}}}}},                       // D0 -> K- pi+
  {411, false, 1, {{{100.f, {-321, 211, 211}}}}},                     // D+ -> K- pi+ pi+
  {431, false, 2, {{{90.f, {333, 211, 0}}, {10.f, {-313, 321, 0}}}}}, // Ds+ -> phi pi+ (90%), K*0bar K+ (10%)
  {313, false, 1, {{{100.f, {321, -211, 0}}}}},                       // K*0 -> K+ pi-
  {333, true, 1, {{{100.f, {321, -321, 0}}}}},                        // phi -> K+ K-
  {4122, false, 1, {{{100.f, {-321, 2212, 211}}}}},                   // Lc+ -> K- p pi+
  {443, true, 1, {{{100.f, {13, -13, 0}}}}},                          // J/psi -> mu- mu+
}};

constexpr bool isSelfConjugate(int pdg)
{
  for (const auto& fd : ForcedDecays) {
    if (fd.pdg == pdg) {
      return fd.selfConjugate;
    }
  }
  constexpr std::array<int, 9> selfConj{22, 23, 111, 113, 221, 223, 331, 100443, 553};
  return std::find(selfConj.begin(), selfConj.end(), pdg) != selfConj.end();
}

constexpr int conjugate(int pdg) { return (pdg == 0 || isSelfConjugate(pdg)) ? pdg : -pdg; }

void setDecayModeVMC(const ForcedDecay& fd, bool anti)
{
  float br[MaxModes] = {0.f};
  int mode[MaxModes][MaxProducts] = {{0}};
  for (int im = 0; im < fd.nModes; im++) {
    br[im] = fd.modes[im].br;
    for (int ip = 0; ip < MaxProducts; ip++) {
      mode[im][ip] = anti ? conjugate(fd.modes[im].prod[ip]) : fd.modes[im].prod[ip];
    }
  }
  TVirtualMC::GetMC()->SetDecayMode(anti ? -fd.pdg : fd.pdg, br, mode);
}

std::string lower(std::string s)
{
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
  return s;
}

std::string expandPath(const std::string& p)
{
  std::string s = p;
  if (s.empty()) {
    return s;
  }
  char* e = gSystem->ExpandPathName(s.c_str());
  if (e) {
    s = e;
    delete[] e;
  }
  return s;
}
} // namespace

MCEngine parseEngine(const std::string& name)
{
  auto n = lower(name);
  if (n == "tgeant4" || n == "geant4" || n == "g4") {
    return MCEngine::Geant4;
  }
  if (n == "tfluka" || n == "fluka") {
    return MCEngine::Fluka;
  }
  LOGP(fatal, "Unknown transport engine {}, supported: TGeant4, TFluka", name);
  return MCEngine::Geant4;
}

const char* engineName(MCEngine e)
{
  return e == MCEngine::Fluka ? "TFluka" : "TGeant4";
}

bool isFluka()
{
  auto mc = TVirtualMC::GetMC();
  return mc && (std::string(mc->GetName()) == "TFluka" || mc->IsA()->InheritsFrom("TFluka"));
}

void applyForcedDecaysVMC()
{
  for (const auto& fd : ForcedDecays) {
    setDecayModeVMC(fd, false);
    if (!fd.selfConjugate) {
      setDecayModeVMC(fd, true);
    }
  }
}

std::string prepareFlukaWorkDir(const std::string& outputDir, long seed)
{
  const auto& par = NA6PFlukaParam::Instance();
  const char* flukaData = std::getenv("FLUKADATA");
  if (!flukaData || !*flukaData) {
    LOGP(fatal, "FLUKADATA is not set: load FLUKA_VMC (FLUKA) in the environment to use the TFluka engine");
  }
  // default: <output_dir>/fluka_run, unique per job since every job (na6psim_parallel worker) has its own output_dir.
  // An explicit fluka.workDir may be shared by concurrent jobs: use it as a parent of a per-process subdirectory.
  fs::path wdir = par.workDir.empty() ? fs::path(outputDir.empty() ? "." : outputDir) / "fluka_run"
                                      : fs::path(expandPath(par.workDir)) / fmt::format("fluka_run_{}", ::getpid());
  wdir = fs::absolute(wdir).lexically_normal();
  std::error_code ec;
  fs::create_directories(wdir, ec);
  if (ec) {
    LOGP(fatal, "Failed to create FLUKA working directory {}: {}", wdir.string(), ec.message());
  }
  auto link = [&wdir](const fs::path& target, const std::string& name) {
    auto lnk = wdir / name;
    std::error_code ecl;
    if (fs::exists(fs::symlink_status(lnk, ecl))) {
      fs::remove_all(lnk, ecl); // replace stale entry (link or regular file/dir left by a previous run), links are not followed
    }
    fs::create_symlink(target, lnk, ecl);
    if (ecl) {
      LOGP(fatal, "Failed to create link {} -> {}: {}", lnk.string(), target.string(), ecl.message());
    }
  };
  // inputs generated by TFluka in a previous run must not be mistaken for the current ones
  for (const auto* f : {"FlukaVmc.inp", "flukaMat.inp"}) {
    fs::remove(wdir / f, ec);
  }
  // data files needed by FLUKA, same set as in O2 FlukaConfig except random.dat (see below)
  constexpr std::array<const char*, 11> dataFiles{"neuxsc.bin", "elasct.bin", "gxsect.bin", "nuclear.bin", "sigmapi.bin", "brems_fin.bin",
                                                  "cohff.bin", "fluodt.dat", "dnr.dat", "nunstab.data", "neutron"};
  for (const auto* f : dataFiles) {
    fs::path src = fs::path(flukaData) / f;
    if (!fs::exists(src)) {
      LOGP(warn, "FLUKA data file {} is missing", src.string());
      continue;
    }
    link(src, f);
  }
  // Random seeds: FLUKA reads them from unit 1 at START. The OPEN card of the core input connecting unit 1 is not
  // sufficient, since the DPMJET initialisation (enabled for ions) re-uses and closes unit 1 before; hence also
  // fort.1 is provided, as rfluka does. When the RANDOMIZ seed does not match the file, FLUKA rewrites unit 1:
  // use a private copy of random.dat, never a link to $FLUKADATA.
  {
    fs::path src = fs::path(flukaData) / "random.dat";
    auto dst = wdir / "random.dat";
    fs::remove(dst, ec);
    fs::copy_file(src, dst, ec);
    if (ec) {
      LOGP(fatal, "Failed to copy {} to {}: {}", src.string(), dst.string(), ec.message());
    }
    link("random.dat", "fort.1");
  }
  // meaningful names for the FLUKA output streams
  link("fluka.out", "fort.11");
  link("fluka.err", "fort.15");
  // per-job copy of the core input (not a link, so that each job owns its input)
  auto core = expandPath(par.coreInputFile);
  if (core.empty() || !fs::exists(core)) {
    LOGP(fatal, "FLUKA core input file {} does not exist", par.coreInputFile);
  }
  auto coreDst = wdir / "coreFlukaVmc.inp";
  // copy the core input, adding a RANDOMIZ card with the job seed before START unless the user input has one
  // (TFluka does not write it). FLUKA uses seed%1e5 and (seed/1e5)%21401; keep it < 1e8 to fit the 10-column field
  std::ifstream coreIn(core);
  std::vector<std::string> lines;
  bool hasRandomiz = false;
  for (std::string line; std::getline(coreIn, line);) {
    hasRandomiz |= line.compare(0, 8, "RANDOMIZ") == 0;
    lines.push_back(line);
  }
  if (lines.empty()) {
    LOGP(fatal, "Failed to read FLUKA core input file {}", core);
  }
  std::ofstream coreOut(coreDst, std::ios::trunc);
  for (const auto& line : lines) {
    if (!hasRandomiz && line.compare(0, 5, "START") == 0) {
      coreOut << fmt::format("{:<10}{:>10.1f}{:>10.1f}\n", "RANDOMIZ", 1., double(std::abs(seed) % 99999999 + 1));
      hasRandomiz = true;
    }
    coreOut << line << '\n';
  }
  if (!coreOut) {
    LOGP(fatal, "Failed to write {}", coreDst.string());
  }
  LOGP(info, "Prepared FLUKA working directory {}", wdir.string());
  return wdir.string();
}

TVirtualMC* createFluka(long seed)
{
  auto status = gSystem->Load("libflukavmc");
  if (status < 0 || !TClass::GetClass("TFluka")) {
    LOGP(fatal, "FLUKA is not available in the runtime environment (gSystem->Load(\"libflukavmc\") returned {}): load FLUKA_VMC in the environment", status);
  }
  const auto& par = NA6PFlukaParam::Instance();
  TInterpreter::EErrorCode err = TInterpreter::kNoError;
  auto ptr = gInterpreter->ProcessLine("new TFluka(\"C++ Interface to Fluka\", 0);", &err);
  auto fluka = reinterpret_cast<TVirtualMC*>(ptr);
  if (err != TInterpreter::kNoError || !fluka) {
    LOGP(fatal, "Failed to instantiate TFluka, interpreter error {}", int(err));
  }
  auto call = [fluka](const std::string& method) {
    TInterpreter::EErrorCode errc = TInterpreter::kNoError;
    auto cmd = fmt::format("((TFluka*){})->{};", (void*)fluka, method);
    gInterpreter->ProcessLine(cmd.c_str(), &errc);
    if (errc != TInterpreter::kNoError) {
      LOGP(fatal, "Failed to execute {}", cmd);
    }
  };
  // same options as O2 FlukaRuntimeConfig.macro
  call(fmt::format("SetLowEnergyNeutronTransport({})", par.lowNeutron));
  if (!par.scoringFile.empty()) {
    auto sf = fs::absolute(expandPath(par.scoringFile)).string();
    call(fmt::format("SetActivationSimulation({}, {})", par.activationSimulation, par.activationHadronCut));
    call(fmt::format("SetUserScoringFileName(\"{}\")", sf));
    call("SetLowEnergyNeutronTransport(true)");
    call(fmt::format("SetUserStepping({})", par.userStepping));
  }
  // FLUKA does not know heavy flavour: decay them with Pythia8, applying the NA6P forced decay modes
  fluka->SetExternalDecayer(new NA6PPythia8Decayer(seed, par.decayerTau0Max));
  LOGP(info, "Created TFluka transport engine");
  return fluka;
}

void reportFlukaSeed()
{
  // only the input generated by TFluka for this job (from coreFlukaVmc.inp), which is the one FLUKA reads
  constexpr const char* flukaInput = "FlukaVmc.inp";
  std::ifstream in(flukaInput);
  if (!in) {
    LOGP(warn, "FLUKA input {} not found in {}", flukaInput, fs::current_path().string());
    return;
  }
  bool found = false;
  for (std::string line; std::getline(in, line);) {
    if (line.compare(0, 8, "RANDOMIZ") == 0) {
      LOGP(info, "FLUKA input {}: {}", flukaInput, line);
      found = true;
    }
  }
  if (!found) {
    LOGP(warn, "No RANDOMIZ card found in FLUKA input {}: FLUKA will use its default random sequence, identical for all jobs", flukaInput);
  }
}

//_______________________________________________________________________
namespace
{
// Pythia8 xmldoc directory as an absolute path: the decayer is created inside the FLUKA working directory
std::string pythia8XMLDir()
{
  if (const char* d = std::getenv("PYTHIA8DATA"); d && *d) {
    return d;
  }
  for (const char* root : {"PYTHIA_ROOT", "PYTHIA8_ROOT"}) {
    if (const char* r = std::getenv(root); r && *r) {
      auto dir = fs::path(r) / "share" / "Pythia8" / "xmldoc";
      if (fs::is_directory(dir)) {
        return dir.string();
      }
    }
  }
  LOGP(fatal, "Cannot locate Pythia8 xmldoc for the external decayer: set PYTHIA8DATA (or PYTHIA_ROOT)");
  return {};
}
} // namespace

NA6PPythia8Decayer::NA6PPythia8Decayer(long seed, float tau0Max) : mPythia(std::make_unique<Pythia8::Pythia>(pythia8XMLDir(), false))
{
  const long pySeed = std::abs(seed) % 900000000 + 1; // Pythia8 seed range 1..900000000, 0 would mean time-based seed
  auto& pd = mPythia->particleData;
  mPythia->readString("ProcessLevel:all = off"); // decays only
  mPythia->readString("Next:numberShowEvent = 0");
  mPythia->readString("Init:showChangedParticleData = off");
  mPythia->readString("Random:setSeed = on");
  mPythia->readString(fmt::format("Random:seed = {}", pySeed));
  for (const auto& fd : ForcedDecays) {
    for (int im = 0; im < fd.nModes; im++) {
      std::string prod;
      for (int p : fd.modes[im].prod) {
        if (p) {
          prod += fmt::format(" {}", p);
        }
      }
      // onMode bRatio meMode products; Pythia8 applies the charge-conjugate channels to the antiparticle
      mPythia->readString(fmt::format("{}:{} = 1 {} 0{}", fd.pdg, im ? "addChannel" : "oneChannel", fd.modes[im].br / 100.f, prod));
    }
  }
  if (!mPythia->init()) {
    LOGP(fatal, "Failed to initialize Pythia8 decayer");
  }
  // long-lived daughters are left to the transport engine
  int nStable = 0;
  for (auto it = pd.begin(); it != pd.end(); ++it) {
    auto& pde = it->second;
    if (pde && pde->tau0() > tau0Max && pde->mayDecay()) {
      pde->setMayDecay(false);
      nStable++;
    }
  }
  LOGP(info, "Initialized Pythia8 external decayer, seed {}, {} species with c*tau0 > {} mm are left to the transport", pySeed, nStable, tau0Max);
}

NA6PPythia8Decayer::~NA6PPythia8Decayer() = default;

void NA6PPythia8Decayer::Decay(Int_t pdg, TLorentzVector* p)
{
  auto& ev = mPythia->event;
  ev.clear();
  ev.append(pdg, 11, 0, 0, p->Px(), p->Py(), p->Pz(), p->E(), p->M());
  auto& pd = mPythia->particleData;
  bool mayDecay = pd.mayDecay(pdg);
  pd.mayDecay(pdg, true); // the engine asks explicitly for this decay
  mPythia->moreDecays();
  pd.mayDecay(pdg, mayDecay);
}

Int_t NA6PPythia8Decayer::ImportParticles(TClonesArray* particles)
{
  // same convention as TPythia8::ImportParticles(particles, "All"): positions in mm, time in mm/c
  if (!particles) {
    return 0;
  }
  const auto& ev = mPythia->event;
  TClonesArray& arr = *particles;
  arr.Clear();
  int ioff = (ev.size() && ev[0].id() == 90) ? -1 : 0, nparts = 0;
  for (int i = 0; i < ev.size(); i++) {
    const auto& pt = ev[i];
    if (pt.id() == 90) {
      continue;
    }
    new (arr[nparts++]) TParticle(pt.id(), pt.isFinal(), pt.mother1() + ioff, pt.mother2() + ioff, pt.daughter1() + ioff, pt.daughter2() + ioff,
                                  pt.px(), pt.py(), pt.pz(), pt.e(), pt.xProd(), pt.yProd(), pt.zProd(), pt.tProd());
  }
  return nparts;
}

Float_t NA6PPythia8Decayer::GetLifetime(Int_t pdg)
{
  return mPythia->particleData.tau0(pdg) * 3.3333e-12; // mm/c -> s
}

} // namespace na6p::mcengine
