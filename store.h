#pragma once
#include "structures.h"
#include <map>
#include <set>
#include <ostream>

struct Product { int id, cents, stock; std::string name; long long sold=0; };
struct Line { int id, quantity, cents; std::string name; };
struct Order { int customer; std::vector<Line> lines; };
struct Customer { std::string name; std::vector<Order> history; };
inline void require(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}

class ProductGraph {
    // Ordered neighbor maps keep traversal reproducible. Weight counts baskets.
    std::map<int,std::map<int,long long>> adj;
public:
    void connect(int a,int b) { ++adj[a][b]; ++adj[b][a]; }
    void erase(int id) {
        for (auto edge:adj[id]) adj[edge.first].erase(id);
        adj.erase(id);
    }
    const std::map<int,long long>& neighbors(int id) const {
        static const std::map<int,long long> empty;
        auto it=adj.find(id); return it==adj.end()?empty:it->second;
    }
    std::vector<int> explore(int start,bool breadth) const {
        Queue<int> queue; Stack<int> stack; std::set<int> seen;
        if (breadth) seen.insert(start);
        auto visit=[&](int id){ if (breadth) queue.push(id); else stack.push(id); };
        visit(start); std::vector<int> out;
        while (breadth ? !queue.empty() : !stack.empty()) {
            int id=breadth?queue.pop():stack.pop();
            if (!breadth && !seen.insert(id).second) continue;
            out.push_back(id);
            for (auto edge:neighbors(id))
                if (breadth ? seen.insert(edge.first).second : !seen.count(edge.first)) visit(edge.first);
        }
        return out;
    }
};

class ECommerceSystem {
    std::vector<Product> catalog;
    IdTable<std::size_t> index;
    NameTree names;
    std::set<int> retired;
    ProductGraph graph;
    std::map<int,Customer> customers;
    Queue<Order> pending;
    Stack<int> viewed;
    static void valid(int id,int cents,int stock,const std::string& name) {
        require(id>0 && cents>=0 && stock>=0 && name.find_first_not_of(" \t")!=std::string::npos,"invalid product");
    }
public:
    int threshold=5;
    Product& get(int id) {
        auto* pos=index.find(id); require(pos,"unknown product"); return catalog[*pos];
    }
    void add(Product p) {
        valid(p.id,p.cents,p.stock,p.name);
        require(!index.find(p.id) && !retired.count(p.id),"ID already used");
        index.put(p.id,catalog.size()); names.insert(p.name,p.id); catalog.push_back(p);
    }
    void update(Product p) {
        valid(p.id,p.cents,p.stock,p.name); auto& old=get(p.id);
        if (old.name!=p.name) { names.erase(old.name,p.id); names.insert(p.name,p.id); }
        p.sold=old.sold; old=std::move(p);
    }
    void remove(int id) {
        auto p=get(id); auto pos=*index.find(id);
        names.erase(p.name,id); graph.erase(id); retired.insert(id);
        catalog[pos]=catalog.back(); index.put(catalog[pos].id,pos); catalog.pop_back(); index.erase(id);
    }
    void customer(int id,std::string name) {
        require(id>0 && !name.empty() && !customers.count(id),"invalid or duplicate customer");
        customers.emplace(id,Customer{name,{}});
    }
    void queue(int customer,const std::vector<std::pair<int,int>>& items) {
        require(customers.count(customer),"unknown customer"); require(!items.empty(),"empty basket");
        std::set<int> seen; Order order{customer,{}};
        for (auto [id,q]:items) {
            get(id); require(q>0 && seen.insert(id).second,"invalid quantity or duplicate item");
            order.lines.push_back({id,q,0,{}});
        }
        pending.push(std::move(order));
    }
    Order process() {
        auto order=pending.pop();
        // Validate every line before committing any stock, sales or relationships.
        for (auto& line:order.lines) {
            auto& p=get(line.id); require(p.stock>=line.quantity,"insufficient stock");
            line.cents=p.cents; line.name=p.name;
        }
        for (std::size_t i=0;i<order.lines.size();++i) {
            auto line=order.lines[i]; auto& p=get(line.id);
            p.stock-=line.quantity; p.sold+=line.quantity;
            for (std::size_t j=0;j<i;++j) graph.connect(p.id,order.lines[j].id);
        }
        customers.at(order.customer).history.push_back(order); return order;
    }
    auto& history(int id) { require(customers.count(id),"unknown customer"); return customers.at(id).history; }
    auto byName(const std::string* name=nullptr) const { return names.ordered(name); }
    auto sorted(const std::string& key) const {
        require(key=="price" || key=="stock" || key=="sales","unknown sort key");
        auto out=catalog;
        mergeSort(out,[&](const Product& a,const Product& b){
            if (key=="price" && a.cents!=b.cents) return a.cents<b.cents;
            if (key=="stock" && a.stock!=b.stock) return a.stock>b.stock;
            if (key=="sales" && a.sold!=b.sold) return a.sold>b.sold;
            return a.id<b.id;
        }); return out;
    }
    MaxHeap top() const {
        std::vector<Rank> ranks; for (auto& p:catalog) ranks.emplace_back(p.sold,-p.id);
        return MaxHeap(std::move(ranks));
    }
    auto neighbors(int id) { get(id); return graph.neighbors(id); }
    auto explore(int id,bool bfs) { get(id); return graph.explore(id,bfs); }
    MaxHeap recommend(int id) {
        get(id); std::map<int,long long> scores;
        for (auto [mid,w]:graph.neighbors(id)) {
            scores[mid]+=2*w;
            for (auto [end,v]:graph.neighbors(mid))
                if (end!=id) scores[end]+=std::min(w,v);
        }
        std::vector<Rank> ranks;
        for (auto [candidate,score]:scores)
            if (get(candidate).stock>0) ranks.emplace_back(score,-candidate);
        return MaxHeap(std::move(ranks));
    }
    void view(int id) { get(id); viewed.push(id); }
    int recent() {
        while (!viewed.empty()) { int id=viewed.pop(); if (index.find(id)) return id; }
        throw std::runtime_error("no recent views");
    }
    const auto& buyers() const { return customers; }
    const auto& orders() const { return pending; }
    const auto& products() const { return catalog; }
};
