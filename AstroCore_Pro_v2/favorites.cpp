// AstroCore Pro v2 - favorite sounds
// A favorite is a name plus the path of an MP3 on the SD card. The list lives on
// the card as /favorites.txt, one "Name = /path/file.mp3" line per favorite, so
// it stays with the sounds it points to and can be edited on a computer.
// Used from the web task only.
#include "astrocore.h"
#include <FS.h>
#include <vector>
#include <algorithm>

namespace favorites {
namespace {

struct Fav { String name, path; };
std::vector<Fav> list;

const char *FILE_PATH = "/favorites.txt";
const char *TMP_PATH = "/favorites.tmp";
const int MAX_FILES = 1500;          // file picker limit
const int MAX_DEPTH = 2;             // root + 2 folder levels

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

// Trim, drop control characters, and cut to MAX_NAME bytes without splitting a UTF-8 character.
String cleanName(String n) {
  String o;
  for (size_t i = 0; i < n.length(); i++) if ((uint8_t)n[i] >= 0x20) o += n[i];
  o.trim();
  if (o.length() > (size_t)MAX_NAME) {
    size_t cut = MAX_NAME;
    while (cut > 0 && ((uint8_t)o[cut] & 0xC0) == 0x80) cut--;
    o = o.substring(0, cut);
    o.trim();
  }
  return o;
}

bool isMp3(const String &name) {
  return name.length() > 4 && name.substring(name.length() - 4).equalsIgnoreCase(".mp3");
}

// "Name = /path.mp3". The path is everything after the last '=' that is followed
// by '/', so a name may itself contain '='.
bool parseLine(String line, Fav *out) {
  line.trim();
  if (!line.length() || line[0] == '#') return false;
  int eq = -1;
  for (int i = line.length() - 1; i >= 0; i--) {
    if (line[i] != '=') continue;
    int j = i + 1;
    while (j < (int)line.length() && line[j] == ' ') j++;
    if (j < (int)line.length() && line[j] == '/') { eq = i; break; }
  }
  if (eq < 0) return false;
  out->name = cleanName(line.substring(0, eq));
  out->path = line.substring(eq + 1);
  out->path.trim();
  return true;
}

void walk(const String &dirPath, int depth, std::vector<String> &out) {
  web::beat();
  fs::FS *fs = storage::sounds();
  if (!fs) return;
  File dir = fs->open(dirPath);
  if (!dir || !dir.isDirectory()) return;
  for (File f = dir.openNextFile(); f && (int)out.size() < MAX_FILES; f = dir.openNextFile()) {
    String name = f.name();
    int slash = name.lastIndexOf('/');
    if (slash >= 0) name = name.substring(slash + 1);
    if (!name.length() || name[0] == '.' || name.equalsIgnoreCase("System Volume Information")) continue;
    String path = dirPath == "/" ? "/" + name : dirPath + "/" + name;
    if (f.isDirectory()) { if (depth < MAX_DEPTH) walk(path, depth + 1, out); }
    else if (isMp3(name) && path.length() <= (size_t)MAX_PATH) out.push_back(path);
  }
}

}  // namespace

bool validPath(const String &p) {
  return p.length() > 1 && p.length() <= (size_t)MAX_PATH && p[0] == '/' && p.indexOf("..") < 0 && isMp3(p);
}

void load() {
  list.clear();
  fs::FS *fs = storage::sounds();
  if (!fs || !fs->exists(FILE_PATH)) { logf("Favorites: none on the SD card"); return; }
  File f = fs->open(FILE_PATH, FILE_READ);
  if (!f) return;
  while (f.available() && (int)list.size() < MAX_COUNT) {
    Fav fav;
    if (parseLine(f.readStringUntil('\n'), &fav) && fav.name.length() && validPath(fav.path)) list.push_back(fav);
  }
  f.close();
  logf("Favorites: %d", (int)list.size());
}

String json() {
  String o; o.reserve(64 + list.size() * 96);
  o += '[';
  for (size_t i = 0; i < list.size(); i++) {
    if (i) o += ',';
    o += "{\"name\":"; jsonEsc(o, list[i].name);
    o += ",\"path\":"; jsonEsc(o, list[i].path);
    fs::FS *fs = storage::sounds();
    o += ",\"ok\":"; o += (fs && fs->exists(list[i].path)) ? "true" : "false";
    o += '}';
  }
  o += ']';
  return o;
}

namespace { bool saveList(const std::vector<Fav> &next, String *err); }

bool replaceFromText(const String &text, String *err) {
  if (!storage::soundsOk()) { if (err) *err = "No SD card"; return false; }
  std::vector<Fav> next;
  int from = 0, lineNo = 0;
  while (from < (int)text.length()) {
    int nl = text.indexOf('\n', from);
    if (nl < 0) nl = text.length();
    String line = text.substring(from, nl);
    from = nl + 1;
    lineNo++;
    line.trim();
    if (!line.length() || line[0] == '#') continue;
    Fav fav;
    if (!parseLine(line, &fav) || !fav.name.length() || !validPath(fav.path)) {
      if (err) *err = "Favorite " + String(lineNo) + " needs a name and an MP3 file";
      return false;
    }
    if ((int)next.size() >= MAX_COUNT) { if (err) *err = "At most " + String(MAX_COUNT) + " favorites"; return false; }
    next.push_back(fav);
  }
  return saveList(next, err);
}

// Point favorites at a file's new path after it is renamed on the card.
int renamePath(const String &from, const String &to) {
  std::vector<Fav> next = list;
  int n = 0;
  for (auto &fav : next) if (fav.path.equalsIgnoreCase(from)) { fav.path = to; n++; }
  if (n) { String err; if (!saveList(next, &err)) logf("Favorites: %s", err.c_str()); }
  return n;
}

namespace {
// Write a temporary file first, so a failed write never loses the existing list.
bool saveList(const std::vector<Fav> &next, String *err) {
  fs::FS *fs = storage::sounds();
  if (!fs) { if (err) *err = "No SD card"; return false; }
  File f = fs->open(TMP_PATH, FILE_WRITE);
  if (!f) { if (err) *err = "Could not write to the SD card"; return false; }
  f.print("# AstroCore favorite sounds: Name = /path/file.mp3\n");
  bool ok = true;
  for (auto &fav : next) ok &= f.print(fav.name + " = " + fav.path + "\n") > 0;
  f.close();
  if (!ok) { fs->remove(TMP_PATH); if (err) *err = "Could not write to the SD card"; return false; }
  fs->remove(FILE_PATH);
  if (!fs->rename(TMP_PATH, FILE_PATH)) { if (err) *err = "Could not save favorites.txt"; return false; }
  list = next;
  logf("Favorites saved: %d", (int)list.size());
  return true;
}
}  // namespace

bool play(int index) {
  if (index < 0 || index >= (int)list.size() || !storage::soundsOk()) return false;
  audio::playFile(list[index].path.c_str());
  return true;
}

String filesJson() {
  std::vector<String> files;
  walk("/", 0, files);
  std::sort(files.begin(), files.end(), [](const String &a, const String &b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
  String o; o.reserve(32 + files.size() * 28);
  o += "{\"files\":[";
  for (size_t i = 0; i < files.size(); i++) { if (i) o += ','; jsonEsc(o, files[i]); }
  o += "],\"truncated\":";
  o += (int)files.size() >= MAX_FILES ? "true" : "false";
  o += '}';
  return o;
}

}  // namespace favorites
