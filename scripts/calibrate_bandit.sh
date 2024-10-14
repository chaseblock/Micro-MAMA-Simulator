DRY_RUN=
# DRY_RUN=-n

L1D_CONFIG=" -P L1D.sets=64    -P L1D.ways=12 -P L1D.mshr_size=16"
L2C_CONFIG=" -P L2C.sets=2048  -P L2C.ways=16 -P L2C.mshr_size=20"
LLC_CONFIG=" -P LLC.sets=65536 -P LLC.ways=12 -P LLC.max_tag_check=6 -P LLC.max_fill=6 -P LLC.mshr_size=960 -P LLC.rq_size=128 -P LLC.wq_size=128 -P LLC.pq_size=128 -P LLC.latency=100"
MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=4"
CONF_1CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"

SCANS=
SCANS+=" -P def.power7_explore_epoch=800,1000,1300,1700"
SCANS+=" -P def.d_ucb_gamma=0.99,0.995,0.999,0.9995"
SCANS+=" -P def.exploration_bonus=0.01,0.02,0.04,0.06"

scripts/runsims.py -d sims/bandit-scan-1C-homo-10-05-24 -w 0 -i 50000000 --name scan.1 --config champsim_config.json --condor -t tlists/homogeneous_1C.tlist $CONF_1CORE $SCANS $DRY_RUN
