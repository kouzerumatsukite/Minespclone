#include "mock.h"
#include <algorithm>
#include <iterator>
#include "../../firmware/minespclone/device_files.h"
static int fails=0;
#define CHECK(c) do{if(!(c)){++fails;printf("FAIL line %d: %s\n",__LINE__,#c);}}while(0)
static AsyncWebServerRequest run(const char*route,std::map<std::string,std::string> q,bool auth=true){AsyncWebServerRequest r;r.authed=auth;for(auto&kv:q)r.q[kv.first]=Param{String(kv.second.c_str())};
 if(!auth){r.sentCode=401;return r;} auto h=msc_routes.find(route,HTTP_GET);if(!h){r.sentCode=404;return r;}h(&r);return r;}
int main(int argc,char**argv){(void)argc;g_root=argv[1];fileRoutes();
 CHECK(msc_routes.n==5);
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
  CHECK(got==big);printf("paged read of %s (%zu B) reassembled ok\n",bigName.c_str(),big.size());
  auto d=run("/files/api/download",{{"path",bp}});CHECK(d.sentBody==big&&d.resp->hdr["download"]=="1");}
 {auto r=run("/files/api/download",{{"path","/w0"}});CHECK(r.sentCode==404);}
 {auto r=run("/files",{});CHECK(r.sentCode==200&&r.sentBody.find("Minespclone Files")!=std::string::npos);}
 printf(fails?"C++ HANDLER TESTS FAILED (%d)\n":"C++ handler tests passed\n",fails);return fails?1:0;}
