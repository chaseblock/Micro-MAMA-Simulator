#include <string>
#include "champsim.h"

using namespace std;

namespace knob
{
    uint32_t bingo_region_size = 2048;
    uint32_t bingo_pattern_len = 32;
    uint32_t bingo_pc_width = 16;
    uint32_t bingo_min_addr_width = 5;
    uint32_t bingo_max_addr_width = 16;
    uint32_t bingo_ft_size = 64;
    uint32_t bingo_at_size = 128;
    uint32_t bingo_pht_size = 4096;
    uint32_t bingo_pht_ways = 16;
    uint32_t bingo_pf_streamer_size = 128;
    uint32_t bingo_debug_level = 0;
    float    bingo_l1d_thresh = 1.01f;
    float    bingo_l2c_thresh = champsim::def::bingo_l2c_thresh; // 0.80f
    float    bingo_llc_thresh = champsim::def::bingo_llc_thresh; // 0.05f
    string   bingo_pc_address_fill_level = "L2";
}
