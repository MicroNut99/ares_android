//The card behind an emulated SD card controller ("deep SD card data storage", MicroNut99/SDCard-DeepStorage): its
//sectors, 512 bytes each, as a controller that speaks to the card itself (the X series' SPI: sdcard/x7.hpp) sees them.
//
//Two sources, chosen by what the path names:
//  - a file: a raw card image (the card's sectors from 0: an MBR and its partitions, or a bare FAT volume), read and
//    written in place;
//  - a folder: a FAT32 volume made from it when the cart is loaded - an MBR with one partition (type 0x0C at sector
//    2048), 4 KB clusters, long names, the folder's files and subfolders as they are then. The files are read from the
//    folder when their sectors are read; what the game writes stays in memory for the session (the folder is never
//    changed). The same folder serves the Mega EverDrive PRO's MCU (edio.hpp), which has its own file system.
//The card is SDHC (block addressing) in both cases. Nothing here is timed: a controller says how long things take.
//(read into namespace ares::MegaDrive::Board: its standard headers are md.hpp's - <map>, <array>, <unordered_map>, <deque>)

struct SdImage {
  std::string path;
  bool folder = false;

  //a raw image
  FILE* file = nullptr;
  bool readOnly = false;
  u64 count = 0;                             //sectors

  //a folder, as a FAT32 volume
  static constexpr u64 PartStart = 2048;     //the partition's first sector
  static constexpr u32 SecPerClus = 8;       //4 KB clusters
  static constexpr u32 Reserved = 32;        //the partition's reserved sectors (boot sector 0, FSInfo 1, backup 6)
  u32 clusters = 0;                          //data clusters (from cluster 2)
  u32 fatSectors = 0;
  std::vector<u32> fat;                      //cluster -> next (0x0FFFFFFF: the chain's end)
  struct Extent { u32 first, count; std::string host; u64 size; std::vector<u8> bytes; };   //a file's clusters, or a directory's
  std::vector<Extent> extents;               //by first cluster
  std::unordered_map<u64, std::array<u8, 512>> written;   //the game's writes (a folder's volume: in memory only)
  FILE* openFile = nullptr; std::string openHost;

  ~SdImage() { close(); }

  auto close() -> void {
    if(file) fclose(file), file = nullptr;
    if(openFile) fclose(openFile), openFile = nullptr;
    extents.clear(); fat.clear(); written.clear(); count = 0; folder = false;
  }

  static auto isDir(const std::string& p) -> bool { return !p.empty() && nall::directory::exists(string{p.c_str()}); }

  auto open(const std::string& p) -> bool {
    close();
    path = p;
    if(p.empty()) return false;
    if(isDir(p)) { folder = true; return build(); }
    file = fopen(p.c_str(), "r+b");
    if(!file) { file = fopen(p.c_str(), "rb"); readOnly = true; }
    if(!file) return false;
    fseek(file, 0, SEEK_END); count = (u64)ftell(file) / 512; fseek(file, 0, SEEK_SET);
    return count > 0;
  }

  auto sectors() const -> u64 { return count; }

  auto read(u64 lba, u8* out) -> bool {
    memset(out, 0, 512);
    if(lba >= count) return false;
    if(auto it = written.find(lba); it != written.end()) { memcpy(out, it->second.data(), 512); return true; }
    if(file) { fseek(file, (long)(lba * 512), SEEK_SET); return fread(out, 1, 512, file) == 512; }
    return synth(lba, out);
  }

  auto write(u64 lba, const u8* in) -> bool {
    if(lba >= count) return false;
    if(file) {
      if(readOnly) return false;
      fseek(file, (long)(lba * 512), SEEK_SET);
      bool ok = fwrite(in, 1, 512, file) == 512; fflush(file); return ok;
    }
    auto& s = written[lba]; memcpy(s.data(), in, 512);
    return true;
  }

  //---- the folder's FAT32 volume ----
  static auto put16(u8* p, u32 v) -> void { p[0] = v; p[1] = v >> 8; }
  static auto put32(u8* p, u32 v) -> void { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
  auto fatStart() const -> u64 { return PartStart + Reserved; }
  auto dataStart() const -> u64 { return fatStart() + 2 * (u64)fatSectors; }
  auto clusterSector(u32 c) const -> u64 { return dataStart() + (u64)(c - 2) * SecPerClus; }

  struct Entry { std::string name, host; bool dir; u64 size; };
  static auto list(const std::string& dir) -> std::vector<Entry> {
    std::vector<Entry> v;
    string d{dir.c_str()}; if(!d.endsWith("/")) d.append("/");
    for(auto& f : nall::directory::folders(d)) {
      string n = f; if(n.endsWith("/")) n.trimRight("/", 1L);
      v.push_back({n.data(), string{d, n}.data(), true, 0});
    }
    for(auto& f : nall::directory::files(d)) v.push_back({f.data(), string{d, f}.data(), false, (u64)nall::file::size(string{d, f})});
    std::sort(v.begin(), v.end(), [](const Entry& a, const Entry& b) { return a.name < b.name; });
    return v;
  }

  //the 8.3 name: the long name's letters, upper case, ~n when they don't fit or clash
  static auto shortName(const std::string& name, u32 n, std::vector<std::array<u8, 11>>& used, bool& needLong) -> std::array<u8, 11> {
    std::array<u8, 11> s; s.fill(' ');
    auto dot = name.find_last_of('.');
    std::string base = dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
    std::string ext = dot == std::string::npos || dot == 0 ? "" : name.substr(dot + 1);
    auto clean = [](const std::string& x) { std::string r; for(char c : x) { if(c == ' ' || c == '.') continue; c = toupper((u8)c);
      if(!isalnum((u8)c) && !strchr("$%'-_@~`!(){}^#&", c)) c = '_'; r += c; } return r; };
    std::string b = clean(base), e = clean(ext);
    needLong = !(b.size() <= 8 && e.size() <= 3 && b.size() == base.size() && e.size() == ext.size());
    for(char c : name) if(islower((u8)c)) needLong = true;
    if(needLong) { std::string t = "~" + std::to_string(n); b = b.substr(0, 8 - t.size()) + t; }
    for(u32 i = 0; i < b.size() && i < 8; i++) s[i] = b[i];
    for(u32 i = 0; i < e.size() && i < 3; i++) s[8 + i] = e[i];
    for(auto& u : used) if(u == s && !needLong) { needLong = true; return shortName(name, n, used, needLong); }
    used.push_back(s);
    return s;
  }

  auto alloc(u64 bytes) -> u32 {             //a run of clusters for this many bytes; 0 for none
    u32 n = (u32)((bytes + SecPerClus * 512 - 1) / (SecPerClus * 512));
    if(!n) return 0;
    u32 first = 2 + nextFree; nextFree += n;
    return first;
  }
  u32 nextFree = 0;

  //a directory's entries as bytes (its subfolders and files placed first, so their clusters are known)
  auto makeDir(const std::string& host, u32 self, u32 parent) -> std::vector<u8> {
    std::vector<u8> d;
    auto entry = [&](const std::array<u8, 11>& sn, u8 attr, u32 clus, u32 size) {
      u8 e[32] = {}; memcpy(e, sn.data(), 11); e[11] = attr;
      put16(e + 20, clus >> 16); put16(e + 26, clus & 0xffff); put32(e + 28, size);
      put16(e + 22, 0x0000); put16(e + 24, 0x5d95);   //(21 Dec 2026)
      put16(e + 14, 0x0000); put16(e + 16, 0x5d95); put16(e + 18, 0x5d95);
      d.insert(d.end(), e, e + 32);
    };
    if(self) {                                 //"." and ".." (not in the root)
      std::array<u8, 11> dot; dot.fill(' '); dot[0] = '.'; entry(dot, 0x10, self, 0);
      dot[1] = '.'; entry(dot, 0x10, parent, 0);
    }
    std::vector<std::array<u8, 11>> used; u32 tilde = 1;
    for(auto& e : list(host)) {
      bool needLong = false;
      auto sn = shortName(e.name, tilde, used, needLong); if(needLong) tilde++;
      if(needLong) {                           //the long name's entries, last first
        u8 sum = 0; for(u8 c : sn) sum = (u8)(((sum & 1) << 7) + (sum >> 1) + c);
        std::vector<u16> u; for(char c : e.name) u.push_back((u8)c); u.push_back(0);
        while(u.size() % 13) u.push_back(0xffff);
        u32 parts = u.size() / 13;
        for(u32 p = parts; p >= 1; p--) {
          u8 l[32] = {}; l[0] = (u8)(p | (p == parts ? 0x40 : 0)); l[11] = 0x0f; l[13] = sum;
          static const u8 at[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};
          for(u32 i = 0; i < 13; i++) put16(l + at[i], u[(p - 1) * 13 + i]);
          d.insert(d.end(), l, l + 32);
        }
      }
      if(e.dir) {
        u32 at = d.size(); entry(sn, 0x10, 0, 0);
        //the subfolder's clusters: placed after its own listing is known (a second pass fills them in)
        pendingDirs.push_back({e.host, self, at});
      } else {
        u32 c = alloc(e.size);
        entry(sn, 0x20, c, (u32)std::min<u64>(e.size, 0xffffffffull));
        if(c) extents.push_back({c, (u32)((e.size + SecPerClus * 512 - 1) / (SecPerClus * 512)), e.host, e.size, {}});
      }
    }
    return d;
  }
  struct Pending { std::string host; u32 parent; u32 at; };
  std::vector<Pending> pendingDirs;
  std::vector<std::unique_ptr<std::vector<u8>>> dirBytes;

  auto placeDir(const std::string& host, u32 parent, bool root) -> u32 {   //a directory and everything under it
    //its size first: the entries are made once with a provisional cluster, then again with the real one
    std::vector<Pending> outer; outer.swap(pendingDirs);
    auto probe = makeDir(host, root ? 0 : 0xfffffff, parent);
    //(the probe allocated the files' clusters already: only the directory's own place is new)
    u32 self = alloc(std::max<u64>(probe.size(), 1));
    auto bytes = std::make_unique<std::vector<u8>>(std::move(probe));
    if(!root) {                                //"." and "..": the real clusters
      put16(bytes->data() + 20, self >> 16); put16(bytes->data() + 26, self & 0xffff);
      put16(bytes->data() + 32 + 20, parent >> 16); put16(bytes->data() + 32 + 26, parent & 0xffff);
    }
    auto* dir = bytes.get(); dirBytes.push_back(std::move(bytes));
    std::vector<Pending> subs; subs.swap(pendingDirs);
    for(auto& s : subs) {
      u32 c = placeDir(s.host, root ? 0 : self, false);
      put16(dir->data() + s.at + 20, c >> 16); put16(dir->data() + s.at + 26, c & 0xffff);
    }
    pendingDirs.swap(outer);
    u32 n = (u32)((dir->size() + SecPerClus * 512 - 1) / (SecPerClus * 512)); if(!n) n = 1;
    extents.push_back({self, n, {}, dir->size(), *dir});
    return self;
  }

  auto build() -> bool {
    extents.clear(); dirBytes.clear(); pendingDirs.clear(); nextFree = 0;
    rootCluster = placeDir(path, 0, true);    //(after its files: FAT32's root may start at any cluster)
    u32 used = nextFree;
    clusters = std::max<u32>(70000, used + 16384);   //FAT32 needs 65,525 clusters at least; room for writes
    fatSectors = (u32)(((u64)(clusters + 2) * 4 + 511) / 512);
    fat.assign(clusters + 2, 0);
    fat[0] = 0x0ffffff8; fat[1] = 0x0fffffff;
    for(auto& e : extents) for(u32 i = 0; i < e.count; i++) fat[e.first + i] = i + 1 < e.count ? e.first + i + 1 : 0x0fffffff;
    std::sort(extents.begin(), extents.end(), [](const Extent& a, const Extent& b) { return a.first < b.first; });
    count = dataStart() + (u64)clusters * SecPerClus;
    return true;
  }
  u32 rootCluster = 2;

  auto synth(u64 lba, u8* out) -> bool {
    if(lba == 0) {                             //the MBR: one FAT32 (LBA) partition
      u8* p = out + 446; p[4] = 0x0c; put32(p + 8, (u32)PartStart); put32(p + 12, (u32)(count - PartStart));
      p[1] = 0xfe; p[2] = 0xff; p[3] = 0xff; p[5] = 0xfe; p[6] = 0xff; p[7] = 0xff;
      out[510] = 0x55; out[511] = 0xaa; return true;
    }
    if(lba < PartStart) return true;
    u64 s = lba - PartStart;
    if(s == 0 || s == 6) {                     //the boot sector (and its backup)
      const u8 jmp[3] = {0xeb, 0x58, 0x90}; memcpy(out, jmp, 3); memcpy(out + 3, "ARES SD ", 8);
      put16(out + 11, 512); out[13] = SecPerClus; put16(out + 14, Reserved); out[16] = 2;
      out[21] = 0xf8; put16(out + 24, 63); put16(out + 26, 255); put32(out + 28, (u32)PartStart);
      put32(out + 32, (u32)(count - PartStart)); put32(out + 36, fatSectors); put32(out + 44, rootCluster);
      put16(out + 48, 1); put16(out + 50, 6); out[64] = 0x80; out[66] = 0x29; put32(out + 67, 0x20261221);
      memcpy(out + 71, "NO NAME    ", 11); memcpy(out + 82, "FAT32   ", 8);
      out[510] = 0x55; out[511] = 0xaa; return true;
    }
    if(s == 1 || s == 7) {                     //FSInfo
      put32(out, 0x41615252); put32(out + 484, 0x61417272);
      put32(out + 488, clusters - nextFree); put32(out + 492, 2 + nextFree); put32(out + 508, 0xaa550000); return true;
    }
    if(lba < fatStart()) return true;
    if(lba < dataStart()) {                    //either FAT
      u64 i = (lba - fatStart()) % fatSectors;
      for(u32 k = 0; k < 128; k++) { u64 c = i * 128 + k; if(c < fat.size()) put32(out + 4 * k, fat[c]); }
      return true;
    }
    u64 c = 2 + (lba - dataStart()) / SecPerClus;
    u64 within = ((lba - dataStart()) % SecPerClus) * 512;
    auto it = std::upper_bound(extents.begin(), extents.end(), (u32)c, [](u32 v, const Extent& e) { return v < e.first; });
    if(it == extents.begin()) return true;
    --it;
    if(c >= (u64)it->first + it->count) return true;
    u64 off = (c - it->first) * SecPerClus * 512 + within;
    if(it->host.empty()) {                     //a directory
      if(off < it->bytes.size()) memcpy(out, it->bytes.data() + off, std::min<u64>(512, it->bytes.size() - off));
      return true;
    }
    if(off >= it->size) return true;
    if(openHost != it->host) { if(openFile) fclose(openFile); openFile = fopen(it->host.c_str(), "rb"); openHost = it->host; }
    if(!openFile) return true;
    fseek(openFile, (long)off, SEEK_SET);
    size_t got = fread(out, 1, (size_t)std::min<u64>(512, it->size - off), openFile); (void)got;
    return true;
  }
};
