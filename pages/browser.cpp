#include "../commands.h"
#include "../snapshot.h"
#include <fstream>
#include <memory>

// The hosted dashboard uses the same commands and JSON views as the native server.
static std::unique_ptr<ECommerceSystem> store;
static std::string result;
extern "C" {
const char* campus_init() {
    try {
        store=std::make_unique<ECommerceSystem>();
        std::ifstream seed("data/campus.txt");
        require(bool(seed),"Could not load the opening catalog");
        std::ostringstream ignored;
        std::string line;
        while (std::getline(seed,line)) execute(*store,line,ignored);
        result="{}";
    } catch(const std::exception& e) { result="{\"error\":"+quoted(e.what())+"}"; }
    return result.c_str();
}
const char* campus_query(const char* operation,const char* value) {
    try {
        const std::string op(operation);
        if (op=="state") result=snapshot(*store,value);
        else if (op=="related") result=related(*store,std::stoi(value));
        else if (op=="command") {
            std::ostringstream output;
            execute(*store,value,output);
            result="{\"message\":"+quoted(output.str())+"}";
        } else throw std::runtime_error("Unsupported operation");
    } catch(const std::exception& e) { result="{\"error\":"+quoted(e.what())+"}"; }
    return result.c_str();
}
}
