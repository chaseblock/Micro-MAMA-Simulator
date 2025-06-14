# This file declares many global constants that we
# want to be able to configure in our .json config
# file.

### Some function definitions to parse the constant definitions ###


def decl_var(name: str, type: str, default: str) -> str:
    """
    Declare a configuration variable of a given
    name and type, with a given default value.
    """

    return type, name, default


def global_constants():
    """
    Define the global constants that may be overridden
    by the .json config file.

    Add new constants to this function.
    """

    ### Start with the definitions of some macro-like functions ###

    decl_varn = lambda type: (
        lambda name, default: decl_var(name, type, str(default).lower())
    )

    i8 = decl_varn("int8_t")
    i16 = decl_varn("int16_t")
    i32 = decl_varn("int32_t")
    i64 = decl_varn("int64_t")

    u8 = decl_varn("uint8_t")
    u16 = decl_varn("uint16_t")
    u32 = decl_varn("uint32_t")
    u64 = decl_varn("uint64_t")

    flt = lambda name, default: decl_var(name, "float", str(default) + "f")
    dbl = decl_varn("double")

    boolean = decl_varn("bool")

    string = lambda name, default: decl_var(name, "std::string", f'"{default}"')

    ### Global constant definitions go here ###

    yield u64("approximate_cutoff", 0)
    yield boolean("use_approximate_cutoff", False)

    # Definitions related to the bandit prefetcher
    yield string("bandit_variant", "bandit")

    yield dbl("d_ucb_gamma", 0.9995)  # TODO: scan
    yield boolean("bandit_use_cc", False)
    yield u64("power7_explore_epoch", 800)  # TODO: scan
    yield u64("explore_epoch_instructions", 0) # Minimum number of instructions that must complete
    yield boolean("allow_phase_override", True)
    yield u32("power7_default_streamer_degree", 3)  # TODO: scan
    yield dbl("exploration_bonus", 0.01)  # TODO: scan
    yield boolean("normalize_reward_rr", True)
    yield boolean("norm_is_max", False)
    yield boolean("norm_is_min", False)
    yield boolean("norm_is_ducbmin", False)
    yield boolean("use_all_configs", False)
    yield dbl("random_rr_prob", 0.0)  # TODO: scan
    yield u64("update_latency", 50)
    yield boolean("d_ucb_use_copycat", False)
    yield u64("d_ucb_copycat_masters", 1)
    yield boolean("d_ucb_use_global_reward", False)
    yield dbl("d_ucb_global_reward_factor", 1.0)
    yield u64("d_ucb_limit_explorers", 0)
    yield boolean("d_ucb_limit_resources", False)
    yield dbl("d_ucb_hysteresis", 0)
    yield boolean("d_ucb_priority_exploration", False)
    yield i32("force_arm", -1)

    # Definitions related to the marden-style bandit
    yield dbl("marden_epsilon", 0.25)
    yield dbl("marden_decay", 0.999)

    # Definitions related to the jiang-style bandit
    yield dbl("jiang_thresh", 0.1)

    # Related to scooby
    yield boolean("scooby_use_global", False)
    yield dbl("scooby_timeliness_decay", 0.95)
    yield dbl("scooby_global_weight", 5)

    # Disable safety checks
    yield boolean("optimize_away_checks", False)

    # Turn on variance tracking
    yield boolean("umama_variance", False)
    yield dbl("variance_cap", 10000)

    # Turn on global reward capping
    yield boolean("umama_cap_global_loss", False)
    yield dbl("umama_global_loss_frac", 0.9)

    # Contextual bandits
    yield u16("umama_num_contexts", 1)

    # Related to tracking the cache/memory utilizations
    yield dbl("mshr_occupancy_decay", 0.99999)

    # For the one that explores both local and global rewards
    yield u64("pareto_exploration_period", 40)
    yield u64("pareto_exploitation_period", 1500)

    # for the naive sampling experiment
    yield u64("ns_global_buf_size", 32)
    yield dbl("e_0", 0.4)
    yield dbl("e_0_low", -1)
    yield dbl("e_l", 0.4)
    yield boolean("ns_epsilon_greedy", True)
    yield boolean("ns_use_harm", False)
    yield boolean("ns_use_gmean", False)
    yield boolean("ns_access_scaling", False)
    yield boolean("ns_access_scaling_harm", False)
    yield u32("ns_access_scaling_type", 1)
    yield boolean("ns_access_rate_scaling", False)
    yield boolean("ns_acc_harm", False)
    yield u64("lsteps_per_gstep", 1)
    yield boolean("norm_once", False)
    yield boolean("ns_stale_data", False)
    yield boolean("ns_local_stale_data", False)
    yield u64("phase_latency", 200)
    yield boolean("ns_tracks_resources", False)
    yield boolean("ns_arbit_avg_both_arms", False)
    yield boolean("ns_multilevel_control", False)

    # For sampling with a DUCB global controller
    yield boolean("ns_epsilon_arbit", True)
    yield dbl("arbit_exploration_bonus", 0.5)
    yield dbl("ns_arbit_gamma", 0.995)
    yield dbl("ns_global_gamma", 0.9995)
    yield boolean("ns_send_normalized_ipc", False)

    yield boolean("ns_no_global_phase", False)

    yield boolean("naive_transition_requires_one", False)

    # For perfect heuristic analysis
    yield boolean("perfect_heuristic", False)

    # Conditionally enable the global reward based on the access scaling
    yield boolean("conditional_global_reward", False)
    yield dbl("conditional_global_threshold", 0.5)
    
    yield boolean("ns_bandwidth_conditional_grw", False)
    yield dbl("ns_bandwidth_conditional_grw_threshold", 1.0)

    yield boolean("ns_bw_conditional_coordination", False)
    yield dbl("ns_bw_conditional_coordination_threshold", 1.0)

    yield boolean("ns_mix_amean_hmean", False)
    yield dbl("ns_mix_ratio", 0.5)

    yield boolean("hmean_deriv_fix", False)

    # For bingo parameter scan
    yield flt("bingo_l2c_thresh", 0.7)
    yield flt("bingo_llc_thresh", 0.2)
    
    yield flt("scooby_alpha", 0.006508802942367162)
    yield flt("scooby_gamma", 0.556300959940946)
    yield flt("scooby_epsilon", 0.0018228444309622588)

    yield i32("scooby_reward_correct_timely", 20)
    yield i32("scooby_reward_correct_untimely", 12)
    yield i32("scooby_reward_incorrect", -8)
    yield i32("scooby_reward_none", -4)
    yield i32("scooby_reward_out_of_bounds", -12)
    yield i32("scooby_reward_hbw_none", -2)
    yield i32("scooby_reward_hbw_incorrect", 14)

