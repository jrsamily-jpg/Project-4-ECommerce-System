#include "store.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

int number(std::istream& in) {
    std::string token; require(bool(in>>token),"expected integer");
    std::size_t end=0;
    try { int v=std::stoi(token,&end); if (end==token.size()) return v; }
    catch (const std::exception&) {}
    throw std::runtime_error("invalid integer");
}
void finish(std::istream& in) { in>>std::ws; require(in.eof(),"unexpected argument"); }
std::string rest(std::istream& in) {
    std::string s; std::getline(in>>std::ws,s); require(!s.empty(),"expected text"); return s;
}
void product(std::ostream& out,const Product& p) {
    out<<p.id<<" | "<<p.name<<" | $"<<p.cents/100<<'.'<<std::setw(2)
             <<std::setfill('0')<<p.cents%100<<" | stock "<<p.stock<<" | sold "<<p.sold<<'\n';
}
void alerts(std::ostream& out,const Product& p,int threshold) {
    if (p.stock<threshold) out<<"LOW "<<p.id<<" stock "<<p.stock<<'\n';
}
void execute(ECommerceSystem& shop,const std::string& row,std::ostream& out) {
    std::istringstream in(row); std::string cmd; in>>cmd;
    if (cmd.empty() || cmd[0]=='#') return;
    if (cmd=="add" || cmd=="update") {
        Product p{number(in),number(in),number(in),rest(in)};
        if (cmd=="add") shop.add(p); else shop.update(p);
        product(out,shop.get(p.id)); alerts(out,p,shop.threshold);
    } else if (cmd=="remove") {
        int id=number(in); finish(in); shop.remove(id); out<<"Removed "<<id<<'\n';
    } else if (cmd=="find" || cmd=="view") {
        int id=number(in); finish(in); if (cmd=="view") shop.view(id); product(out,shop.get(id));
    } else if (cmd=="recent") { finish(in); product(out,shop.get(shop.recent()));
    } else if (cmd=="name" || cmd=="catalog") {
        std::string name; if (cmd=="name") name=rest(in); else finish(in);
        auto ids=shop.byName(cmd=="name"?&name:nullptr);
        if (ids.empty()) out<<"No matches\n";
        for (int id:ids) product(out,shop.get(id));
    } else if (cmd=="sort") {
        std::string key; in>>key; finish(in); for (auto& p:shop.sorted(key)) product(out,p);
    } else if (cmd=="customer") {
        int id=number(in); shop.customer(id,rest(in)); out<<"Customer "<<id<<'\n';
    } else if (cmd=="order") {
        int customer=number(in); std::vector<std::pair<int,int>> items;
        while (!(in>>std::ws).eof()) { int id=number(in); items.emplace_back(id,number(in)); }
        shop.queue(customer,items); out<<"Queued for "<<customer<<'\n';
    } else if (cmd=="process") {
        finish(in); auto order=shop.process(); out<<"Purchased by "<<order.customer<<'\n';
        for (auto& line:order.lines) alerts(out,shop.get(line.id),shop.threshold);
    } else if (cmd=="history") {
        int id=number(in); finish(in); int sequence=0;
        for (auto& order:shop.history(id)) {
            out<<"Purchase "<<++sequence<<'\n';
            for (auto& l:order.lines) out<<l.id<<" "<<l.name<<" x"<<l.quantity<<" @ "<<l.cents<<" cents\n";
        }
        if (!sequence) out<<"No purchases\n";
    } else if (cmd=="top" || cmd=="recommend") {
        int id=0; if (cmd=="recommend") id=number(in);
        int k=number(in); finish(in); require(k>0,"k must be positive");
        auto heap=cmd=="top"?shop.top():shop.recommend(id);
        if (heap.empty()) out<<"No ranked products\n";
        while (k-->0 && !heap.empty()) {
            auto [score,neg]=heap.pop(); out<<score<<(cmd=="top"?" sold | ":" points | "); product(out,shop.get(-neg));
        }
    } else if (cmd=="pairs" || cmd=="bfs" || cmd=="dfs") {
        int id=number(in); finish(in);
        if (cmd=="pairs") {
            auto edges=shop.neighbors(id); if (edges.empty()) out<<"No pairs\n";
            for (auto [other,w]:edges) out<<id<<" + "<<other<<" | baskets "<<w<<'\n';
        } else { for (int v:shop.explore(id,cmd=="bfs")) out<<v<<" "; out<<'\n'; }
    } else if (cmd=="threshold") {
        int t=number(in); finish(in); require(t>=0,"negative threshold"); shop.threshold=t;
        out<<"Threshold "<<t<<'\n'; for (auto& p:shop.products()) alerts(out,p,t);
    } else if (cmd=="low") { finish(in); for (auto& p:shop.products()) alerts(out,p,shop.threshold);
    } else if (cmd=="help") {
        out<<"add/update ID CENTS STOCK NAME | remove/find/view ID | recent | name NAME | catalog\n"
                 <<"sort price/stock/sales | top K | recommend ID K | pairs/bfs/dfs ID\n"
                 <<"customer ID NAME | order CUSTOMER ID QTY [ID QTY ...] | process | history CUSTOMER\n"
                 <<"low | threshold N | help | quit\n";
    } else throw std::runtime_error("unknown command");
}
