#include "mock.h"
#ifndef TESTS_FILES_DIR
#define TESTS_FILES_DIR "tests/files"
#endif
#include <algorithm>
#include <iterator>
#include "../../firmware/minespclone/src/net/device_files.h"
static int fails=0;
#define CHECK(c) do{if(!(c)){++fails;printf("FAIL line %d: %s\n",__LINE__,#c);}}while(0)
static AsyncWebServerRequest run(const char*route,std::map<std::string,std::string> q,bool auth=true,int method=HTTP_GET){AsyncWebServerRequest r;r.authed=auth;r.path=route;for(auto&kv:q)r.q[kv.first]=Param{String(kv.second.c_str())};
 if(!auth){r.sentCode=401;return r;} auto h=msc_routes.find(route,method);if(!h){r.sentCode=404;return r;}h(&r);return r;}
static AsyncWebServerRequest post(const char*route,std::map<std::string,std::string> q){return run(route,q,true,HTTP_POST);}
// V63bm helpers: PX1 stream decode / encode, and a whole upload (body in 50 B pieces, then the request handler).
static std::vector<uint8_t> g_src;static size_t g_rp;static int rdv(void*){return g_rp<g_src.size()?g_src[g_rp++]:-1;}
static std::string px1Decode(const std::string&b,bool*err=nullptr){g_src.assign(b.begin(),b.end());g_rp=0;static px1::Decoder d;d.begin(rdv,nullptr);std::string o;int c;while((c=d.get())>=0)o+=(char)c;if(err)*err=d.error;return o;}
static std::string px1Encode(const std::string&t){static px1::Encoder e;e.reset();std::string o((const char*)px1::FILE_MAGIC,6);uint8_t blk[px1::MAX_BLOCK_BYTES];
 for(size_t p=0;p<t.size();){p+=e.append((const uint8_t*)t.data()+p,(uint32_t)(t.size()-p));if(!e.space()||p==t.size()){uint32_t n=e.encodeBlock(blk);o.append((const char*)blk,n);}}return o;}
static AsyncWebServerRequest upload(const std::string&path,const std::string&body,size_t size,bool overwrite=false){AsyncWebServerRequest r;r.path="/files/api/upload";
 r.q["path"]=Param{String(path.c_str())};r.q["size"]=Param{String((unsigned long)size)};if(overwrite)r.q["overwrite"]=Param{String("1")};
 for(size_t i=0;i<body.size()||i==0;i+=50){const size_t n=std::min<size_t>(50,body.size()-i);filesUploadBody(&r,(uint8_t*)body.data()+i,n,i,body.size());if(body.empty())break;}
 msc_routes.find("/files/api/upload",HTTP_POST)(&r);return r;}
static std::string readAll(const std::string&p){std::ifstream f(g_root+p,std::ios::binary);return std::string((std::istreambuf_iterator<char>(f)),{});}
static const char* g_active="";static const char* activeLog(){return g_active;}
static uint32_t g_cap=0;static bool usage(uint32_t&t,uint32_t&u){if(!g_cap)return false;t=g_cap;u=0;return true;}
int main(int argc,char**argv){(void)argc;g_root=argv[1];fileRoutes();
 CHECK(msc_routes.n==10);
 {auto r=run("/files/api/nope",{});CHECK(r.sentCode==404);}   // exact-path routes: no page fallback for unknown API paths
 {auto r=run("/files/",{});CHECK(r.sentCode==200);}            // single trailing slash tolerated
 {auto r=run("/files/api/list",{{"dir","/"}});printf("root list: %d %s\n",r.sentCode,r.sentBody.c_str());CHECK(r.sentCode==200);CHECK(r.sentBody.find("\"n\":\"w0\"")!=std::string::npos&&r.sentBody.find("\"running\":1")!=std::string::npos);}
 {auto r=run("/files/api/list",{{"dir","/w0"}});printf("w0 list: %s\n",r.sentBody.c_str());CHECK(r.sentBody.find("meta.bin")!=std::string::npos);}
 {auto r=run("/files/api/list",{{"dir","/w0"},{"start","3"}});printf("w0 page2: %s\n",r.sentBody.c_str());}
 // pagination: dir with 70 files
 fs::create_directories(g_root+"/big");for(int i=0;i<70;i++){std::ofstream(g_root+"/big/f"+std::to_string(100+i))<<"x";}
 {auto r=run("/files/api/list",{{"dir","/big"}});CHECK(std::count(r.sentBody.begin(),r.sentBody.end(),'{')==33);CHECK(r.sentBody.find("\"more\":1")!=std::string::npos);
  auto r2=run("/files/api/list",{{"dir","/big"},{"start","64"}});CHECK(r2.sentBody.find("\"more\":0")!=std::string::npos);printf("big pages ok (%zu B first page)\n",r.sentBody.size());}
 for(const char*bad:{"/..","/w0/../x","/w0//a","w0","/a\"b","/a%00","/aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","/w0/\\x"}){auto r=run("/files/api/list",{{"dir",bad}});CHECK(r.sentCode==400);}
 {auto r=run("/files/api/list",{{"dir","/nope"}});CHECK(r.sentCode==404);}
 {auto r=run("/files/api/list",{{"dir","/"}},false);CHECK(r.sentCode==401);}
 ESP.g_heap_=5000;{auto r=run("/files/api/list",{{"dir","/"}});CHECK(r.sentCode==503);auto r2=run("/files/api/read",{{"path","/w0/meta.bin"}});CHECK(r2.sentCode==503);}ESP.g_heap_=30000;
 // stat / read / download vs the real bytes
 std::ifstream in(g_root+"/w0/meta.bin",std::ios::binary);std::string real((std::istreambuf_iterator<char>(in)),{});
 {auto r=run("/files/api/stat",{{"path","/w0/meta.bin"}});printf("stat: %s\n",r.sentBody.c_str());CHECK(r.sentBody.find("\"size\":"+std::to_string(real.size()))!=std::string::npos);}
 {auto r=run("/files/api/stat",{{"path","/w0"}});CHECK(r.sentBody.find("\"dir\":1")!=std::string::npos);}
 {auto r=run("/files/api/read",{{"path","/w0/meta.bin"},{"off","8"},{"len","16"}});CHECK(r.sentBody==real.substr(8,16));CHECK(r.resp->hdr["X-File-Size"]==std::to_string(real.size()));}
 {auto r=run("/files/api/read",{{"path","/w0/meta.bin"},{"off","999999"},{"len","16"}});CHECK(r.sentBody.empty());}
 {auto r=run("/files/api/read",{{"path","/w0/meta.bin"},{"off","40"},{"len","100"}});CHECK(r.sentBody==real.substr(40));}
 {auto r=run("/files/api/read",{{"path","/w0"}});CHECK(r.sentCode==404);}
 {std::string big,bigName;for(auto&e:fs::directory_iterator(g_root+"/w0"))if(fs::is_regular_file(e.path())&&fs::file_size(e.path())>big.size()){std::ifstream f(e.path(),std::ios::binary);big.assign(std::istreambuf_iterator<char>(f),{});bigName=e.path().filename().string();}
  CHECK(!big.empty());const std::string bp="/w0/"+bigName;
  std::string got;for(unsigned long off=0;off<big.size();off+=1024){auto r=run("/files/api/read",{{"path",bp},{"off",std::to_string(off)},{"len","99999"}});got+=r.sentBody;}
  // V63df: the offset checks below need a file over 100 B; the .r55 fixtures were missing from git (ignored by *.r55).
  if(big.size()<=100){fprintf(stderr,"FAIL: fixtures/w0 has no file over 100 B (largest %s, %zu B): are the .r55 region fixtures missing? See .gitignore.\n",bigName.c_str(),big.size());return 1;}
  CHECK(got==big);printf("paged read of %s (%zu B) reassembled ok\n",bigName.c_str(),big.size());
  auto d=run("/files/api/download",{{"path",bp},{"px1","0"}});CHECK(d.sentBody==big&&d.resp->hdr["download"]=="1"&&d.resp->hdr["X-PX1"]=="0");
  // V63bm: default download is a PX1 stream of the file, also from an offset
  auto z=run("/files/api/download",{{"path",bp}});bool err=true;CHECK(z.resp->hdr["X-PX1"]=="1"&&px1Decode(z.sentBody,&err)==big&&!err);
  printf("px1 download of %s: %zu B raw -> %zu B in flight\n",bigName.c_str(),big.size(),z.sentBody.size());
  auto zo=run("/files/api/download",{{"path",bp},{"off","100"}});CHECK(px1Decode(zo.sentBody)==big.substr(100)&&zo.resp->hdr["X-Offset"]=="100");
  auto ro=run("/files/api/download",{{"path",bp},{"off","100"},{"px1","0"}});CHECK(ro.sentBody==big.substr(100));
  ESP.g_heap_=FILES_MIN_HEAP+1000;auto lo=run("/files/api/download",{{"path",bp}});CHECK(lo.resp->hdr["X-PX1"]=="0"&&lo.sentBody==big);ESP.g_heap_=30000;   // encoder does not fit: raw
  {std::string txt;for(int i=0;i<300;i++)txt+="[chunk] generated "+std::to_string(i%7)+",1,"+std::to_string(i%5)+" in 2400 us\n";std::ofstream(g_root+"/w0/log.txt")<<txt;
   auto t=run("/files/api/download",{{"path","/w0/log.txt"}});CHECK(px1Decode(t.sentBody)==txt);printf("px1 download of a log: %zu B -> %zu B in flight\n",txt.size(),t.sentBody.size());
   std::ofstream(g_root+"/w0/s.px1")<<"PX1Lxx";auto q=run("/files/api/download",{{"path","/w0/s.px1"}});CHECK(q.resp->hdr["X-PX1"]=="0"&&q.sentBody=="PX1Lxx");   // already PX1: as is
   fs::remove(g_root+"/w0/log.txt");fs::remove(g_root+"/w0/s.px1");}}
 {auto r=run("/files/api/download",{{"path","/w0"}});CHECK(r.sentCode==404);}
 {auto r=run("/files",{});CHECK(r.sentCode==200&&r.sentBody.find("Minespclone Files")!=std::string::npos);}
 // ---- V63bm: file operations (queued, run by the main loop), read-only while a world runs
 files_active_log=activeLog;flashguard::testUsage=usage;
 app_state=STATE_PLAYING;
 {auto r=post("/files/api/op",{{"op","mkdir"},{"path","/new"}});CHECK(r.sentCode==423);}
 {auto r=upload("/w0/up.bin",px1Encode("abc"),3);CHECK(r.sentCode==423&&!fs::exists(g_root+"/w0/up.bin"));}
 app_state=STATE_MENU;
 auto op=[&](std::map<std::string,std::string> q){auto r=post("/files/api/op",q);if(r.sentCode==202)filesServiceOps();return r;};
 auto status=[&](){return run("/files/api/opstatus",{}).sentBody;};
 {auto r=op({{"op","mkdir"},{"path","/new"}});CHECK(r.sentCode==202&&fs::is_directory(g_root+"/new"));CHECK(status().find("\"state\":3")!=std::string::npos&&status().find("\"ok\":1")!=std::string::npos);}
 {auto r=op({{"op","mkdir"},{"path","/new"}});CHECK(r.sentCode==409);}
 {auto r=op({{"op","mkdir"},{"path","/nope/x"}});CHECK(r.sentCode==404);}
 {auto r=op({{"op","copy"},{"path","/w0"},{"to","/new/w0c"}});CHECK(r.sentCode==202);bool same=true;size_t n=0;
  for(auto&e:fs::directory_iterator(g_root+"/w0")){++n;const std::string nm=e.path().filename().string();if(readAll("/w0/"+nm)!=readAll("/new/w0c/"+nm))same=false;}
  CHECK(same&&n>0);printf("copied /w0 (%zu files) -> /new/w0c: %s\n",n,status().c_str());}
 {auto r=op({{"op","copy"},{"path","/w0"},{"to","/new/w0c"}});CHECK(r.sentCode==409);}           // target exists
 {auto r=op({{"op","move"},{"path","/new"},{"to","/new/inner"}});CHECK(r.sentCode==400);}          // into itself
 {auto r=op({{"op","move"},{"path","/new/w0c"},{"to","/new/w0m"}});CHECK(r.sentCode==202&&fs::exists(g_root+"/new/w0m/meta.bin")&&!fs::exists(g_root+"/new/w0c"));}
 {auto r=op({{"op","delete"},{"path","/"}});CHECK(r.sentCode==400);}
 // the session log being recorded (and its folder) cannot be deleted or moved; copying it is fine
 fs::create_directories(g_root+"/logs");std::ofstream(g_root+"/logs/session_000002.px1")<<"x";g_active="/logs/session_000002.px1";
 {auto r=op({{"op","delete"},{"path","/logs"}});CHECK(r.sentCode==423);auto r2=op({{"op","move"},{"path","/logs/session_000002.px1"},{"to","/logs/a.px1"}});CHECK(r2.sentCode==423);
  auto r3=op({{"op","copy"},{"path","/logs/session_000002.px1"},{"to","/logs/copy.px1"}});CHECK(r3.sentCode==202&&fs::exists(g_root+"/logs/copy.px1"));}
 {auto r=op({{"op","delete"},{"path","/logs/session_00000"}});CHECK(r.sentCode==404);}             // prefix of the active log is not it
 g_active="";
 // copy refused when it would eat the 128 KB reserve
 #ifndef ESP32   /* the ESP32 variant reads the mock's fixed LittleFS.totalBytes(), not the test probe */
 g_cap=100000;{auto r=op({{"op","copy"},{"path","/w0"},{"to","/new/w0x"}});CHECK(r.sentCode==202&&status().find("\"ok\":0")!=std::string::npos&&!fs::exists(g_root+"/new/w0x"));}g_cap=0;
 #endif
 // busy: a queued op blocks the next one until the main loop has run it
 {auto r=post("/files/api/op",{{"op","mkdir"},{"path","/q1"}});auto r2=post("/files/api/op",{{"op","mkdir"},{"path","/q2"}});CHECK(r.sentCode==202&&r2.sentCode==409);filesServiceOps();CHECK(fs::exists(g_root+"/q1"));}
 // world started between queueing and running: nothing happens
 {auto r=post("/files/api/op",{{"op","delete"},{"path","/q1"}});app_state=STATE_PLAYING;filesServiceOps();app_state=STATE_MENU;CHECK(r.sentCode==202&&fs::exists(g_root+"/q1")&&status().find("\"ok\":0")!=std::string::npos);}
 {auto r=op({{"op","delete"},{"path","/new"}});CHECK(r.sentCode==202&&!fs::exists(g_root+"/new"));}
 // ---- V63bm: PX1 upload
 {std::string content;for(int i=0;i<5000;i++)content+=(char)("abcdefgh \n"[i%10]+(i%97==0));
  auto r=upload("/q1/up.txt",px1Encode(content),content.size());CHECK(r.sentCode==200&&readAll("/q1/up.txt")==content&&!fs::exists(g_root+"/.upload.part"));
  printf("upload %zu B as %zu B PX1: %d %s\n",content.size(),px1Encode(content).size(),r.sentCode,r.sentBody.c_str());
  auto again=upload("/q1/up.txt",px1Encode("new"),3);CHECK(again.sentCode==400&&readAll("/q1/up.txt")==content);         // exists, no overwrite
  auto ow=upload("/q1/up.txt",px1Encode("new"),3,true);CHECK(ow.sentCode==200&&readAll("/q1/up.txt")=="new");
  {auto f=upload("/q1",px1Encode("x"),1);CHECK(f.sentCode==400&&f.sentBody.find("A folder has that name")!=std::string::npos);}   // V63du: was 423 (first letter 'A')
  {auto m=upload("/nodir/x.txt",px1Encode("x"),1);CHECK(m.sentCode==400&&m.sentBody=="Upload failed: Target folder missing");}
  std::string bin;for(int i=0;i<3000;i++)bin+=(char)(i*131+7);auto b=upload("/q1/b.bin",px1Encode(bin),bin.size());CHECK(b.sentCode==200&&readAll("/q1/b.bin")==bin);
  std::string bad=px1Encode(content);bad[40]^=0x55;auto c=upload("/q1/bad.txt",bad,content.size());CHECK(c.sentCode==400&&!fs::exists(g_root+"/q1/bad.txt")&&!fs::exists(g_root+"/.upload.part"));
  const std::string whole=px1Encode(content);auto t=upload("/q1/torn.txt",whole.substr(0,whole.size()-10),content.size());   // V63cr: cut relative (PX1-K packs this into ~150 B)CHECK(t.sentCode==400&&!fs::exists(g_root+"/q1/torn.txt"));
  auto m=upload("/q1/size.txt",px1Encode(content),content.size()+1);CHECK(m.sentCode==400&&!fs::exists(g_root+"/q1/size.txt"));
  auto nm=upload("/q1/raw.txt","PLAIN TEXT, not PX1",19);CHECK(nm.sentCode==400);
  auto e=upload("/q1/empty.txt",px1Encode(""),0);CHECK(e.sentCode==200&&fs::exists(g_root+"/q1/empty.txt")&&readAll("/q1/empty.txt").empty());
  g_active="/q1/up.txt";auto al=upload("/q1/up.txt",px1Encode("z"),1,true);CHECK(al.sentCode==400&&readAll("/q1/up.txt")=="new");g_active="";
  printf("upload failure replies: %s | %s | %s\n",c.sentBody.c_str(),t.sentBody.c_str(),m.sentBody.c_str());}
 // the page's JS encoder output is byte-identical to tests/files/px1/sample_cpp.px1 (page_test.js checks that)
 {std::ifstream a(std::string(TESTS_FILES_DIR)+"/px1/sample_cpp.px1",std::ios::binary),b(std::string(TESTS_FILES_DIR)+"/px1/sample.txt",std::ios::binary);
  std::string z((std::istreambuf_iterator<char>(a)),{}),t((std::istreambuf_iterator<char>(b)),{});auto r=upload("/q1/sample.txt",z,t.size());
  CHECK(!z.empty()&&r.sentCode==200&&readAll("/q1/sample.txt")==t);printf("page-encoded upload: %zu B PX1 -> %zu B file\n",z.size(),t.size());}
 {auto r=op({{"op","delete"},{"path","/q1"}});CHECK(r.sentCode==202&&!fs::exists(g_root+"/q1"));}
 // ---- V63bo: bundle = all small files of a folder in one PX1 stream
 {auto parse=[&](const std::string& raw,std::map<std::string,std::string>& out,uint32_t& next){size_t p=0;next=0;bool ended=false;
    while(p<raw.size()){char t=raw[p];if(t=='E'){memcpy(&next,raw.data()+p+1,4);p+=5;ended=true;break;}if(t!='F')return false;
     uint8_t nl=(uint8_t)raw[p+1];std::string name=raw.substr(p+2,nl);uint32_t sz;memcpy(&sz,raw.data()+p+2+nl,4);out[name]=raw.substr(p+6+nl,sz);p+=6+nl+sz;}
    return ended&&p==raw.size();};
  std::map<std::string,std::string> want;size_t wantN=0;for(auto&e:fs::directory_iterator(g_root+"/w0"))if(fs::is_regular_file(e)&&fs::file_size(e)<=16384){want[e.path().filename().string()]=readAll("/w0/"+e.path().filename().string());++wantN;}
  std::map<std::string,std::string> got;uint32_t next=0;
  auto b=run("/files/api/bundle",{{"dir","/w0"}});bool err=true;const std::string raw=px1Decode(b.sentBody,&err);
  CHECK(b.sentCode==200&&!err&&parse(raw,got,next)&&next==0xFFFFFFFFu&&got==want);
  size_t rawFiles=0;for(auto&kv:want)rawFiles+=kv.second.size();
  printf("bundle /w0: %zu small files, %zu B of data, %zu B in flight (1 request)\n",wantN,rawFiles,b.sentBody.size());
  // paging: 2 files per request, resume from next
  std::map<std::string,std::string> paged;uint32_t start=0;int reqs=0;
  for(;reqs<100;++reqs){auto q=run("/files/api/bundle",{{"dir","/w0"},{"start",std::to_string(start)},{"max","2"}});uint32_t nx;std::map<std::string,std::string> part;
   CHECK(parse(px1Decode(q.sentBody),part,nx));CHECK(part.size()<=2);paged.insert(part.begin(),part.end());if(nx==0xFFFFFFFFu)break;CHECK(nx>start);start=nx;}
  CHECK(paged==want);printf("bundle /w0 paged by 2: %d requests\n",reqs+1);
  // files over `small` are left out (fetched one by one); sub-folders are skipped
  auto sm=run("/files/api/bundle",{{"dir","/w0"},{"small","100"}});std::map<std::string,std::string> s2;uint32_t n2;CHECK(parse(px1Decode(sm.sentBody),s2,n2));
  for(auto&kv:s2)CHECK(kv.second.size()<=100);
  auto root=run("/files/api/bundle",{{"dir","/"}});std::map<std::string,std::string> s3;uint32_t n3;CHECK(parse(px1Decode(root.sentBody),s3,n3)&&!s3.count("w0"));
  CHECK(run("/files/api/bundle",{{"dir","/nope"}}).sentCode==404);
  ESP.g_heap_=FILES_MIN_HEAP+1000;CHECK(run("/files/api/bundle",{{"dir","/w0"}}).sentCode==503);ESP.g_heap_=30000;}
 // ---- live log view: flush request reaches the main loop flag
 files_log_flush_req=false;{auto r=post("/files/api/logflush",{});CHECK(r.sentCode==204&&files_log_flush_req);}
 {auto r=run("/files/api/list",{{"dir","/"}});CHECK(r.sentBody.find("\"log\":\"\"")!=std::string::npos);}
 printf(fails?"C++ HANDLER TESTS FAILED (%d)\n":"C++ handler tests passed\n",fails);return fails?1:0;}
