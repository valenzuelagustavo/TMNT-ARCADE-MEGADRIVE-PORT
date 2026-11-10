#include <stdio.h>
#include "game/extract.h"
int main(int argc,char**argv){ const char*e=game_assets_extract(argv[1],argv[2]); if(e){fprintf(stderr,"%s\n",e);return 1;} return 0; }
