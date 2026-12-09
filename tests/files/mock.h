// Minimal mocks of the Arduino / ESPAsyncWebServer surface used by device_files.h (host test only).
#pragma once
#include <string>
#define bit(b) (1UL << (b))   // V63bu: as in the ESP8266 core, so a clashing identifier fails here too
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
#include <functional>
#include <memory>
#include <new>
namespace fs=std::filesystem;
struct String{std::string s;String(){}String(const char*c):s(c){}String(std::string x):s(std::move(x)){}String(unsigned long v):s(std::to_string(v)){}
 unsigned length()const{return s.size();}char operator[](unsigned i)const{return s[i];}const char*c_str()const{return s.c_str();}
 bool endsWith(const char*e)const{size_t n=strlen(e);return s.size()>=n&&s.compare(s.size()-n,n,e)==0;}void remove(unsigned i){s.erase(i);}
 bool operator!=(const char*c)const{return s!=c;}bool operator==(const char*c)const{return s==c;}
 bool operator==(const String&o)const{return s==o.s;}bool operator!=(const String&o)const{return s!=o.s;}
 int lastIndexOf(char c)const{size_t i=s.rfind(c);return i==std::string::npos?-1:(int)i;}
 String substring(unsigned a)const{return String(s.substr(a));}String substring(unsigned a,unsigned b)const{return String(s.substr(a,b-a));}
 String operator+(const String&o)const{return String(s+o.s);}String operator+(const char*o)const{return String(s+o);}
 friend String operator+(const char*a,const String&b){return String(std::string(a)+b.s);}};
static std::string g_root;  // LittleFS root on the host
static bool g_fail_writes=false;
struct File{fs::path p;bool open=false,dir=false,wr=false;std::shared_ptr<std::fstream> io=std::make_shared<std::fstream>();std::vector<fs::path> kids;size_t kid=0;
 explicit operator bool()const{return open;}bool isDirectory()const{return dir;}size_t size(){if(dir)return 0;if(wr)io->flush();return fs::file_size(p);}void close(){if(open)io->close();open=false;}
 bool seek(uint32_t o){io->clear();io->seekg(o);return (bool)*io&&o<=fs::file_size(p);}int read(uint8_t*b,size_t n){if(wr)return -1;io->read((char*)b,n);return (int)io->gcount();}
 int available(){if(wr||dir)return 0;auto pos=io->tellg();if(pos<0)return 0;return (int)(fs::file_size(p)-(size_t)pos);}
 size_t write(const uint8_t*b,size_t n){if(!wr)return 0;io->write((const char*)b,n);return (bool)*io?n:0;}
 String name()const{return String(p.filename().string());}
 File openNextFile(){File f;if(kid<kids.size()){f.p=kids[kid++];f.open=true;f.dir=fs::is_directory(f.p);}return f;}};
struct Dir{std::vector<fs::path> kids;int i=-1;bool next(){return ++i<(int)kids.size();}String fileName(){return String(kids[i].filename().string());}
 size_t fileSize(){return fs::is_directory(kids[i])?0:fs::file_size(kids[i]);}bool isDirectory(){return fs::is_directory(kids[i]);}};
struct FSInfo{size_t totalBytes=1000000,usedBytes=1234;};
struct FSMock{
 fs::path rp(const String&p)const{return fs::path(g_root)/p.s.substr(1);}
 bool exists(const String&p)const{return fs::exists(rp(p));}
 File open(const String&p,const char* mode=""){File f;f.p=rp(p);
  if(mode&&mode[0]=='w'){if(g_fail_writes||!fs::is_directory(f.p.parent_path()))return f;f.io->open(f.p,std::ios::binary|std::ios::out|std::ios::trunc);f.open=(bool)*f.io;f.wr=true;return f;}
  if(!fs::exists(f.p))return f;f.open=true;f.dir=fs::is_directory(f.p);
  if(f.dir){for(auto&e:fs::directory_iterator(f.p))f.kids.push_back(e.path());std::sort(f.kids.begin(),f.kids.end());}else f.io->open(f.p,std::ios::binary|std::ios::in);return f;}
 File open(const String&p,const char* mode,bool){return open(p,mode);}
 bool remove(const String&p){std::error_code e;return fs::is_regular_file(rp(p))&&fs::remove(rp(p),e);}
 bool rename(const String&a,const String&b){std::error_code e;if(!fs::exists(rp(a))||fs::exists(rp(b)))return false;fs::rename(rp(a),rp(b),e);return !e;}
 bool mkdir(const String&p){std::error_code e;return fs::create_directory(rp(p),e);}
 bool rmdir(const String&p){std::error_code e;return fs::is_directory(rp(p))&&fs::is_empty(rp(p))&&fs::remove(rp(p),e);}
 Dir openDir(const String&p){Dir d;for(auto&e:fs::directory_iterator(rp(p)))d.kids.push_back(e.path());std::sort(d.kids.begin(),d.kids.end());return d;}
 bool info(FSInfo&i){i=FSInfo();return true;}size_t totalBytes(){return 1000000;}size_t usedBytes(){return 1234;}};
static FSMock LittleFS;
struct ESPm{uint32_t getFreeHeap(){return g_heap;}static uint32_t g_heap;};
static struct{uint32_t g_heap_=30000;uint32_t getFreeHeap(){return g_heap_;}} ESP;
struct AsyncWebServerResponse{std::string body;int code=200;std::string type;std::map<std::string,std::string> hdr;std::function<size_t(uint8_t*,size_t,size_t)> chunk;
 void addHeader(const char*k,const String&v){hdr[k]=v.s;}virtual ~AsyncWebServerResponse(){}};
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
 void send(AsyncWebServerResponse*r){sentCode=r->code;resp=r;
  if(r->chunk){size_t idx=0;uint8_t b[97];for(;;){size_t n=r->chunk(b,sizeof b,idx);if(!n)break;r->body.append((const char*)b,n);idx+=n;}r->chunk=nullptr;}sentBody=r->body;}
 void send(int c){sentCode=c;sentBody.clear();}
 std::string path;String url()const{return String(path);}
 AsyncWebServerResponse* beginChunkedResponse(const char*t,std::function<size_t(uint8_t*,size_t,size_t)> f){auto*r=new AsyncWebServerResponse;r->type=t;r->chunk=f;return r;}
 void send_P(int c,const char*,const char*b){sentCode=c;sentBody=b;}};
enum{HTTP_GET=1,HTTP_POST=2};
#define PROGMEM
enum{STATE_PLAYING=1,STATE_MENU=0};static int app_state=STATE_PLAYING;
static bool adminAuth(AsyncWebServerRequest*r){return r->authed;}
static uint32_t g_ms=1000;static uint32_t millis(){return g_ms;}static uint32_t platformMicros(){return g_ms*1000u;}
static void platformYield(){}
#define platformLog(...) std::printf(__VA_ARGS__)
