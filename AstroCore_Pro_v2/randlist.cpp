// AstroCore Pro v2 - the random list
// Personality mode, Random sound, CH3 single click and the animation "random" block pick from
// every MP3 on the card (main folder + 2 folder levels, like the file manager), except the files
// listed in /random_skip.txt (marked on the web page) and the startup and mode-change sounds.
// Built in the web task or setup (rebuildRandom); picked from the control loop (pickRandomPath).
#include "astrocore.h"
#include <FS.h>
#include <vector>
#include <atomic>
#include <mutex>

namespace audio {
namespace {
std::mutex rMx;
// Paths are packed into one buffer to keep RAM use small (about 30 bytes per sound).
std::vector<char> rPool;                 // "path\0path\0..."
std::vector<uint32_t> rOff;              // start of each path in rPool
std::vector<uint16_t> rBag;              // shuffled indices into rOff
size_t rBagPos = 0;
int rLast = -1;
std::atomic<bool> rBagStale{true};
const size_t R_POOL_MAX = 24576;         // ~800 sounds of average length
const int R_MAX = 1500;
const int R_DEPTH = 2;

bool skippedPath(const std::vector<String> &skip, const String &p) {
  for (auto &s : skip) if (s.equalsIgnoreCase(p)) return true;
  return false;
}

void walkRandom(fs::FS &fs, const String &dirPath, int depth, const std::vector<String> &skip,
                std::vector<char> &pool, std::vector<uint32_t> &off, bool &full) {
  web::beat();
  File dir = fs.open(dirPath);
  if (!dir || !dir.isDirectory()) return;
  std::vector<String> subdirs;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    const char *nm = strrchr(f.name(), '/') ? strrchr(f.name(), '/') + 1 : f.name();
    if (!nm[0] || nm[0] == '.' || !strcasecmp(nm, "System Volume Information")) continue;
    String path = dirPath == "/" ? String("/") + nm : dirPath + "/" + nm;
    if (f.isDirectory()) { if (depth < R_DEPTH) subdirs.push_back(path); continue; }
    size_t L = strlen(nm);
    if (L < 5 || strcasecmp(nm + L - 4, ".mp3") != 0 || skippedPath(skip, path)) continue;
    if ((int)off.size() >= R_MAX || pool.size() + path.length() + 1 > R_POOL_MAX) { full = true; continue; }
    off.push_back(pool.size());
    pool.insert(pool.end(), path.c_str(), path.c_str() + path.length() + 1);
  }
  dir.close();
  for (auto &d : subdirs) walkRandom(fs, d, depth + 1, skip, pool, off, full);
}

}  // namespace

void rebuildRandom(fs::FS *fs) {
  std::vector<char> pool; std::vector<uint32_t> off; bool full = false;
  if (fs) {
    std::vector<String> skip;
    sdfiles::readSkipList(*fs, skip);
    walkRandom(*fs, "/", 0, skip, pool, off, full);
    if (full) logf("Audio: random list is full; some sounds on the card are left out");
  }
  std::lock_guard<std::mutex> lk(rMx);
  rPool.swap(pool); rOff.swap(off);
  rBagStale = true;
}

int randomCount() { std::lock_guard<std::mutex> lk(rMx); return (int)rOff.size(); }

// Shuffle bag: every sound plays once before any repeats, never the same one twice in a row.
// The startup and mode-change sounds are never picked, wherever they are.
bool pickRandomPath(String *out) {
  std::lock_guard<std::mutex> lk(rMx);
  size_t n = rOff.size();
  if (!n) return false;
  if (rBagStale.exchange(false)) { rBag.clear(); rBagPos = 0; rLast = -1; }
  for (size_t tries = 0; tries < n + 2; tries++) {
    if (rBagPos >= rBag.size()) {
      rBag.resize(n);
      for (size_t i = 0; i < n; i++) rBag[i] = (uint16_t)i;
      for (int i = (int)n - 1; i > 0; i--) std::swap(rBag[i], rBag[esp_random() % (i + 1)]);
      if (n > 1 && rBag[0] == rLast) std::swap(rBag[0], rBag[n - 1]);
      rBagPos = 0;
    }
    int ix = rBag[rBagPos++];
    const char *p = &rPool[rOff[ix]];
    if (!strcasecmp(p, S.startupSoundFile) || !strcasecmp(p, S.modeSoundFile) || (S.motionWakeSound && !strcasecmp(p, S.motionWakeSoundFile))) continue;
    rLast = ix;
    *out = p;
    return true;
  }
  return false;
}

}  // namespace audio
