#pragma once
#include <map>
#include <vector>
#include <string>
#include <cstring>
class Preferences {std::string ns;bool ro=false;using Bytes=std::vector<unsigned char>;static std::map<std::string,Bytes>& store(){static std::map<std::string,Bytes> s;return s;}public:bool begin(const char*n,bool readOnly=false){ns=n;ro=readOnly;return true;}void end(){}size_t getBytesLength(const char*k){auto &s=store();auto i=s.find(ns+":"+k);return i==s.end()?0:i->second.size();}size_t getBytes(const char*k,void*p,size_t n){auto &s=store();auto i=s.find(ns+":"+k);if(i==s.end()||i->second.size()>n)return 0;memcpy(p,i->second.data(),i->second.size());return i->second.size();}size_t putBytes(const char*k,const void*p,size_t n){if(ro)return 0;auto b=(const unsigned char*)p;store()[ns+":"+k]=Bytes(b,b+n);return n;}};
