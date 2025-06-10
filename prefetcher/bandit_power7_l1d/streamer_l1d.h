#ifndef STREAMER_L1D_H
#define STREAMER_L1D_H

#include <deque>
#include <cstdint>
#include <string>
#include <vector>
#include "champsim.h"
#include "address.h"
#include "modules.h"
using namespace std;

class Stream_TrackerL1D
{
public:
    champsim::page_number page{};
    champsim::page_block last_offset{}; // TODO: confirm that this is correct.
    int32_t last_dir; /* +1 means +ve stream, -1 means -ve stream, 0: init */
    uint8_t conf;
    
public:
    Stream_TrackerL1D(champsim::page_number _page, champsim::page_block _last_offset)
    {
        page = _page;
        last_offset = _last_offset;
        last_dir = 0;
        conf = 0;
    }
    ~Stream_TrackerL1D(){}
};

struct StreamerL1D : public champsim::modules::prefetcher
{
private:
    deque<Stream_TrackerL1D*> trackers;
    std::deque<champsim::address> active_streams{};

    struct 
    {
        uint64_t called;
        struct
        {
            uint64_t missed;
            uint64_t evict;
            uint64_t insert;
            uint64_t hit;
            uint64_t same_offset;
            uint64_t dir_match;
            uint64_t dir_mismatch;
        } tracker;
        struct
        {
            uint64_t dir_match;
            uint64_t total;
        } pred;
    } stats;

    const uint32_t streamer_num_trackers = 24;
    uint32_t streamer_pref_degree = 4;
    const uint32_t max_queued = 20; // Maximum number of requests to queue.
    
private:
    void init_stats();

public:
    using champsim::modules::prefetcher::prefetcher;

    void print_config();
    void set_pref_degree(uint32_t);


    void prefetcher_initialize();
    uint32_t prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                      uint32_t metadata_in);
    uint32_t prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in);
    void prefetcher_cycle_operate();
    void prefetcher_final_stats();
};

#endif /* STREAMER_L1D_H */

