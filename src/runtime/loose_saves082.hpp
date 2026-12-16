#pragma once
// Build 082: back to ordinary save files (the pre-074 layout). The first boot
// of 082 that finds the native PSP save copies every file it holds (the exact
// bytes of profile-0N.sav.*, gifts.cfg.*, world-state.cfg.*, ...) next to the
// game as plain files, verifies each one, and only then writes the marker. With
// the marker present the native save is never read or written again; it stays
// on the Memory Stick untouched as a recovery copy. An interrupted export has no
// marker and is simply repeated from the unchanged native save.
#include "native_state_archive072.hpp"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

namespace LooseSaves082 {
inline constexpr const char* Marker="saves-loose082.flag";
inline constexpr const char* TempSuffix=".x082";

struct FileOps {
    std::FILE*(*open)(const char*,const char*)=nullptr;
    int(*remove)(const char*)=nullptr;
    int(*rename)(const char*,const char*)=nullptr;
};

inline bool exists(const FileOps& ops,const std::string& path) {
    std::FILE* f=ops.open(path.c_str(),"rb");
    if (!f) return false;
    std::fclose(f);return true;
}
// Whole-file compare against the expected bytes (and nothing after them).
inline bool matches(const FileOps& ops,const std::string& path,const NativeState072::Bytes& bytes) {
    std::FILE* f=ops.open(path.c_str(),"rb");
    if (!f) return false;
    bool ok=true;unsigned char buffer[512];std::size_t at=0;
    for (;;) {
        const std::size_t n=std::fread(buffer,1,sizeof buffer,f);
        if (!n) break;
        if (at+n>bytes.size() || std::memcmp(buffer,bytes.data()+at,n)) { ok=false;break; }
        at+=n;
    }
    ok=ok && !std::ferror(f) && at==bytes.size();
    return std::fclose(f)==0 && ok;
}
inline bool writeAll(const FileOps& ops,const std::string& path,const void* data,std::size_t size) {
    std::FILE* f=ops.open(path.c_str(),"wb");
    if (!f) return false;
    const bool wrote=!size || std::fwrite(data,1,size,f)==size;
    const bool flushed=std::fflush(f)==0;
    return std::fclose(f)==0 && wrote && flushed;
}
// root ends with '/'. Returns false on the first failure (no marker written).
inline bool exportArchive(const NativeState072::Archive& archive,const std::string& root,const FileOps& ops,unsigned& written) {
    written=0;
    for (std::size_t i=0;i<archive.size();++i) {
        const char* name=archive.nameAt(i);
        const NativeState072::Bytes* bytes=name?archive.get(name):nullptr;
        if (!bytes) { errno=EIO;return false; }
        const std::string target=root+name,temp=target+TempSuffix;
        if (!writeAll(ops,temp,bytes->data(),bytes->size()) || !matches(ops,temp,*bytes)) return false;
        if (exists(ops,target) && ops.remove(target.c_str())!=0) return false;
        if (ops.rename(temp.c_str(),target.c_str())!=0 || !matches(ops,target,*bytes)) return false;
        ++written;
    }
    return true;
}
inline bool writeMarker(const FileOps& ops,const std::string& root,unsigned long long generation,unsigned entries) {
    char text[96];
    const int n=std::snprintf(text,sizeof text,"loose-saves=082\ngeneration=%llu\nentries=%u\n",generation,entries);
    if (n<=0 || static_cast<std::size_t>(n)>=sizeof text) return false;
    return writeAll(ops,root+Marker,text,static_cast<std::size_t>(n)) && exists(ops,root+Marker);
}
}
