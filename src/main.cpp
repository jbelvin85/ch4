#include "game.h"

int main(int argc,char** argv){
    Game g;
    if(!g.init(argc,argv)) return 1;
    g.run();
    g.shutdown();
    return 0;
}
