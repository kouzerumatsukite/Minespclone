// Minimal mocks of the Arduino / ESPAsyncWebServer surface used by device_files.h (host test only).
#pragma once
#include <string>
#include <algorithm>
#include <iterator>
#include <vector>
#include <map>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <cstdint>
namespace fs=std::filesystem;
struct String{std::string s;String(){}String(const char*c):s(c){}String(std::string x):s(std::move(x)){}String(unsigned long v):s(std::to_string(v)){}
 unsigned length()const{return s.size();}char operator[](unsigned i)const{return s[i];}const char*c_str()const{return s.c_str();}
 bool endsWith(const char*e)const{size_t n=strlen(e);return s.size()>=n&&s.compare(s.size()-n,n,e)==0;}void remove(unsigned i){s.erase(i);}
 bool operator!=(const char*c)const{return s!=c;}bool operator==(const char*c)const{return s==c;}};
static std::string g_root;  // LittleFS root on the host
struct File{fs::path p;bool open=false,dir=false;std::ifstream in;std::vector<fs::path> kids;size_t kid=0;
 explicit operator bool()const{return open;}bool isDirectory()const{return dir;}size_t size(){return dir?0:fs::file_size(p);}void close(){open=false;in.close();}
 bool seek(uint32_t o){in.clear();in.seekg(o);return (bool)in;}int read(uint8_t*b,size_t n){in.read((char*)b,n);return (int)in.gcount();}
 String name()const{return String(p.filename().string());}
 File openNextFile(){File f;if(kid<kids.size()){f.p=kids[kid++];f.open=true;f.dir=fs::is_directory(f.p);}return f;}};
struct Dir{std::vector<fs::path> kids;int i=-1;bool next(){return ++i<(int)kids.size();}String fileName(){return String(kids[i].filename().string());}
 size_t fileSize(){return fs::is_directory(kids[i])?0:fs::file_size(kids[i]);}bool isDirectory(){return fs::is_directory(kids[i]);}};
struct FSInfo{size_t totalBytes=1000000,usedBytes=1234;};
struct FSMock{
 fs::path rp(const String&p)const{return fs::path(g_root)/p.s.substr(1);}
 bool exists(const String&p)const{return fs::exists(rp(p));}
 File open(const String&p,const char* =""){File f;f.p=rp(p);if(!fs::exists(f.p))return f;f.open=true;f.dir=fs::is_directory(f.p);
  if(f.dir){for(auto&e:fs::directory_iterator(f.p))f.kids.push_back(e.path());std::sort(f.kids.begin(),f.kids.end());}else f.in.open(f.p,std::ios::binary);return f;}
 Dir openDir(const String&p){Dir d;for(auto&e:fs::directory_iterator(rp(p)))d.kids.push_back(e.path());std::sort(d.kids.begin(),d.kids.end());return d;}
 bool info(FSInfo&i){i=FSInfo();return true;}size_t totalBytes(){return 1000000;}size_t usedBytes(){return 1234;}};
static FSMock LittleFS;
struct ESPm{uint32_t getFreeHeap(){return g_heap;}static uint32_t g_heap;};
static struct{uint32_t g_heap_=30000;uint32_t getFreeHeap(){return g_heap_;}} ESP;
struct AsyncWebServerResponse{std::string body;int code=200;std::string type;std::map<std::string,std::string> hdr;void addHeader(const char*k,const String&v){hdr[k]=v.s;}};
struct AsyncResponseStream:AsyncWebServerResponse{
 size_t write(const uint8_t*b,size_t n){body.append((const char*)b,n);return n;}
 size_t print(const char*c){body+=c;return strlen(c);}
 size_t printf(const char*f,...){char b[512];va_list a;va_start(a,f);int n=vsnprintf(b,sizeof b,f,a);va_end(a);body+=b;return n;}};
struct Param{String v;const String&value()const{return v;}};
struct AsyncWebServerRequest{std::map<std::string,Param> q;int sentCode=0;std::string sentBody;AsyncWebServerResponse* resp=nullptr;bool authed=true;std::vector<AsyncResponseStream*> own;
 bool hasParam(const char*k)const{return q.count(k)>0;}const Param* getParam(const char*k)const{return &q.at(k);}
 AsyncResponseStream* beginResponseStream(const char*t){auto*s=new AsyncResponseStream;s->type=t;return s;}
 AsyncWebServerResponse* beginResponse(int c,const char*t,const char*b){auto*r=new AsyncWebServerResponse;r->code=c;r->type=t;r->body=b;return r;}
 AsyncWebServerResponse* beginResponse(FSMock&f,const String&p,const char*t,bool dl){auto*r=new AsyncWebServerResponse;r->type=t;std::ifstream in(f.rp(p),std::ios::binary);r->body.assign(std::istreambuf_iterator<char>(in),{});r->hdr["download"]=dl?"1":"0";return r;}
 void send(int c,const char*,const char*b){sentCode=c;sentBody=b;}
 void send(AsyncWebServerResponse*r){sentCode=r->code;sentBody=r->body;resp=r;}
 void send_P(int c,const char*,const char*b){sentCode=c;sentBody=b;}};
struct Srv{std::map<std::string,void(*)(AsyncWebServerRequest*)> routes;std::vector<std::string> order;
 template<class F> void on(const char*p,int,F f){routes[p]=f;order.push_back(p);}
 // Mirrors ESPAsyncWebServer's AsyncCallbackWebHandler::canHandle(): a handler for "/x" ALSO matches
 // "/x/anything", and the first registered match wins. So register a page route AFTER its sub-routes.
 void(*dispatch(const std::string&url)const)(AsyncWebServerRequest*){
  for(auto&u:order)if(u==url||url.compare(0,u.size()+1,u+"/")==0)return routes.at(u);return nullptr;}};
enum{HTTP_GET=1};
#define PROGMEM
static Srv http_server;
enum{STATE_PLAYING=1,STATE_MENU=0};static int app_state=STATE_PLAYING;
static bool adminAuth(AsyncWebServerRequest*r){return r->authed;}
