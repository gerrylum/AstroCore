// Custom animations: built from blocks on the web page, kept on the SD card as
// small text files in /animations, played by the control loop.
//
// File format (one block per line; blank lines and lines starting with # are ignored):
//
//   name = Hello there
//   personality = 1            # also play now and then in personality mode
//   sound /0005 hello.mp3      # play an MP3 (path on the card)
//   & move -40 fast            # "&" = start at the same time as the block before (not two dome blocks: the dome does one move at a time)
//   wait 0.4                   # seconds
//   repeat 2                   # the blocks up to "end", 2 to 20 times (nesting up to 3 deep)
//   move 20 fast               # degrees from center, + = right (clamped to the servo's travel), speed slow|medium|fast
//   move -20 fast
//   end
//   out 2 150                  # OUT2 or OUT3 to 0..180 degrees (500..2500 us); takes 0.5 s
//   & random                   # random numbered sound
//   center slow
//
// Other blocks: stop (sound), volume <1-10> (for the rest of the animation),
// randommove, spin <-100..100 %> <seconds> (continuous rotation servos only).
// Without "&" a block waits for the block before it to finish: a sound until it
// ends, a dome move until the dome arrives, a wait for its time.
//
// Parsing and file handling run in the web task; the compiled Program is handed
// to the control loop, which owns it from then on.
#include "astrocore.h"
#include <vector>
#include <algorithm>

namespace anim {
namespace {

const char *DIR = "/animations";
volatile bool persWanted = false;
std::vector<String> persFiles;                 // web task only
SemaphoreHandle_t mtx;                         // guards persFiles' size for personalityAvailable()
volatile int persCount = 0;

struct Node {
  Step step{};
  bool with = false;
  int repeat = 0;                              // > 0: a repeat block
  std::vector<Node> body;
};

bool num(const String &s, float lo, float hi, float &out) {
  if (!s.length()) return false;
  char *end = nullptr;
  float v = strtof(s.c_str(), &end);
  if (!end || *end) return false;
  if (!(v >= lo && v <= hi)) return false;
  out = v;
  return true;
}

int speedOf(const String &s) {
  if (!s.length() || s == "medium") return 2;
  if (s == "slow") return 1;
  if (s == "fast") return 3;
  return 0;
}

// Splits "cmd arg1 arg2" (sound keeps the rest of the line as its path).
void words(const String &line, String w[3]) {
  int at = 0;
  for (int k = 0; k < 3; k++) {
    while (at < (int)line.length() && line[at] == ' ') at++;
    int e = line.indexOf(' ', at);
    if (e < 0) e = line.length();
    w[k] = line.substring(at, e);
    at = e;
  }
}

struct Parser {
  std::vector<String> lines;
  size_t i = 0;
  String err;
  String name;
  bool personality = false;
  Program *p = nullptr;

  bool fail(const String &e) { err = "Line " + String(i) + ": " + e; return false; }

  uint16_t addPath(const String &path) {
    for (uint16_t at = 1; at < p->poolUsed;) {          // reuse an identical path
      if (path == (p->pool + at)) return at;
      at += strlen(p->pool + at) + 1;
    }
    if (p->poolUsed + path.length() + 1 > POOL) return 0;
    uint16_t at = p->poolUsed;
    memcpy(p->pool + at, path.c_str(), path.length() + 1);
    p->poolUsed += path.length() + 1;
    return at;
  }

  // Reads blocks until "end" (inside a repeat) or the end of the text.
  bool block(std::vector<Node> &out, int depth) {
    while (i < lines.size()) {
      String line = lines[i++];
      line.trim();
      line.replace("\t", " ");
      if (!line.length() || line[0] == '#') continue;
      int eq = line.indexOf('=');
      if (eq > 0 && depth == 0 && out.empty()) {
        String k = line.substring(0, eq), v = line.substring(eq + 1);
        k.trim(); v.trim();
        if (k == "name") { name = v.substring(0, MAX_NAME * 4); continue; }
        if (k == "personality") { personality = v == "1" || v == "yes" || v == "true"; continue; }
      }
      Node n;
      if (line[0] == '&') { n.with = true; line = line.substring(1); line.trim(); }
      String w[3];
      words(line, w);
      String cmd = w[0];
      cmd.toLowerCase();
      Step &s = n.step;
      float v;
      if (cmd == "end") {
        if (depth == 0) return fail("\"end\" without a repeat");
        if (n.with) return fail("\"&\" can't go on \"end\"");
        return true;
      } else if (cmd == "sound") {
        String path = line.substring(line.indexOf(' ') + 1);
        path.trim();
        if (cmd == line || !favorites::validPath(path)) return fail("not an MP3 path: " + path);
        s.type = A_SOUND;
        if (!(s.path = addPath(path))) return fail("too many different sound files");
      } else if (cmd == "random") s.type = A_RANDOM;
      else if (cmd == "stop") s.type = A_STOP;
      else if (cmd == "randommove") s.type = A_RANDMOVE;
      else if (cmd == "volume") {
        if (!num(w[1], 1, 10, v)) return fail("volume is 1 to 10");
        s.type = A_VOLUME; s.a = (int16_t)v;
      } else if (cmd == "move") {
        if (!num(w[1], -360, 360, v)) return fail("move needs an angle from -360 to 360");
        s.type = A_MOVE; s.a = (int16_t)lroundf(v); s.b = speedOf(w[2]);
        if (!s.b) return fail("speed is slow, medium or fast");
      } else if (cmd == "center") {
        s.type = A_CENTER; s.b = speedOf(w[1]);
        if (!s.b) return fail("speed is slow, medium or fast");
      } else if (cmd == "spin") {
        float t;
        if (!num(w[1], -100, 100, v) || !num(w[2], 0.1f, 30, t)) return fail("spin needs a speed (-100 to 100) and seconds (0.1 to 30)");
        s.type = A_SPIN; s.a = (int16_t)lroundf(v); s.b = (int16_t)lroundf(t * 100);
      } else if (cmd == "wait") {
        if (!num(w[1], 0.05f, 60, v)) return fail("wait is 0.05 to 60 seconds");
        s.type = A_WAIT; s.a = (int16_t)lroundf(v * 100);
      } else if (cmd == "out") {
        float d;
        if (!num(w[1], 2, 3, v) || (v != 2 && v != 3) || !num(w[2], 0, 180, d)) return fail("out needs 2 or 3 and an angle from 0 to 180");
        s.type = A_OUT; s.a = (int16_t)v; s.b = (int16_t)lroundf(d);
      } else if (cmd == "repeat") {
        if (!num(w[1], 1, 20, v) || v != floorf(v)) return fail("repeat is 1 to 20 times");
        if (depth >= 3) return fail("repeats can only go 3 deep");
        n.repeat = (int)v;
        if (!block(n.body, depth + 1)) return false;   // returns true only at its "end"
        if (n.body.empty()) return fail("this repeat has no blocks inside");
      } else return fail("unknown block \"" + cmd + "\"");
      out.push_back(n);
    }
    if (depth > 0) return fail("repeat without \"end\"");
    return true;
  }

  bool flatten(const std::vector<Node> &ns, bool firstWith) {
    bool first = true;
    for (const Node &n : ns) {
      bool with = n.with || (first && firstWith);
      first = false;
      if (n.repeat) {
        for (int k = 0; k < n.repeat; k++) if (!flatten(n.body, k == 0 && with)) return false;
        continue;
      }
      if (p->count >= MAX_STEPS) { err = "Too long: more than " + String(MAX_STEPS) + " blocks once repeats are counted"; return false; }
      Step s = n.step;
      s.with = with;
      p->steps[p->count++] = s;
    }
    return true;
  }
};

String slug(const String &name) {
  String o;
  for (size_t k = 0; k < name.length() && o.length() < 40; k++) {
    char c = tolower((unsigned char)name[k]);
    if (isalnum((unsigned char)c)) o += c;
    else if (o.length() && o[o.length() - 1] != '-') o += '-';
  }
  while (o.length() && o[o.length() - 1] == '-') o.remove(o.length() - 1);
  return o.length() ? o : String("animation");
}

bool validFile(const String &f) {
  if (f.length() < 5 || f.length() > 48 || !f.endsWith(".txt")) return false;
  for (size_t k = 0; k + 4 < f.length(); k++) {
    char c = f[k];
    if (!(isdigit((unsigned char)c) || (c >= 'a' && c <= 'z') || c == '-')) return false;
  }
  return true;
}

String readFile(fs::FS &fs, const String &path) {
  File f = fs.open(path, FILE_READ);
  if (!f || f.isDirectory() || f.size() > MAX_TEXT) return String();
  String t = f.readString();
  f.close();
  return t;
}

String jsonEsc(const String &s) {
  String o = "\"";
  for (size_t k = 0; k < s.length(); k++) {
    char c = s[k];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if (c == '\r') continue;
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o + "\"";
}

}  // namespace

bool parse(const String &text, Program &p, String *err, String *name, bool *personality) {
  Parser ps;
  ps.p = &p;
  p.count = 0; p.poolUsed = 1; p.pool[0] = 0; p.name[0] = 0; p.personality = false;
  int at = 0;
  while (at <= (int)text.length()) {
    int e = text.indexOf('\n', at);
    if (e < 0) e = text.length();
    ps.lines.push_back(text.substring(at, e));
    at = e + 1;
  }
  std::vector<Node> top;
  bool ok = ps.block(top, 0);
  if (ok) ok = ps.flatten(top, false);
  if (ok) {
    // The dome does one move at a time: a dome block set to start together with another dome block
    // (in the same group of "&" blocks) runs after it instead. The control loop also holds any dome
    // block until the dome has finished the move before.
    bool groupDome = false;
    for (int k = 0; k < p.count; k++) {
      Step &s = p.steps[k];
      bool d = isDome(s.type);
      if (s.with && d && groupDome) s.with = 0;
      if (!s.with) groupDome = d; else groupDome = groupDome || d;
    }
  }
  if (ok && !p.count) { ps.err = "Add at least one block"; ok = false; }
  if (!ok) { if (err) *err = ps.err; return false; }
  strlcpy(p.name, ps.name.length() ? ps.name.c_str() : "Animation", sizeof(p.name));
  p.personality = ps.personality;
  if (name) *name = p.name;
  if (personality) *personality = p.personality;
  return true;
}

void begin() {
  mtx = xSemaphoreCreateMutex();
  rescan();
}

void rescan() {
  std::vector<String> found;
  fs::FS *fs = storage::sounds();
  if (fs && fs->exists(DIR)) {
    File d = fs->open(DIR);
    Program *p = new (std::nothrow) Program;
    for (File f = d.openNextFile(); f && p; f = d.openNextFile()) {
      String n = f.name();
      int sl = n.lastIndexOf('/');
      if (sl >= 0) n = n.substring(sl + 1);
      bool isFile = !f.isDirectory();
      f.close();
      if (!isFile || !validFile(n)) continue;
      String t = readFile(*fs, String(DIR) + "/" + n);
      bool pers = false;
      if (t.length() && parse(t, *p, nullptr, nullptr, &pers) && pers) found.push_back(n);
    }
    delete p;
  }
  persFiles = found;
  persCount = found.size();
  logf("Animations: %d set to play in personality mode", persCount);
}

String listJson() {
  String o = "[";
  int n = 0;
  fs::FS *fs = storage::sounds();
  if (fs && fs->exists(DIR)) {
    File d = fs->open(DIR);
    std::vector<String> names;
    for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      String nm = f.name();
      int sl = nm.lastIndexOf('/');
      if (sl >= 0) nm = nm.substring(sl + 1);
      if (!f.isDirectory() && validFile(nm)) names.push_back(nm);
      f.close();
    }
    std::sort(names.begin(), names.end(), [](const String &a, const String &b) { return a < b; });
    for (auto &nm : names) {
      if (n >= MAX_FILES) break;
      String t = readFile(*fs, String(DIR) + "/" + nm);
      if (!t.length()) continue;
      o += (n++ ? "," : "") + String("{\"f\":") + jsonEsc(nm) + ",\"t\":" + jsonEsc(t) + "}";
    }
  }
  return o + "]";
}

bool save(const String &file, const String &text, String *outFile, String *err) {
  fs::FS *fs = storage::sounds();
  if (!fs) { *err = "No SD card."; return false; }
  if (text.length() > MAX_TEXT) { *err = "This animation is too long to save."; return false; }
  Program *p = new (std::nothrow) Program;
  if (!p) { *err = "Not enough memory."; return false; }
  String name;
  bool ok = parse(text, *p, err, &name, nullptr);
  delete p;
  if (!ok) return false;
  if (!fs->exists(DIR)) fs->mkdir(DIR);
  String f = file;
  if (f.length()) {
    if (!validFile(f)) { *err = "Bad file name."; return false; }
  } else {                                     // new: a file name from its name, made unique
    int count = 0;
    File d = fs->open(DIR);
    for (File e = d.openNextFile(); e; e = d.openNextFile()) { if (!e.isDirectory()) count++; e.close(); }
    if (count >= MAX_FILES) { *err = "At most " + String(MAX_FILES) + " animations. Delete one first."; return false; }
    String base = slug(name);
    f = base + ".txt";
    for (int k = 2; fs->exists(String(DIR) + "/" + f) && k < 100; k++) f = base + "-" + String(k) + ".txt";
  }
  String path = String(DIR) + "/" + f, tmp = path + ".tmp";
  File w = fs->open(tmp, FILE_WRITE);
  if (!w) { *err = "Couldn't write to the SD card."; return false; }
  size_t wrote = w.print(text);
  w.close();
  if (wrote != text.length()) { fs->remove(tmp); *err = "The SD card is full or failed."; return false; }
  fs->remove(path);
  if (!fs->rename(tmp, path)) { *err = "Couldn't save the file."; return false; }
  *outFile = f;
  logf("Animation saved: %s (%s)", name.c_str(), f.c_str());
  rescan();
  return true;
}

bool remove(const String &file, String *err) {
  fs::FS *fs = storage::sounds();
  if (!fs) { *err = "No SD card."; return false; }
  if (!validFile(file)) { *err = "Bad file name."; return false; }
  if (!fs->remove(String(DIR) + "/" + file)) { *err = "Not found."; return false; }
  logf("Animation deleted: %s", file.c_str());
  rescan();
  return true;
}

bool play(const String &file, bool fromPersonality, String *err) {
  fs::FS *fs = storage::sounds();
  if (!fs) { if (err) *err = "No SD card."; return false; }
  if (!validFile(file)) { if (err) *err = "Bad file name."; return false; }
  String t = readFile(*fs, String(DIR) + "/" + file);
  if (!t.length()) { if (err) *err = "Animation not found."; return false; }
  Program *p = new (std::nothrow) Program;
  if (!p) { if (err) *err = "Not enough memory."; return false; }
  String e;
  if (!parse(t, *p, &e, nullptr, nullptr)) { delete p; if (err) *err = e; return false; }
  if (!controlPlayAnim(p, fromPersonality)) { if (err) *err = "The droid is busy. Try again."; return false; }
  return true;
}

void requestPersonality() { persWanted = true; }
bool personalityAvailable() { return persCount > 0; }

void update() {
  if (!persWanted) return;
  persWanted = false;
  if (persFiles.empty()) return;
  const String &f = persFiles[esp_random() % persFiles.size()];
  String e;
  if (!play(f, true, &e)) logf("Animation %s: %s", f.c_str(), e.c_str());
}

}  // namespace anim
