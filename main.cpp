#include "commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
int main(int argc,char** argv) {
    ECommerceSystem shop;
    if (argc>2) { std::cerr<<"Usage: store [dataset-file | --empty]\n"; return 2; }
    if (argc!=2 || std::string(argv[1])!="--empty") {
        std::ifstream seed(argc==2?argv[1]:"data/campus.txt"); std::string line; int n=0;
        if (!seed) { std::cerr<<"Cannot open dataset\n"; return 2; }
        // Suppress the ordinary command transcript during seed replay.
        std::ostringstream quiet;
        try { while (std::getline(seed,line)) { ++n; execute(shop,line,quiet); } }
        catch (const std::exception& e) { std::cerr<<"Dataset line "<<n<<": "<<e.what()<<'\n'; return 2; }
    }
    std::cout<<"Store ready. Type help for commands.\n";
    std::string line;
    while (std::getline(std::cin,line) && line!="quit") {
        try { execute(shop,line,std::cout); } catch (const std::exception& e) { std::cout<<"ERROR "<<e.what()<<'\n'; }
    }
}
