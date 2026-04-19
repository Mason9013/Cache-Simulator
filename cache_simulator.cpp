#include <deque>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <fstream>
#include <sstream>
#include <list>
#include <utility>
#include <iomanip>

using namespace std;

// TODO: maybe make these configurable later?
#define CACHE_LINE 32
#define L2_LINE 64

// helper struct for the write-back cache
struct CacheBlock {
    size_t tag;
    size_t addr;
    bool dirty;
    CacheBlock(size_t t, size_t a, bool d) {
        tag = t;
        addr = a;
        dirty = d;
    }
};

// simulates direct mapped cache with different sizes
void simulate_direct_mapped_cache(const string &input_file, const string &output_file) {
    // cache sizes in bytes (1KB to 32KB)
    size_t sizes[] = {1024, 4096, 16384, 32768};
    vector<vector<size_t>> caches;  // holds all 4 caches
    size_t hits[4] = {0,0,0,0};
    size_t accesses[4] = {0,0,0,0};

    // init caches
    for(int i = 0; i < 4; i++) {
        size_t lines = sizes[i] / CACHE_LINE;
        vector<size_t> cache(lines, -1);  // -1 means empty
        caches.push_back(cache);
    }

    // read trace file
    ifstream infile(input_file.c_str());
    ofstream outfile(output_file.c_str(), ios::app);
    if(!infile.is_open() || !outfile.is_open()) {
        cout << "Failed to open files!\n";
        return;
    }

    string line;
    while(getline(infile, line)) {
        char op;  // not used for direct mapped
        size_t addr;
        istringstream iss(line);
        
        if(!(iss >> op >> hex >> addr)) 
            continue;

        // check each cache
        for(int i = 0; i < 4; i++) {
            size_t num_lines = sizes[i] / CACHE_LINE;
            size_t idx = (addr / CACHE_LINE) % num_lines;
            size_t tag = addr / (CACHE_LINE * num_lines);

            accesses[i]++;
            
            // check if hit
            if(caches[i][idx] == tag) {
                hits[i]++;
            } else {
                caches[i][idx] = tag;  // replace on miss
            }
        }
    }

    // write results
    for(int i = 0; i < 4; i++) {
        outfile << hits[i] << "," << accesses[i];
        if(i < 3) outfile << "; ";
    }
    outfile << ";" << endl;

    infile.close();
    outfile.close();
}

// handles n-way set associative cache
// TODO: clean this up later, kind of messy but works
void simulate_set_associative_cache(const string &input_file, const string &output_file) {
    // different ways (2,4,8,16)
    int ways[] = {2,4,8,16};
    size_t cache_size = 16384;  // 16KB cache
    
    // store hits/misses for each version
    size_t hits[4] = {0};  // init to 0
    size_t total[4] = {0};
    
    // make 4 caches with different associativity
    vector<vector<list<pair<size_t,size_t>>>> caches;  // tag, addr pairs
    for(int i = 0; i < 4; i++) {
        int sets = cache_size / (CACHE_LINE * ways[i]);
        vector<list<pair<size_t,size_t>>> cache(sets);
        caches.push_back(cache);
    }

    ifstream in(input_file);
    ofstream out(output_file, ios::app);
    if(!in || !out) {
        cout << "file error\n";
        return;
    }

    string line;
    while(getline(in, line)) {
        istringstream iss(line);
        char op;
        size_t addr;
        if(!(iss >> op >> hex >> addr)) continue;

        // check each cache config
        for(int i = 0; i < 4; i++) {
            int sets = cache_size / (CACHE_LINE * ways[i]);
            size_t idx = (addr / CACHE_LINE) % sets;
            size_t tag = addr / (CACHE_LINE * sets);
            
            total[i]++;
            bool found = false;

            // look for hit in set
            auto& cur_set = caches[i][idx];
            for(auto it = cur_set.begin(); it != cur_set.end(); it++) {
                if(it->first == tag) {
                    found = true;
                    hits[i]++;
                    // move to front (LRU)
                    pair<size_t,size_t> tmp = *it;
                    cur_set.erase(it);
                    cur_set.push_front(tmp);
                    break;
                }
            }

            // handle miss
            if(!found) {
                if(cur_set.size() == ways[i]) {
                    cur_set.pop_back();  // remove LRU
                }
                cur_set.push_front(make_pair(tag, addr));
            }
        }
    }

    // output results
    for(int i = 0; i < 4; i++) {
        out << hits[i] << "," << total[i];
        if(i != 3) out << "; ";
    }
    out << ";" << endl;

    in.close();
    out.close();
}

// fully associative cache with LRU and hot-cold
void simulate_fully_associative_cache(const string &input_file, const string &output_file) {
    size_t cache_size = 16384;  // 16KB
    size_t num_lines = cache_size / CACHE_LINE;
    
    // LRU cache using deque
    deque<size_t> lru_cache;
    size_t lru_hits = 0, lru_total = 0;
    
    // hot-cold cache stuff
    vector<size_t> hc_cache(num_lines, -1);
    vector<size_t> hc_tree(num_lines - 1, 0);  // binary tree for hot/cold bits
    size_t hc_hits = 0, hc_total = 0;

    ifstream in(input_file);
    ofstream out(output_file, ios::app);
    if(!in || !out) {
        cout << "file error\n";
        return;
    }

    string line;
    while(getline(in, line)) {
        istringstream iss(line);
        char op;
        size_t addr;
        if(!(iss >> op >> hex >> addr)) continue;

        size_t tag = addr / CACHE_LINE;

        // LRU policy first
        lru_total++;
        auto it = find(lru_cache.begin(), lru_cache.end(), tag);
        if(it != lru_cache.end()) {
            lru_hits++;
            lru_cache.erase(it);
            lru_cache.push_front(tag);
        } else {
            if(lru_cache.size() == num_lines)
                lru_cache.pop_back();
            lru_cache.push_front(tag);
        }

        // hot-cold policy (kinda complicated but works)
        hc_total++;
        auto it2 = find(hc_cache.begin(), hc_cache.end(), tag);
        if(it2 != hc_cache.end()) {
            hc_hits++;
            // update tree bits
            size_t idx = it2 - hc_cache.begin();
            size_t node = num_lines - 1 + idx;
            while(node > 0) {
                size_t parent = (node - 1) / 2;
                hc_tree[parent] = (node % 2 == 0) ? 1 : 0;
                node = parent;
            }
        } else {
            // find victim using tree
            size_t node = 0;
            while(node < num_lines - 1) {
                node = 2 * node + 1 + (hc_tree[node] ^ 1);
            }
            size_t victim = node - (num_lines - 1);
            hc_cache[victim] = tag;
            
            // reset bits
            node = num_lines - 1 + victim;
            while(node > 0) {
                size_t parent = (node - 1) / 2;
                hc_tree[parent] = (node % 2 == 0) ? 1 : 0;
                node = parent;
            }
        }
    }

    out << lru_hits << "," << lru_total << "; "
        << hc_hits << "," << hc_total << ";" << endl;

    in.close();
    out.close();
}

// basic 2-level cache (write-through)
void simulate_two_level_cache(const string &input_file, const string &output_file) {
    // cache setup
    size_t l1_size = 4096;    // 4KB L1
    size_t l2_size = 65536;   // 64KB L2
    int l1_ways = 4;
    int l2_ways = 8;
    
    // calculate sets
    int l1_sets = l1_size / (CACHE_LINE * l1_ways);
    int l2_sets = l2_size / (L2_LINE * l2_ways);
    
    // make the caches (using vectors of lists for sets)
    vector<list<pair<size_t,size_t>>> l1(l1_sets);
    vector<list<pair<size_t,size_t>>> l2(l2_sets);
    
    // stats
    size_t l1_hits = 0, l1_access = 0;
    size_t l2_hits = 0, l2_access = 0;

    ifstream in(input_file);
    ofstream out(output_file, ios::app);
    if(!in || !out) {
        cout << "file error\n";
        return;
    }

    string line;
    while(getline(in, line)) {
        istringstream iss(line);
        char op;
        size_t addr;
        if(!(iss >> op >> hex >> addr)) continue;

        // L1 lookup
        size_t l1_idx = (addr / CACHE_LINE) % l1_sets;
        size_t l1_tag = addr / (CACHE_LINE * l1_sets);
        bool l1_hit = false;
        
        l1_access++;
        
        // check L1
        auto& l1_set = l1[l1_idx];
        for(auto it = l1_set.begin(); it != l1_set.end(); it++) {
            if(it->first == l1_tag) {
                l1_hit = true;
                l1_hits++;
                // move to front
                pair<size_t,size_t> tmp = *it;
                l1_set.erase(it);
                l1_set.push_front(tmp);
                break;
            }
        }

        // on write, also update L2 (write-through)
        if(op == 'S' || !l1_hit) {
            l2_access++;
            size_t l2_idx = (addr / L2_LINE) % l2_sets;
            size_t l2_tag = addr / (L2_LINE * l2_sets);
            bool l2_hit = false;
            
            // check L2
            auto& l2_set = l2[l2_idx];
            for(auto it = l2_set.begin(); it != l2_set.end(); it++) {
                if(it->first == l2_tag) {
                    l2_hit = true;
                    l2_hits++;
                    // move to front
                    pair<size_t,size_t> tmp = *it;
                    l2_set.erase(it);
                    l2_set.push_front(tmp);
                    break;
                }
            }
            
            // update L2 on miss
            if(!l2_hit) {
                if(l2_set.size() == l2_ways)
                    l2_set.pop_back();
                l2_set.push_front(make_pair(l2_tag, addr));
            }
        }
        
        // update L1 on miss
        if(!l1_hit) {
            if(l1_set.size() == l1_ways)
                l1_set.pop_back();
            l1_set.push_front(make_pair(l1_tag, addr));
        }
    }

    out << l1_hits << "," << l1_access << ";" 
        << l2_hits << "," << l2_access << ";" << endl;

    in.close();
    out.close();
}

// write-back version (more complicated)
// TODO: this is kinda messy but it works
void simulate_two_level_cache_writeback(const string &input_file, const string &output_file) {
    // same sizes as before
    size_t l1_size = 4096;
    size_t l2_size = 65536;
    int l1_ways = 4;
    int l2_ways = 8;
    
    int l1_sets = l1_size / (CACHE_LINE * l1_ways);
    int l2_sets = l2_size / (L2_LINE * l2_ways);
    
    // need to track dirty bits for L1
    vector<list<CacheBlock>> l1(l1_sets);
    vector<list<pair<size_t,size_t>>> l2(l2_sets);
    
    size_t l1_hits = 0, l1_access = 0;
    size_t l2_hits = 0, l2_access = 0;

    ifstream in(input_file);
    ofstream out(output_file, ios::app);
    if(!in || !out) {
        cout << "file error\n";
        return;
    }

    string line;
    while(getline(in, line)) {
        istringstream iss(line);
        char op;
        size_t addr;
        if(!(iss >> op >> hex >> addr)) continue;

        size_t l1_idx = (addr / CACHE_LINE) % l1_sets;
        size_t l1_tag = addr / (CACHE_LINE * l1_sets);
        bool l1_hit = false;
        
        l1_access++;
        
        // check L1 first
        auto& l1_set = l1[l1_idx];
        for(auto it = l1_set.begin(); it != l1_set.end(); it++) {
            if(it->tag == l1_tag) {
                l1_hit = true;
                l1_hits++;
                if(op == 'S')
                    it->dirty = true;
                // move to front
                CacheBlock tmp = *it;
                l1_set.erase(it);
                l1_set.push_front(tmp);
                break;
            }
        }

        if(!l1_hit) {
            // handle eviction if needed
            if(l1_set.size() == l1_ways) {
                CacheBlock evicted = l1_set.back();
                l1_set.pop_back();
                
                // write back if dirty
                if(evicted.dirty) {
                    l2_access++;
                    size_t evicted_l2_idx = (evicted.addr / L2_LINE) % l2_sets;
                    size_t evicted_l2_tag = evicted.addr / (L2_LINE * l2_sets);
                    
                    auto& evicted_l2_set = l2[evicted_l2_idx];
                    bool found = false;
                    for(auto it = evicted_l2_set.begin(); it != evicted_l2_set.end(); it++) {
                        if(it->first == evicted_l2_tag) {
                            found = true;
                            l2_hits++;
                            pair<size_t,size_t> tmp = *it;
                            evicted_l2_set.erase(it);
                            evicted_l2_set.push_front(tmp);
                            break;
                        }
                    }
                    
                    if(!found) {
                        if(evicted_l2_set.size() == l2_ways)
                            evicted_l2_set.pop_back();
                        evicted_l2_set.push_front(make_pair(evicted_l2_tag, evicted.addr));
                    }
                }
            }

            // get from L2
            l2_access++;
            size_t l2_idx = (addr / L2_LINE) % l2_sets;
            size_t l2_tag = addr / (L2_LINE * l2_sets);
            
            auto& l2_set = l2[l2_idx];
            bool l2_hit = false;
            for(auto it = l2_set.begin(); it != l2_set.end(); it++) {
                if(it->first == l2_tag) {
                    l2_hit = true;
                    l2_hits++;
                    pair<size_t,size_t> tmp = *it;
                    l2_set.erase(it);
                    l2_set.push_front(tmp);
                    break;
                }
            }
            
            if(!l2_hit) {
                if(l2_set.size() == l2_ways)
                    l2_set.pop_back();
                l2_set.push_front(make_pair(l2_tag, addr));
            }

            // update L1
            l1_set.push_front(CacheBlock(l1_tag, addr, op == 'S'));
        }
    }

    out << l1_hits << "," << l1_access << ";" 
        << l2_hits << "," << l2_access << "; ";

    in.close();
    out.close();
}

// calculates L2 cache utilization for different configs
void calculate_l2_utilization(const string &input_file, const string &output_file) {
    // L2 configs to test
    int configs = 3;  // 8-way, fully associative, direct mapped
    size_t l1_size = 4096;
    size_t l2_size = 65536;
    
    // stats for each config
    size_t l1_hits[3] = {0}, l1_access[3] = {0};
    size_t l2_hits[3] = {0}, l2_access[3] = {0};
    
    // run simulation for each config
    for(int config = 0; config < configs; config++) {
        // reset caches for each run
        int l1_ways = 4;
        int l2_ways;
        
        // pick L2 config
        if(config == 0) l2_ways = 8;  // 8-way
        else if(config == 1) l2_ways = l2_size/L2_LINE;  // fully associative
        else l2_ways = 1;  // direct mapped
        
        int l1_sets = l1_size / (CACHE_LINE * l1_ways);
        int l2_sets = l2_size / (L2_LINE * l2_ways);
        
        // make caches (same as write-back)
        vector<list<CacheBlock>> l1(l1_sets);
        vector<list<pair<size_t,size_t>>> l2(l2_sets);

        ifstream in(input_file);
        if(!in) {
            cout << "file error\n";
            return;
        }

        // run trace
        string line;
        while(getline(in, line)) {
            istringstream iss(line);
            char op;
            size_t addr;
            if(!(iss >> op >> hex >> addr)) continue;

            // L1 stuff
            size_t l1_idx = (addr / CACHE_LINE) % l1_sets;
            size_t l1_tag = addr / (CACHE_LINE * l1_sets);
            bool l1_hit = false;
            
            l1_access[config]++;
            
            // check L1
            auto& l1_set = l1[l1_idx];
            for(auto it = l1_set.begin(); it != l1_set.end(); it++) {
                if(it->tag == l1_tag) {
                    l1_hit = true;
                    l1_hits[config]++;
                    if(op == 'S')
                        it->dirty = true;
                    CacheBlock tmp = *it;
                    l1_set.erase(it);
                    l1_set.push_front(tmp);
                    break;
                }
            }

            if(!l1_hit) {
                // handle eviction
                if(l1_set.size() == l1_ways) {
                    CacheBlock evicted = l1_set.back();
                    l1_set.pop_back();
                    
                    // write back if dirty
                    if(evicted.dirty) {
                        l2_access[config]++;
                        size_t evicted_l2_idx = (evicted.addr / L2_LINE) % l2_sets;
                        size_t evicted_l2_tag = evicted.addr / (L2_LINE * l2_sets);
                        
                        auto& evicted_l2_set = l2[evicted_l2_idx];
                        bool found = false;
                        for(auto it = evicted_l2_set.begin(); it != evicted_l2_set.end(); it++) {
                            if(it->first == evicted_l2_tag) {
                                found = true;
                                l2_hits[config]++;
                                pair<size_t,size_t> tmp = *it;
                                evicted_l2_set.erase(it);
                                evicted_l2_set.push_front(tmp);
                                break;
                            }
                        }
                        
                        if(!found) {
                            if(evicted_l2_set.size() == l2_ways)
                                evicted_l2_set.pop_back();
                            evicted_l2_set.push_front(make_pair(evicted_l2_tag, evicted.addr));
                        }
                    }
                }

                // L2 access
                l2_access[config]++;
                size_t l2_idx = (addr / L2_LINE) % l2_sets;
                size_t l2_tag = addr / (L2_LINE * l2_sets);
                
                auto& l2_set = l2[l2_idx];
                bool l2_hit = false;
                for(auto it = l2_set.begin(); it != l2_set.end(); it++) {
                    if(it->first == l2_tag) {
                        l2_hit = true;
                        l2_hits[config]++;
                        pair<size_t,size_t> tmp = *it;
                        l2_set.erase(it);
                        l2_set.push_front(tmp);
                        break;
                    }
                }
                
                if(!l2_hit) {
                    if(l2_set.size() == l2_ways)
                        l2_set.pop_back();
                    l2_set.push_front(make_pair(l2_tag, addr));
                }

                l1_set.push_front(CacheBlock(l1_tag, addr, op == 'S'));
            }
        }
        in.close();

        // calc utilization
        size_t total_blocks = 0;
        for(const auto& set : l2) {
            total_blocks += set.size();
        }
        double util = static_cast<double>(total_blocks) / (l2_size / L2_LINE);

        // write results (different format for each config)
        ofstream out(output_file, ios::app);
        if(config == 0) {
            out << util << endl;
        } else if(config == 1) {
            out << l1_hits[config] << "," << l1_access[config] << ";" 
                << l2_hits[config] << "," << l2_access[config] << "; 1" << endl;
        } else {
            out << l1_hits[config] << "," << l1_access[config] << ";" 
                << l2_hits[config] << "," << l2_access[config] << "; " 
                << fixed << setprecision(6) << util << endl;
        }
        out.close();
    }
}

int main(int argc, char *argv[]) {
    // check args
    if(argc != 3) {
        cout << "Usage: " << argv[0] << " <trace_file> <output_file>\n";
        return 1;
    }

    string in_file = argv[1];
    string out_file = argv[2];

    // run all the simulations
    simulate_direct_mapped_cache(in_file, out_file);
    simulate_set_associative_cache(in_file, out_file);
    simulate_fully_associative_cache(in_file, out_file);
    simulate_two_level_cache(in_file, out_file);
    simulate_two_level_cache_writeback(in_file, out_file);
    calculate_l2_utilization(in_file, out_file);

    return 0;
}