// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
// NFSv2 over UDP on the loaded track's media (see nfsd.h).
//
// File handles are 32 bytes: "FDJ2", an index into a table of the paths
// handed out (relative to the root; 0 is the root itself), the file's size,
// whether it's a directory, the root's generation and a random per-boot
// number, so a handle from before setRoot() or a reboot reads as stale
// (the path table is rebuilt in a different order, so an old index would
// name another file). The index doubles as the file id.
#include "nfsd.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_netif_ip_addr.h"
#include "lwip/sockets.h"

namespace nfsd {
namespace {
const char* TAG = "nfsd";

constexpr uint16_t kPortmapPort = 111, kRpcPort = 2049;
constexpr uint32_t PROG_PORTMAP = 100000, PROG_NFS = 100003, PROG_MOUNT = 100005;
constexpr uint32_t NFS_OK = 0, NFSERR_NOENT = 2, NFSERR_IO = 5, NFSERR_NOTDIR = 20, NFSERR_STALE = 70;
constexpr uint32_t kMaxRead = 8192;          // freedj-3000 reads 8 KB at a time; more goes out in fragments
constexpr size_t kMaxHandles = 4096;

uint8_t* in;                                 // 1200 bytes, PSRAM (internal RAM is short)
uint8_t* out;                                // kMaxRead + 256, PSRAM

// The root, as set by setRoot() (any task); the server task picks it up.
std::mutex s_mu;
std::string s_pendingRoot;
std::atomic<uint32_t> s_pendingGen{1};
std::atomic<uint32_t> s_calls{0}, s_bytes{0};

// The server task's own state.
std::string root;
uint8_t gen;                                 // low byte of the generation in use
uint32_t boot;                               // random per boot: a handle from before a reboot is stale
std::vector<std::string> paths;              // index -> path relative to root ("" = root)
std::unordered_map<std::string, uint32_t> index;
FILE* open_f;                                // the file READ last, kept open
uint32_t open_idx = UINT32_MAX;

inline uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

struct Writer {
    uint8_t* p; int n;
    void u32(uint32_t v) { p[n] = v >> 24; p[n + 1] = v >> 16; p[n + 2] = v >> 8; p[n + 3] = v; n += 4; }
    void bytes(const void* b, int len) { memcpy(p + n, b, len); n += len; }
    void opaque(const void* b, int len) { u32(len); bytes(b, len); while (n & 3) p[n++] = 0; }
};

struct Reader {
    const uint8_t* p; int n, at;
    bool ok = true;
    uint32_t u32() { if (at + 4 > n) { ok = false; return 0; } const uint32_t v = be32(p + at); at += 4; return v; }
    const uint8_t* opaque(int& len) {
        len = (int)u32();
        if (!ok || len < 0 || at + len > n) { ok = false; return nullptr; }
        const uint8_t* b = p + at; at += (len + 3) & ~3; return b;
    }
    const uint8_t* fixed(int len) { if (at + len > n) { ok = false; return nullptr; } const uint8_t* b = p + at; at += len; return b; }
};

// A name off the wire: UTF-16LE, as players send it, else plain bytes.
void unwide(const uint8_t* b, int len, char* name, int max)
{
    bool wide = len >= 2 && !(len & 1);
    for (int i = 1; wide && i < len; i += 2) if (b[i]) wide = false;
    int n = 0;
    if (wide) for (int i = 0; i + 1 < len && n < max - 1; i += 2) name[n++] = (char)b[i];
    else for (int i = 0; i < len && n < max - 1; i++) name[n++] = (char)b[i];
    name[n] = 0;
}

void wide(Writer& w, const char* s)
{
    uint8_t b[512];
    int n = 0;
    for (; *s && n < (int)sizeof b - 1; s++) { b[n++] = (uint8_t)*s; b[n++] = 0; }
    w.opaque(b, n);
}

struct Handle { uint32_t idx, size; bool dir; };

// The index of a path, added if new; UINT32_MAX when the table is full.
uint32_t idxOf(const std::string& rel)
{
    auto it = index.find(rel);
    if (it != index.end()) return it->second;
    if (paths.size() >= kMaxHandles) return UINT32_MAX;
    paths.push_back(rel);
    index.emplace(rel, (uint32_t)paths.size() - 1);
    return (uint32_t)paths.size() - 1;
}

void put_fh(Writer& w, const Handle& h)
{
    uint8_t f[32] = {'F', 'D', 'J', '2'};
    for (int i = 0; i < 4; i++) {
        f[4 + i] = (uint8_t)(h.idx >> (24 - 8 * i));
        f[8 + i] = (uint8_t)(h.size >> (24 - 8 * i));
    }
    f[12] = h.dir;
    f[13] = gen;
    for (int i = 0; i < 4; i++) f[14 + i] = (uint8_t)(boot >> (24 - 8 * i));
    w.bytes(f, 32);
}

bool get_fh(Reader& r, Handle& h)
{
    const uint8_t* f = r.fixed(32);
    if (!f || memcmp(f, "FDJ2", 4) || f[13] != gen || be32(f + 14) != boot || root.empty()) return false;
    h = Handle{be32(f + 4), be32(f + 8), f[12] != 0};
    return h.idx < paths.size();
}

// A path's handle from the file system; false if it isn't there.
bool handleFor(const std::string& rel, Handle& h)
{
    struct stat st;
    if (stat((root + rel).c_str(), &st)) return false;
    h.idx = idxOf(rel);
    if (h.idx == UINT32_MAX) return false;
    h.dir = S_ISDIR(st.st_mode);
    h.size = h.dir ? 0 : (uint32_t)st.st_size;
    return true;
}

void fattr(Writer& w, const Handle& h)
{
    w.u32(h.dir ? 2 : 1);                            // NFDIR / NFREG
    w.u32(h.dir ? 0040555 : 0100444);                // mode: read-only
    w.u32(1); w.u32(0); w.u32(0);                    // nlink uid gid
    w.u32(h.size);
    w.u32(8192);                                     // blocksize
    w.u32(0);                                        // rdev
    w.u32((h.size + 511) / 512);                     // blocks
    w.u32(1);                                        // fsid
    w.u32(h.idx + 1);                                // fileid (the root is 1)
    for (int i = 0; i < 6; i++) w.u32(0);            // atime mtime ctime
}

// The RPC reply header: accepted, AUTH_NULL verifier, and `stat`
// (0 SUCCESS, 1 PROG_UNAVAIL, 3 PROC_UNAVAIL).
void reply_head(Writer& w, uint32_t xid, uint32_t stat)
{
    w.u32(xid); w.u32(1); w.u32(0); w.u32(0); w.u32(0); w.u32(stat);
}

void closeOpen()
{
    if (open_f) fclose(open_f);
    open_f = nullptr;
    open_idx = UINT32_MAX;
}

int nfs_call(uint32_t proc, Reader& r, Writer& w)
{
    Handle h;
    switch (proc) {
    case 0: return 0;                                // NULL
    case 1:                                          // GETATTR
        if (!get_fh(r, h)) { w.u32(NFSERR_STALE); return 0; }
        w.u32(NFS_OK); fattr(w, h); return 0;
    case 4: {                                        // LOOKUP
        int len; const uint8_t* b;
        if (!get_fh(r, h) || !(b = r.opaque(len))) { w.u32(NFSERR_STALE); return 0; }
        if (!h.dir) { w.u32(NFSERR_NOTDIR); return 0; }
        char name[256];
        unwide(b, len, name, sizeof name);
        std::string rel = paths[h.idx];
        if (!strcmp(name, "..")) { const size_t s = rel.rfind('/'); rel = s == std::string::npos ? "" : rel.substr(0, s); }
        else if (strcmp(name, ".")) { if (strchr(name, '/')) { w.u32(NFSERR_NOENT); return 0; } rel += "/"; rel += name; }
        Handle c;
        if (!handleFor(rel, c)) { w.u32(NFSERR_NOENT); return 0; }
        w.u32(NFS_OK); put_fh(w, c); fattr(w, c); return 0;
    }
    case 6: {                                        // READ
        if (!get_fh(r, h)) { w.u32(NFSERR_STALE); return 0; }
        const uint32_t off = r.u32(), want = r.u32();
        if (h.dir) { w.u32(NFSERR_IO); return 0; }
        uint32_t n = want < kMaxRead ? want : kMaxRead;
        if (off >= h.size) n = 0; else if (n > h.size - off) n = h.size - off;
        if (open_idx != h.idx) {
            closeOpen();
            if (!(open_f = fopen((root + paths[h.idx]).c_str(), "rb"))) { w.u32(NFSERR_IO); return 0; }
            open_idx = h.idx;
        }
        w.u32(NFS_OK); fattr(w, h);
        w.u32(n);
        const size_t got = n && !fseek(open_f, off, SEEK_SET) ? fread(w.p + w.n, 1, n, open_f) : 0;
        if (got != n) { closeOpen(); w.n = 0; return -1; }   // a read error: say nothing, the client retries
        w.n += (int)got;
        while (w.n & 3) w.p[w.n++] = 0;
        s_bytes += got;
        return 0;
    }
    case 16: {                                       // READDIR: cookie = the next entry's index
        if (!get_fh(r, h)) { w.u32(NFSERR_STALE); return 0; }
        const uint32_t cookie = r.u32(), count = r.u32();
        if (!h.dir) { w.u32(NFSERR_NOTDIR); return 0; }
        const std::string rel = paths[h.idx];
        DIR* d = opendir((root + rel).c_str());
        if (!d) { w.u32(NFSERR_IO); return 0; }
        w.u32(NFS_OK);
        const int limit = w.n + (int)(count < 1000 ? count : 1000) - 8;
        uint32_t i = 0;
        bool eof = true;
        while (struct dirent* e = readdir(d)) {
            if (i++ < cookie) continue;
            const int need = 4 + 4 + 4 + (((int)strlen(e->d_name) * 2 + 3) & ~3) + 4;
            if (w.n + need > limit) { eof = false; break; }
            const uint32_t id = idxOf(rel + "/" + e->d_name);
            w.u32(1); w.u32(id == UINT32_MAX ? 0x80000000u | i : id + 1); wide(w, e->d_name); w.u32(i);
        }
        closedir(d);
        w.u32(0); w.u32(eof);
        return 0;
    }
    case 17:                                         // STATFS
        w.u32(NFS_OK); w.u32(8192); w.u32(32768); w.u32(1u << 20); w.u32(0); w.u32(0);
        return 0;
    default: return 1;                               // PROC_UNAVAIL
    }
}

int mount_call(uint32_t proc, Reader& r, Writer& w, uint32_t from)
{
    switch (proc) {
    case 0: case 3: return 0;                        // NULL, UMNT
    case 1: {                                        // MNT: any name mounts the media
        int len;
        const uint8_t* b = r.opaque(len);
        char name[64] = "";
        if (b) unwide(b, len, name, sizeof name);
        ESP_LOGI(TAG, "MNT %s from " IPSTR "%s", name, IP2STR((esp_ip4_addr_t*)&from), root.empty() ? ": nothing loaded" : "");
        if (root.empty()) { w.u32(NFSERR_NOENT); return 0; }
        w.u32(0); put_fh(w, Handle{0, 0, true}); return 0;
    }
    case 5: {                                        // EXPORT: "/C/" to the link-local net, as a player names it
        const uint8_t e[] = {'/', 0, 'C', 0, '/', 0};
        w.u32(1); w.opaque(e, sizeof e);
        const char group[] = "169.254.0.0/255.255.0.0";
        w.u32(1); w.opaque(group, sizeof group - 1); w.u32(0);
        w.u32(0);
        return 0;
    }
    default: return 1;
    }
}

int portmap_call(uint32_t proc, Reader& r, Writer& w)
{
    switch (proc) {
    case 0: return 0;
    case 3: {                                        // GETPORT
        const uint32_t prog = r.u32(); r.u32(); const uint32_t prot = r.u32();
        w.u32((prog == PROG_NFS || prog == PROG_MOUNT) && prot == 17 ? kRpcPort : 0);
        return 0;
    }
    default: return 1;
    }
}

void serve(int sock, bool portmap)
{
    sockaddr_in from;
    socklen_t fl = sizeof from;
    const int n = recvfrom(sock, in, 1200, 0, (sockaddr*)&from, &fl);
    if (n < 24) return;
    Reader r{in, n, 0};
    const uint32_t xid = r.u32();
    if (r.u32() != 0 || r.u32() != 2) return;        // a CALL, RPC version 2
    const uint32_t prog = r.u32(), vers = r.u32(), proc = r.u32();
    int len;
    r.u32(); r.opaque(len);                          // credentials: any
    r.u32(); r.opaque(len);                          // verifier
    if (!r.ok) return;
    Writer w{out, 0};
    reply_head(w, xid, 0);
    const int body = w.n;
    int st;
    if (portmap && prog == PROG_PORTMAP) st = portmap_call(proc, r, w);
    else if (!portmap && prog == PROG_NFS && vers == 2) st = nfs_call(proc, r, w);
    else if (!portmap && prog == PROG_MOUNT && vers == 1) st = mount_call(proc, r, w, from.sin_addr.s_addr);
    else st = 2;
    if (st < 0) return;
    if (st > 0) { w.n = body - 4; w.u32(st == 1 ? 3 : 1); }    // PROC_UNAVAIL / PROG_UNAVAIL, no body
    s_calls++;
    sendto(sock, out, w.n, 0, (sockaddr*)&from, fl);
}

int udpSocket(uint16_t port)
{
    const int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) return -1;
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (sockaddr*)&a, sizeof a) != 0) { ESP_LOGE(TAG, "bind %u failed", port); close(s); return -1; }
    return s;
}

void task(void*)
{
    boot = esp_random();
    in = (uint8_t*)heap_caps_malloc(1200, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    out = (uint8_t*)heap_caps_malloc(kMaxRead + 256, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!in || !out) { ESP_LOGE(TAG, "no memory: not serving"); vTaskDelete(nullptr); }
    const int pm = udpSocket(kPortmapPort), rpc = udpSocket(kRpcPort);
    if (pm < 0 || rpc < 0) { ESP_LOGE(TAG, "no sockets: not serving"); vTaskDelete(nullptr); }
    ESP_LOGI(TAG, "portmap UDP %u, mount + nfs UDP %u: the loaded track's media as /C/", kPortmapPort, kRpcPort);
    uint32_t seen = 0;
    for (;;) {
        const uint32_t g = s_pendingGen.load();
        if (g != seen) {                             // a new root: forget every handle
            seen = g;
            closeOpen();
            std::lock_guard<std::mutex> lock(s_mu);
            root = s_pendingRoot;
            gen = (uint8_t)g;
            paths.assign(1, "");
            index.clear();
            index.emplace("", 0);
        }
        fd_set rd;
        FD_ZERO(&rd);
        FD_SET(pm, &rd); FD_SET(rpc, &rd);
        timeval tv = {0, 200000};
        if (select((pm > rpc ? pm : rpc) + 1, &rd, nullptr, nullptr, &tv) <= 0) {
            closeOpen();                             // idle: don't hold a file the stick may lose
            continue;
        }
        if (FD_ISSET(rpc, &rd)) serve(rpc, false);
        if (FD_ISSET(pm, &rd)) serve(pm, true);
    }
}
} // namespace

void begin()
{
    xTaskCreatePinnedToCore(task, "nfsd", 6144, nullptr, 3, nullptr, 0);
}

void setRoot(const char* r)
{
    {
        std::lock_guard<std::mutex> lock(s_mu);
        const std::string next = r ? r : "";
        if (next == s_pendingRoot) return;
        s_pendingRoot = next;
    }
    s_pendingGen++;
    ESP_LOGI(TAG, "serving %s", r && *r ? r : "nothing");
}

void summary(char* out_, int n)
{
    std::lock_guard<std::mutex> lock(s_mu);
    snprintf(out_, n, "nfs %s: %u calls, %u KB read", s_pendingRoot.empty() ? "(nothing)" : s_pendingRoot.c_str(),
             (unsigned)s_calls.load(), (unsigned)(s_bytes.load() / 1024));
}
} // namespace nfsd
