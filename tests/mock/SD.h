#pragma once
#include <cstdio>
#include <filesystem>
#include <string>
#include <memory>
#include <stdint.h>
#define FILE_READ "rb"
#define FILE_WRITE "ab"
inline size_t mockMaxRead=1024,mockMaxWrite=1024;
inline unsigned mockReadFail=0,mockWriteFail=0;
inline std::string mockRenameFailFrom;
struct File{std::shared_ptr<FILE> f;File(){}File(FILE*p):f(p,[](FILE *q){if(q)fclose(q);}){}explicit operator bool()const{return bool(f)&&f.get();}size_t size(){auto pos=ftell(f.get());fseek(f.get(),0,SEEK_END);auto n=ftell(f.get());fseek(f.get(),pos,SEEK_SET);return n;}size_t read(uint8_t*p,size_t n){if(n>mockMaxRead)return 0;if(mockReadFail){--mockReadFail;return 0;}return fread(p,1,n,f.get());}size_t write(const uint8_t*p,size_t n){if(n>mockMaxWrite)return 0;if(mockWriteFail){--mockWriteFail;return 0;}return fwrite(p,1,n,f.get());}void flush(){fflush(f.get());}void close(){f.reset();}};
struct FakeSD{unsigned opens=0;std::string root;std::string path(const char*p){return root+p;}File open(const char*p,const char*m){++opens;return File(fopen(path(p).c_str(),m));}bool exists(const char*p){return std::filesystem::exists(path(p));}bool mkdir(const char*p){return std::filesystem::create_directory(path(p));}bool remove(const char*p){return std::filesystem::remove(path(p));}bool rename(const char*a,const char*b){if(mockRenameFailFrom==a){mockRenameFailFrom.clear();return false;}std::error_code e;std::filesystem::rename(path(a),path(b),e);return !e;}};
extern FakeSD SD;
