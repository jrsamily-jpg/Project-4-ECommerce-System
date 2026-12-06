#pragma once
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Separate chaining keeps all colliding keys. Double capacity at load one.
template<class T> class IdTable {
    using Entry = std::pair<int,T>;
    std::vector<std::vector<Entry>> buckets{16};
    std::size_t count = 0;
    auto& chain(int id) { return buckets[static_cast<unsigned>(id) % buckets.size()]; }
public:
    T* find(int id) {
        for (auto& entry : chain(id)) if (entry.first == id) return &entry.second;
        return nullptr;
    }
    void put(int id, T value) {
        if (auto* old = find(id)) { *old = std::move(value); return; }
        if (count == buckets.size()) {
            auto old = std::move(buckets);
            buckets.resize(old.size()*2);
            for (auto& bucket : old) for (auto& e : bucket)
                chain(e.first).push_back(std::move(e));
        }
        chain(id).emplace_back(id,std::move(value));
        ++count;
    }
    void erase(int id) {
        auto& bucket = chain(id);
        for (auto it=bucket.begin(); it!=bucket.end(); ++it)
            if (it->first==id) { bucket.erase(it); --count; return; }
    }
};

class NameTree {
    using Key = std::pair<std::string,int>;
    struct Node { Key key; std::unique_ptr<Node> left,right; explicit Node(Key k):key(std::move(k)){} };
    using Link = std::unique_ptr<Node>;
    Link root;
    Link& locate(const Key& key) {
        auto* link=&root;
        while (*link && (*link)->key!=key)
            link=key<(*link)->key ? &(*link)->left : &(*link)->right;
        return *link;
    }
    static void collect(const Link& n,const std::string* name,std::vector<int>& out) {
        if (!n) return;
        if (!name || *name<=n->key.first) collect(n->left,name,out);
        if (!name || *name==n->key.first) out.push_back(n->key.second);
        if (!name || *name>=n->key.first) collect(n->right,name,out);
    }
public:
    void insert(std::string name,int id) {
        Key k{name,id}; auto& slot=locate(k); if (!slot) slot=std::make_unique<Node>(k);
    }
    void erase(std::string name,int id) {
        auto& n=locate({name,id}); if (!n) return;
        if (n->left && n->right) {
            // Replace with the least key in the right subtree.
            auto* successor=&n->right;
            while ((*successor)->left) successor=&(*successor)->left;
            n->key=(*successor)->key;
            auto old=std::move(*successor); *successor=std::move(old->right);
        } else {
            auto old=std::move(n); n=old->left ? std::move(old->left) : std::move(old->right);
        }
    }
    std::vector<int> ordered(const std::string* name=nullptr) const {
        std::vector<int> out; collect(root,name,out); return out;
    }
};

template<class T> class Queue {
    struct Node { T value; std::unique_ptr<Node> next; explicit Node(T v):value(std::move(v)){} };
    std::unique_ptr<Node> head;
    Node* tail=nullptr;
public:
    template<class F> void each(F f) const {
        for (auto* n=head.get(); n; n=n->next.get()) f(n->value);
    }
    bool empty() const { return !head; }
    void push(T v) {
        auto node=std::make_unique<Node>(std::move(v)); auto* end=node.get();
        if (tail) tail->next=std::move(node); else head=std::move(node);
        tail=end;
    }
    T pop() {
        if (empty()) throw std::runtime_error("empty queue");
        auto old=std::move(head); head=std::move(old->next);
        if (!head) tail=nullptr;
        return std::move(old->value);
    }
};
template<class T> class Stack {
    std::vector<T> items;
public:
    bool empty() const { return items.empty(); }
    void push(T item) { items.push_back(std::move(item)); }
    T pop() {
        if (empty()) throw std::runtime_error("empty stack");
        T result=std::move(items.back()); items.pop_back(); return result;
    }
};

// Larger score wins. Negated ID makes lower product ID win ties.
using Rank=std::pair<long long,int>;
class MaxHeap {
    std::vector<Rank> a;
    void sink(std::size_t i) {
        while (2*i+1<a.size()) {
            auto child=2*i+1;
            if (child+1<a.size() && a[child]<a[child+1]) ++child;
            if (a[i]>=a[child]) break;
            std::swap(a[i],a[child]); i=child;
        }
    }
public:
    explicit MaxHeap(std::vector<Rank> rows):a(std::move(rows)) {
        for (auto i=a.size()/2;i>0;--i) sink(i-1);
    }
    bool empty() const { return a.empty(); }
    Rank pop() {
        if (empty()) throw std::runtime_error("empty heap");
        auto best=a.front(); a.front()=a.back(); a.pop_back(); sink(0); return best;
    }
};

template<class T,class Less>
void mergeSort(std::vector<T>& a,Less less) {
    auto buffer=a;
    auto split=[&](auto&& self,std::size_t lo,std::size_t hi)->void {
        if (hi-lo<2) return;
        auto mid=lo+(hi-lo)/2; self(self,lo,mid); self(self,mid,hi);
        auto l=lo,r=mid;
        for (auto i=lo;i<hi;++i) {
            if (r==hi || (l<mid && !less(a[r],a[l]))) buffer[i]=a[l++];
            else buffer[i]=a[r++];
        }
        std::copy(buffer.begin()+lo,buffer.begin()+hi,a.begin()+lo);
    };
    split(split,0,a.size());
}
