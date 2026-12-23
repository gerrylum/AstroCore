// AstroCore Pro v2 - SD card file manager for the web page's "Sound files" card:
// list, upload (files or a whole folder), rename, delete MP3s and make folders,
// without taking the card out. Changes keep playback, favorites and the cue-sound
// settings in step. Used from the web task only.
#include "astrocore.h"
#include <FS.h>
#include <vector>
#include <algorithm>

namespace sdfiles {
namespace {

const int MAX_FILES = 1500;
const int MAX_DEPTH = 2;               // root + 2 folder levels, like the favorites picker
const size_t MAX_FILE_NAME = 100;
const size_t MAX_DIR_NAME = 40;

void jsonEsc(String &o, const String &s) {
  o += '"';
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  o += '"';
}

// The card's files, or an error if there's no card.
fs::FS *fsOrErr(String *err) {
  fs::FS *fs = storage::sounds();
  if (!fs) *err = "No SD card";
  return fs;
}

bool isMp3(const String &n) { return n.length() > 4 && n.substring(n.length() - 4).equalsIgnoreCase(".mp3"); }

String baseName(const String &p) { int s = p.lastIndexOf('/'); return s < 0 ? p : p.substring(s + 1); }
String dirOf(const String &p) { int s = p.lastIndexOf('/'); return s <= 0 ? String("/") : p.substring(0, s); }
String join(const String &dir, const String &name) { return dir == "/" ? "/" + name : dir + "/" + name; }

// A name FAT accepts and that is safe in a path: no slashes or reserved characters.
bool cleanName(String n, size_t maxLen, String *out) {
  n.trim();
  if (!n.length() || n.length() > maxLen || n[0] == '.' || n.endsWith(".") || n.endsWith(" ")) return false;
  for (size_t i = 0; i < n.length(); i++) {
    uint8_t c = (uint8_t)n[i];
    if (c < 0x20 || strchr("<>:\"/\\|?*", c)) return false;
  }
  *out = n;
  return true;
}

// "/" or a folder path up to MAX_DEPTH deep whose every name is valid.
bool validDirPath(const String &d) {
  if (d == "/") return true;
  if (!d.length() || d[0] != '/' || d.endsWith("/") || d.indexOf("..") >= 0) return false;
  int depth = 0, start = 1;
  for (int i = 1; i <= (int)d.length(); i++) {
    if (i == (int)d.length() || d[i] == '/') {
      String part, clean = d.substring(start, i);
      if (!cleanName(clean, MAX_DIR_NAME, &part) || part != clean) return false;
      depth++; start = i + 1;
    }
  }
  return depth <= MAX_DEPTH;
}

bool isDir(fs::FS &fs, const String &d) {
  if (d == "/") return true;
  File f = fs.open(d);
  bool ok = f && f.isDirectory();
  if (f) f.close();
  return ok;
}

// If this file is playing, stop it and wait for the audio task to close it.
void stopIfPlaying(const String &path) {
  if (!audio::nowPlayingPath().equalsIgnoreCase(path)) return;
  audio::stop();
  for (int i = 0; i < 60 && audio::nowPlayingPath().equalsIgnoreCase(path); i++) delay(10);
}

std::vector<String> walkSkip;            // filled by listJson for walk()
void walk(fs::FS &fs, const String &dirPath, int depth, String &files, String &dirs, int &count) {
  web::beat();
  File dir = fs.open(dirPath);
  if (!dir || !dir.isDirectory()) return;
  if (dirs.length() > 1) dirs += ',';
  jsonEsc(dirs, dirPath);
  std::vector<String> subdirs;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String name = baseName(f.name());
    if (!name.length() || name[0] == '.' || name.equalsIgnoreCase("System Volume Information")) continue;
    String path = join(dirPath, name);
    if (f.isDirectory()) { if (depth < MAX_DEPTH) subdirs.push_back(path); continue; }
    if (!isMp3(name) || count >= MAX_FILES) continue;
    if (count++) files += ',';
    files += "{\"p\":"; jsonEsc(files, path);
    files += ",\"s\":"; files += String((uint32_t)f.size());
    for (auto &k : walkSkip) if (k.equalsIgnoreCase(path)) { files += ",\"x\":1"; break; }   // left out of random play
    files += '}';
  }
  dir.close();
  std::sort(subdirs.begin(), subdirs.end(), [](const String &a, const String &b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
  for (auto &d : subdirs) walk(fs, d, depth + 1, files, dirs, count);
}

// upload state
File upFile;
fs::FS *upFs = nullptr;
String upTmp, upFinal;
bool upOverwrite = false, upFailed = false;
uint8_t upBuf[8192];                     // SD writes in 8 KB blocks are much faster than 1.4 KB web chunks
size_t upLen = 0;
String upErr;

bool flushUpload() {
  if (!upLen) return true;
  bool ok = upFile && upFile.write(upBuf, upLen) == upLen;
  upLen = 0;
  if (!ok) { upFailed = true; upErr = "Could not write to the SD card (is it full?)"; }
  return ok;
}

// ---- sounds left out of random play: /random_skip.txt ----
const char *SKIP_TMP = "/random_skip.tmp";
bool saveSkip(fs::FS &fs, const std::vector<String> &list, String *err) {
  File f = fs.open(SKIP_TMP, FILE_WRITE);
  if (!f) { *err = "Could not write to the SD card"; return false; }
  bool ok = f.print("# AstroCore: sounds personality mode and Random sound never pick, one path per line\n") > 0;
  for (auto &p : list) ok &= f.print(p + "\n") > 0;
  f.close();
  if (!ok) { fs.remove(SKIP_TMP); *err = "Could not write to the SD card"; return false; }
  fs.remove(SKIP_FILE);
  if (!fs.rename(SKIP_TMP, SKIP_FILE)) { *err = "Could not save random_skip.txt"; return false; }
  return true;
}
// Change one path in the list (to "" removes it). Used when a file is renamed or deleted.
void skipRepath(fs::FS &fs, const String &from, const String &to) {
  std::vector<String> list, next;
  readSkipList(fs, list);
  bool hit = false;
  for (auto &p : list) {
    if (p.equalsIgnoreCase(from)) { hit = true; if (to.length()) next.push_back(to); }
    else next.push_back(p);
  }
  String err;
  if (hit && !saveSkip(fs, next, &err)) logf("SD: %s", err.c_str());
}

// Drop every entry inside a deleted folder.
void skipDropUnder(fs::FS &fs, const String &dir) {
  std::vector<String> list, next;
  readSkipList(fs, list);
  String pre = dir + "/";
  for (auto &p : list) if (!p.substring(0, pre.length()).equalsIgnoreCase(pre)) next.push_back(p);
  String err;
  if (next.size() != list.size() && !saveSkip(fs, next, &err)) logf("SD: %s", err.c_str());
}

// Delete a folder and everything in it: files of any kind and sub-folders, any depth.
bool rmTree(fs::FS &fs, const String &dir, int depth, int &files, String *err) {
  if (depth > 8) { *err = "The folders inside are nested too deeply"; return false; }
  File d = fs.open(dir);
  if (!d || !d.isDirectory()) { *err = "Folder not found"; return false; }
  std::vector<String> kids, subs;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    String p = join(dir, baseName(f.name()));
    if (f.isDirectory()) subs.push_back(p); else kids.push_back(p);
  }
  d.close();
  for (auto &k : kids) { if (!fs.remove(k)) { *err = "Could not delete " + baseName(k); return false; } files++; web::beat(); }
  for (auto &s : subs) if (!rmTree(fs, s, depth + 1, files, err)) return false;
  if (!fs.rmdir(dir)) { *err = "Could not delete the folder " + baseName(dir); return false; }
  return true;
}

}  // namespace

const char *SKIP_FILE = "/random_skip.txt";

bool removeDir(const String &dir, String *err) {
  fs::FS *fs = fsOrErr(err);
  if (!fs) return false;
  if (dir == "/" || !dir.startsWith("/") || dir.endsWith("/") || dir.indexOf("..") >= 0 || !isDir(*fs, dir)) { *err = "Folder not found"; return false; }
  if (upFile) { *err = "Wait for the upload to finish"; return false; }
  String pre = dir + "/";
  if (audio::nowPlayingPath().substring(0, pre.length()).equalsIgnoreCase(pre)) {
    audio::stop();
    for (int i = 0; i < 60 && audio::nowPlayingPath().length(); i++) delay(10);
  }
  int files = 0;
  bool ok = rmTree(*fs, dir, 0, files, err);
  logf("SD: deleted folder %s (%d files)%s", dir.c_str(), files, ok ? "" : ", stopped part way");
  skipDropUnder(*fs, dir);
  storage::spaceChanged();
  audio::rescanTracks();
  if (dir.equalsIgnoreCase("/animations")) anim::rescan();
  return ok;
}

void readSkipList(fs::FS &fs, std::vector<String> &out) {
  out.clear();
  File f = fs.open(SKIP_FILE);
  if (!f) return;
  while (f.available() && out.size() < 1500) {
    String l = f.readStringUntil('\n');
    l.trim();
    if (l.length() && l[0] == '/') out.push_back(l);
  }
  f.close();
}

bool setRandom(const String &path, bool on, String *err) {
  fs::FS *fs = fsOrErr(err);
  if (!fs) return false;
  if (!favorites::validPath(path) || !fs->exists(path)) { *err = "File not found"; return false; }
  std::vector<String> list, next;
  readSkipList(*fs, list);
  for (auto &p : list) if (!p.equalsIgnoreCase(path)) next.push_back(p);
  if (!on) next.push_back(path);
  if (!saveSkip(*fs, next, err)) return false;
  logf("SD: %s %s random play", path.c_str(), on ? "back in" : "left out of");
  audio::rescanTracks();
  return true;
}

String listJson() {
  String files, dirs = "[", err;
  files.reserve(4096);
  int count = 0;
  fs::FS *fs = fsOrErr(&err);
  if (fs) { readSkipList(*fs, walkSkip); walk(*fs, "/", 0, files, dirs, count); walkSkip.clear(); }
  dirs += ']';
  String o; o.reserve(files.length() + dirs.length() + 160);
  o += "{\"ok\":"; o += fs ? "true" : "false";
  o += ",\"error\":\""; o += err; o += "\"";
  o += ",\"files\":["; o += files; o += "],\"dirs\":"; o += dirs;
  o += ",\"truncated\":"; o += count >= MAX_FILES ? "true" : "false";
  if (fs) {
    o += ",\"total\":"; o += String((double)storage::totalBytes(), 0);
    o += ",\"used\":"; o += String((double)storage::usedBytes(), 0);
  }
  o += '}';
  return o;
}

bool remove(const String &path, String *err) {
  fs::FS *fs = fsOrErr(err);
  if (!fs) return false;
  if (!favorites::validPath(path) || !fs->exists(path)) { *err = "File not found"; return false; }
  stopIfPlaying(path);
  if (!fs->remove(path)) { *err = "Could not delete " + baseName(path); return false; }
  logf("SD: deleted %s", path.c_str());
  skipRepath(*fs, path, "");
  storage::spaceChanged();
  audio::rescanTracks();
  return true;
}

bool rename(const String &path, const String &newName, String *newPath, String *err) {
  fs::FS *fs = fsOrErr(err);
  if (!fs) return false;
  if (!favorites::validPath(path) || !fs->exists(path)) { *err = "File not found"; return false; }
  String name;
  if (!cleanName(newName, MAX_FILE_NAME, &name)) { *err = "That name can't be used. Avoid / \\ : * ? \" < > | and leading dots"; return false; }
  if (!isMp3(name)) name += ".mp3";
  String to = join(dirOf(path), name);
  if (!favorites::validPath(to)) { *err = "That name is too long"; return false; }
  if (to == path) { *newPath = to; return true; }
  if (!to.equalsIgnoreCase(path) && fs->exists(to)) { *err = name + " already exists in that folder"; return false; }
  stopIfPlaying(path);
  if (!fs->rename(path, to)) { *err = "Could not rename " + baseName(path); return false; }
  logf("SD: renamed %s -> %s", path.c_str(), to.c_str());
  *newPath = to;
  // Keep everything that points at the file working.
  favorites::renamePath(path, to);
  skipRepath(*fs, path, to);
  bool settingsChanged = false;
  if (path.equalsIgnoreCase(S.startupSoundFile)) { settingsSet("startupSoundFile", to.c_str()); settingsChanged = true; }
  if (path.equalsIgnoreCase(S.modeSoundFile)) { settingsSet("modeSoundFile", to.c_str()); settingsChanged = true; }
  if (path.equalsIgnoreCase(S.motionWakeSoundFile)) { settingsSet("motionWakeSoundFile", to.c_str()); settingsChanged = true; }
  if (settingsChanged) settingsSave();
  audio::rescanTracks();
  return true;
}

bool makeDir(const String &name, String *err) {
  fs::FS *fs = fsOrErr(err);
  if (!fs) return false;
  String n;
  if (!cleanName(name, MAX_DIR_NAME, &n) || n.indexOf('.') >= 0) { *err = "Folder names can use letters, numbers, spaces, - and _"; return false; }
  String p = "/" + n;
  if (fs->exists(p)) { *err = n + " already exists"; return false; }
  if (!fs->mkdir(p)) { *err = "Could not make the folder"; return false; }
  logf("SD: new folder %s", p.c_str());
  return true;
}

bool uploadBegin(const String &dir, const String &fileName, bool overwrite, bool makeDirs, String *err) {
  uploadAbort();
  upErr = ""; upFailed = false; upLen = 0;
  fs::FS *fs = fsOrErr(err);
  if (!fs) return false;
  if (!validDirPath(dir)) { *err = dir + ": folder names can use letters, numbers, spaces, - and _, two levels deep at most"; return false; }
  if (!isDir(*fs, dir)) {
    if (!makeDirs) { *err = "That folder doesn't exist"; return false; }
    storage::makeParents(*fs, dir + "/x");               // creates every folder on the way
    if (!isDir(*fs, dir)) { *err = "Could not make the folder " + dir; return false; }
  }
  String name = baseName(fileName);
  int bs = name.lastIndexOf('\\');                   // some browsers send a Windows path
  if (bs >= 0) name = name.substring(bs + 1);
  if (!cleanName(name, MAX_FILE_NAME, &name) || !isMp3(name)) { *err = baseName(fileName) + ": only MP3 files with plain names can be uploaded"; return false; }
  upFinal = join(dir, name);
  if (!favorites::validPath(upFinal)) { *err = name + ": the name is too long"; return false; }
  if (fs->exists(upFinal) && !overwrite) { *err = name + " already exists"; return false; }
  upOverwrite = overwrite;
  upFs = fs;
  upTmp = upFinal + ".part";                         // written here first, renamed when complete
  fs->remove(upTmp);
  upFile = fs->open(upTmp, FILE_WRITE);
  if (!upFile) { *err = "Could not write to the SD card"; return false; }
  logf("SD: receiving %s", upFinal.c_str());
  return true;
}

bool uploadWrite(const uint8_t *data, size_t len) {
  if (!upFile || upFailed) return false;
  while (len) {
    size_t n = min(len, sizeof(upBuf) - upLen);
    memcpy(upBuf + upLen, data, n);
    upLen += n; data += n; len -= n;
    if (upLen == sizeof(upBuf) && !flushUpload()) return false;
  }
  return true;
}

bool uploadEnd(String *path, String *err) {
  if (!upFile) { *err = upErr.length() ? upErr : String("Upload didn't start"); return false; }
  flushUpload();
  upFile.close();
  storage::spaceChanged();
  if (upFailed) { upFs->remove(upTmp); *err = upErr; return false; }
  if (upOverwrite && upFs->exists(upFinal)) { stopIfPlaying(upFinal); upFs->remove(upFinal); }
  if (!upFs->rename(upTmp, upFinal)) { upFs->remove(upTmp); *err = "Could not finish saving " + baseName(upFinal); return false; }
  logf("SD: saved %s", upFinal.c_str());
  *path = upFinal;
  audio::rescanTracks();
  return true;
}

void uploadAbort() {
  if (upFile) { upFile.close(); if (upFs) upFs->remove(upTmp); logf("Upload of %s cancelled", upFinal.c_str()); }
  upLen = 0;
}

}  // namespace sdfiles
