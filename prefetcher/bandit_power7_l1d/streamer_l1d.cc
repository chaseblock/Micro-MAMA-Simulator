#include <iostream>
#include <algorithm>
#include "streamer_l1d.h"
#include "champsim.h"

void StreamerL1D::set_pref_degree(uint32_t deg)
{
    streamer_pref_degree = deg;
}

void StreamerL1D::prefetcher_initialize()
{
    bzero(&stats, sizeof(stats));
}

void StreamerL1D::print_config()
{
    std::cout << "streamer_num_trackers " << streamer_num_trackers << endl
              << "streamer_pref_degree " << streamer_pref_degree << endl
              << endl;
}

void StreamerL1D::prefetcher_final_stats()
{
    cout << "streamer.called " << stats.called << endl
         << "streamer.tracker.missed " << stats.tracker.missed << endl
         << "streamer.tracker.evict " << stats.tracker.evict << endl
         << "streamer.tracker.insert " << stats.tracker.insert << endl
         << "streamer.tracker.hit " << stats.tracker.hit << endl
         << "streamer.tracker.same_offset " << stats.tracker.same_offset << endl
         << "streamer.tracker.dir_match " << stats.tracker.dir_match << endl
         << "streamer.tracker.dir_mismatch " << stats.tracker.dir_mismatch << endl
         << "streamer.pred.dir_match " << stats.pred.dir_match << endl
         << "streamer.pred.total " << stats.pred.total << endl
         << endl;
}

uint32_t StreamerL1D::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                      uint32_t metadata_in) 
{
    champsim::page_number page{addr};
    champsim::page_block offset{addr}; // TODO: not exactly the same as before.
    
    stats.called++;

    auto it = find_if(trackers.begin(), trackers.end(), 
                     [page](Stream_TrackerL1D *tracker){return tracker->page == page;});
    
    Stream_TrackerL1D *tracker = (it != trackers.end()) ? (*it) : NULL;

    if(!tracker)
    {
        stats.tracker.missed++;
        if(trackers.size() >= streamer_num_trackers)
        {
            tracker = trackers.front();
            trackers.pop_front();
            delete(tracker);
            stats.tracker.evict++;
        }

        tracker = new Stream_TrackerL1D(page, offset);
        trackers.push_back(tracker);
        stats.tracker.insert++;
        return metadata_in;
    }

    assert(tracker->page == page);
    stats.tracker.hit++;

    if(offset == tracker->last_offset)
    {
        stats.tracker.same_offset++;
        return metadata_in;
    }

    bool dir_match = false;
    int32_t dir = offset > tracker->last_offset ? +1 : -1;
    if(dir == tracker->last_dir)
    {
        tracker->conf = 1;
        dir_match = true;
        stats.tracker.dir_match++;
    }
    else
    {
        tracker->conf = 0;
        stats.tracker.dir_mismatch++;
    }
    tracker->page = page;
    tracker->last_offset = offset;
    tracker->last_dir = dir;
    /* update recency */
    trackers.erase(it);
    trackers.push_back(tracker);

    /* generate prefetch */
    if(dir_match)
    {
        stats.pred.dir_match++;
        champsim::page_block pref_offset = offset;
        for(uint32_t index = 0; index < streamer_pref_degree; ++index)
        {
            // Some extra overflow checking needs tobe implemented
            champsim::page_block next_pref_offset = (dir == +1) ? (pref_offset + 1) : (pref_offset - 1);
            if (dir == +1 && next_pref_offset <= pref_offset ) {
                break;
            } else if(dir == -1 && next_pref_offset >= pref_offset) {
                break;
            } else {
                pref_offset = next_pref_offset;
                champsim::address pf_addr{champsim::splice(page, pref_offset)};
                active_streams.push_back(pf_addr);

                if(active_streams.size() > max_queued) {
                    active_streams.pop_front(); // Drop older requests if the queue fills up
                }
            }
        }
    }

    // stats.pred.total += pref_addr.size();
    
    return metadata_in;
}

void StreamerL1D::prefetcher_cycle_operate()
{
    while(active_streams.size() > 0) {
        champsim::address pf_addr = active_streams.front();

        // Try to prefetch
        const bool success = prefetch_line(pf_addr, true, 0);

        if (!success) {
            break; // If unsuccessful, stop here and try again next cycle
        }

        active_streams.pop_front();
    }
}

uint32_t StreamerL1D::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in)
{
    // Nothing

    return metadata_in;
}
