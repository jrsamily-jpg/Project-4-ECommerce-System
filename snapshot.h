#pragma once
#include "store.h"
#include <sstream>

inline std::string quoted(const std::string& value) {
    std::string out="\"";
    const char hex[]="0123456789abcdef";
    for (unsigned char c:value) {
        if (c=='"' || c=='\\') out+='\\';
        if (c<32) { out+="\\u00"; out+=hex[c>>4]; out+=hex[c&15]; }
        else out+=char(c);
    }
    return out+'"';
}

inline std::string rankings(MaxHeap heap,int limit) {
    std::ostringstream out; out<<"[";
    for (int i=0;i<limit && !heap.empty();++i) {
        auto [score,id]=heap.pop();
        if (i) out<<",";
        out<<"{\"id\":"<<-id<<",\"score\":"<<score<<"}";
    }
    return out.str()+"]";
}

inline std::string orderJson(const Order& order) {
    std::ostringstream out; out<<"{\"buyer\":"<<order.customer<<",\"lines\":[";
    bool first=true;
    for (auto& line:order.lines) {
        if (!first) out<<",";
        first=false;
        out<<"{\"id\":"<<line.id<<",\"qty\":"<<line.quantity<<",\"name\":"<<quoted(line.name)
           <<",\"cents\":"<<line.cents<<"}";
    }
    return out.str()+"]}";
}

inline std::string snapshot(ECommerceSystem& store,const std::string& sort) {
    std::ostringstream out;
    out<<"{\"threshold\":"<<store.threshold<<",\"products\":[";
    std::vector<Product> products;
    if (sort=="name") {
        for (int id:store.byName()) products.push_back(store.get(id));
    } else products=store.sorted(sort);
    bool first=true;
    for (auto& p:products) {
        if (!first) out<<",";
        first=false;
        out<<"{\"id\":"<<p.id<<",\"name\":"<<quoted(p.name)<<",\"stock\":"<<p.stock
           <<",\"cents\":"<<p.cents<<",\"sold\":"<<p.sold<<"}";
    }
    out<<"],\"customers\":["; first=true;
    for (auto& [id,c]:store.buyers()) {
        if (!first) out<<",";
        first=false;
        out<<"{\"id\":"<<id<<",\"name\":"<<quoted(c.name)<<",\"history\":[";
        for (size_t i=0;i<c.history.size();++i) { if (i) out<<","; out<<orderJson(c.history[i]); }
        out<<"]}";
    }
    out<<"],\"queue\":["; first=true;
    store.orders().each([&](const Order& order){ if (!first) out<<","; first=false; out<<orderJson(order); });
    out<<"],\"top\":"<<rankings(store.top(),5)<<"}";
    return out.str();
}
inline std::string related(ECommerceSystem& store,int id) {
    std::ostringstream out; out<<"{\"ranked\":"<<rankings(store.recommend(id),10)<<",\"pairs\":[";
    bool first=true;
    for (auto [other,count]:store.neighbors(id)) {
        if (!first) out<<",";
        first=false; out<<"{\"id\":"<<other<<",\"count\":"<<count<<"}";
    }
    for (bool bfs:{true,false}) {
        out<<"],"<<quoted(bfs?"bfs":"dfs")<<":[";
        first=true; for(int v:store.explore(id,bfs)) { if(!first) out<<","; first=false; out<<v; }
    }
    return out.str()+"]}";
}
