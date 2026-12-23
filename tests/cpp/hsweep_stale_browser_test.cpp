// Issue #160, browser configuration (ENGINE_BROWSER_LIMITS, Render Lab default 64-shared mode).
#define ENGINE_BROWSER_LIMITS 1
#include "hsweep_stale_cache.h"
int main(int argc,char **argv){return hsstale::run("browser",argc,argv);}
