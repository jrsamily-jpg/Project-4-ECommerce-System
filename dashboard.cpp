#include "commands.h"
#include "snapshot.h"
#include <sqlite3.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <csignal>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
struct Database {
    sqlite3* db=nullptr;
    explicit Database(const char* path) {
        if (sqlite3_open(path,&db)!=SQLITE_OK) throw std::runtime_error("Cannot open database");
        sqlite3_busy_timeout(db,3000);
    }
    ~Database(){ sqlite3_close(db); }
    void run(const char* sql) {
        if (sqlite3_exec(db,sql,nullptr,nullptr,nullptr)!=SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db));
    }
};
struct Statement {
    sqlite3_stmt* s=nullptr;
    Statement(Database& d,const char* sql) {
        if(sqlite3_prepare_v2(d.db,sql,-1,&s,nullptr)!=SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(d.db));
    }
    ~Statement(){ sqlite3_finalize(s); }
    void bind(int i,const std::string& value) {
        if(sqlite3_bind_text(s,i,value.c_str(),-1,SQLITE_TRANSIENT)!=SQLITE_OK) throw std::runtime_error("database bind failed");
    }
    bool row() {
        int r=sqlite3_step(s); if(r==SQLITE_ROW) return true;
        if(r!=SQLITE_DONE) throw std::runtime_error("database operation failed");
        return false;
    }
    std::string str(int i) { return reinterpret_cast<const char*>(sqlite3_column_text(s,i)); }
};
struct Transaction {
    Database& db; bool done=false;
    explicit Transaction(Database& d):db(d){ db.run("BEGIN IMMEDIATE"); }
    void commit(){db.run("COMMIT");done=true;}
    ~Transaction(){if(!done) sqlite3_exec(db.db,"ROLLBACK",nullptr,nullptr,nullptr);}
};
void append(Database& db,const std::string& key,const std::string& cmd,const std::string& error) {
    Statement s(db,"INSERT INTO events(request,cmd,error) VALUES(?,?,?)");
    s.bind(1,key);s.bind(2,cmd);s.bind(3,error);s.row();
}
void initialize(Database& db) {
    Transaction tx(db);
    db.run("CREATE TABLE IF NOT EXISTS events(seq INTEGER PRIMARY KEY, request TEXT UNIQUE NOT NULL,cmd TEXT NOT NULL,error TEXT NOT NULL)");
    Statement count(db,"SELECT count(*) FROM events");count.row();
    if (sqlite3_column_int(count.s,0)==0) {
        std::ifstream file("data/campus.txt");require(bool(file),"missing campus dataset");
        ECommerceSystem store;std::ostringstream sink;std::string line;int n=0;
        while(std::getline(file,line)) {
            execute(store,line,sink);append(db,"seed-"+std::to_string(++n),line,"");
        }
    }
    tx.commit();
}
// Replay committed events in order. A rejected process still consumed the FIFO head.
void restore(Database& db,ECommerceSystem& store) {
    Statement rows(db,"SELECT cmd,error FROM events ORDER BY seq");
    std::ostringstream sink;
    while(rows.row()) {
        std::string error;
        try {execute(store,rows.str(0),sink);} catch(const std::runtime_error& e){error=e.what();}
        require(error==rows.str(1),"database replay mismatch");
        sink.str("");sink.clear();
    }
}
struct Response {int status;std::string type,body;};
Response message(int code,const std::string& msg){return {code,"application/json","{\"message\":"+quoted(msg)+"}"};}
Response mutate(Database& db,const std::string& command,const std::string& key) {
    require(key.size()==36 && key.find_first_not_of("0123456789abcdef-")==std::string::npos,"invalid request ID");
    require(!command.empty() && command.size()<8192,"invalid command length");
    for(unsigned char c:command) require(c>=32 && c!=127,"invalid command character");
    std::istringstream in(command);std::string op;in>>op;
    static const std::set<std::string> allowed{"add","update","remove","customer","order","process","threshold"};
    require(allowed.count(op),"unsupported operation");
    Transaction tx(db);
    Statement prior(db,"SELECT cmd,error FROM events WHERE request=?");prior.bind(1,key);
    if(prior.row()) {
        require(prior.str(0)==command,"request ID already used");
        auto error=prior.str(1);return message(error.empty()?200:409,error.empty()?"Already saved":error);
    }
    ECommerceSystem store;restore(db,store);std::ostringstream output;std::string error;
    try {execute(store,command,output);} catch(const std::runtime_error& e){
        // Fulfillment failures dequeue the invalid order. Syntax and validation failures do not change state.
        error=e.what();
        if(command!="process" || (error!="insufficient stock" && error!="unknown product")) return message(400,error);
    }
    append(db,key,command,error);tx.commit();
    return message(error.empty()?200:409,error.empty()?output.str():error);
}
Response route(Database& db,const std::string& method,const std::string& path,const std::map<std::string,std::string>& headers,const std::string& body) {
    if(method=="POST" && path=="/api/actions") {
        auto key=headers.find("x-request-id");require(key!=headers.end(),"missing request ID");
        return mutate(db,body,key->second);
    }
    if(method!="GET") return message(405,"Unsupported method");
    if(path=="/api/health") return message(200,"Campus Store");
    if(path.rfind("/api/state?sort=",0)==0 || path.rfind("/api/related?id=",0)==0) {
        ECommerceSystem store;restore(db,store);
        if(path.rfind("/api/state?sort=",0)==0) return {200,"application/json",snapshot(store,path.substr(16))};
        auto token=path.substr(16);require(!token.empty() && token.find_first_not_of("0123456789")==std::string::npos,"invalid product ID");
        return {200,"application/json",related(store,std::stoi(token))};
    }
    static const std::map<std::string,std::pair<std::string,std::string>> assets{
        {"/",{"index.html","text/html; charset=utf-8"}},{"/app.js",{"app.js","text/javascript"}},
        {"/style.css",{"style.css","text/css"}}};
    auto it=assets.find(path); if(it==assets.end()) return message(404,"Page not found");
    std::ifstream file("web/"+it->second.first);require(bool(file),"missing dashboard file");
    std::ostringstream content;content<<file.rdbuf();return {200,it->second.second,content.str()};
}
Response readRequest(int socket,Database& db,int port) {
    std::string data;char buf[4096];
    auto readChunk=[&](){ auto n=recv(socket,buf,sizeof(buf),0);require(n>0,"incomplete request");data.append(buf,n); };
    while(data.find("\r\n\r\n")==std::string::npos){require(data.size()<16384,"headers too large");readChunk();}
    auto end=data.find("\r\n\r\n");std::istringstream head(data.substr(0,end));
    std::string method,path,version,line;head>>method>>path>>version;std::getline(head,line);
    std::map<std::string,std::string> headers;
    while(std::getline(head,line)) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        auto pos=line.find(':');require(pos!=std::string::npos,"invalid header");
        auto name=line.substr(0,pos),v=line.substr(pos+1);
        for(char& c:name) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        v.erase(0,v.find_first_not_of(" \t"));headers[name]=v;
    }
    auto host="127.0.0.1:"+std::to_string(port);
    require(headers["host"]==host || headers["host"]=="localhost:"+std::to_string(port),"invalid host");
    if(headers.count("origin")) require(headers["origin"]=="http://"+headers["host"],"invalid origin");
    auto len=headers.count("content-length")?std::stoul(headers.at("content-length")):0;
    require(len<=8192,"request too large");
    while(data.size()-end-4<len) readChunk();
    return route(db,method,path,headers,data.substr(end+4,len));
}
}
int main(int argc,char** argv) {
    try {
        int port=argc>1?std::stoi(argv[1]):8765;
        require(port>0 && port<=65535,"invalid port");
        Database db(argc>2?argv[2]:"data/store.sqlite3");initialize(db);
        int server=socket(AF_INET,SOCK_STREAM,0);require(server>=0,"cannot create local socket");
        int yes=1;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(port);addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        require(bind(server,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0,"cannot bind localhost port");
        require(listen(server,32)==0,"cannot listen");
        std::signal(SIGPIPE,SIG_IGN);std::cout<<"Campus Store running at http://127.0.0.1:"<<port<<std::endl;
        while(true) {
            int client=accept(server,nullptr,nullptr);if(client<0) continue;
            timeval timeout{3,0};setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
            setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));
            Response r;
            try {r=readRequest(client,db,port);} catch(const std::exception& e){r=message(400,e.what());}
            std::string wire="HTTP/1.1 "+std::to_string(r.status)+(r.status==200?" OK":" Error")+"\r\nContent-Type: "+r.type+
                "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nContent-Length: "+std::to_string(r.body.size())+"\r\n\r\n"+r.body;
            size_t pos=0;while(pos<wire.size()){auto sent=send(client,wire.data()+pos,wire.size()-pos,0);if(sent<=0) break;pos+=sent;}
            close(client);
        }
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
