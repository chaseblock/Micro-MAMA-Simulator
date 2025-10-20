# Micro-MAMA

This repo contains the source code used in the paper *Micro-MAMA: Multi-Agent Reinforcement Learning for Multicore Prefetching* (Micro '25). The simulator is a fork of the [Champsim simulator](https://github.com/ChampSim/ChampSim). As part of this code, we also include the code for *Micro-Armed Bandit* (Micro '23), updated to a newer version of Champsim. Additionally, we port a few prefetchers from [Pythia's release](https://github.com/CMU-SAFARI/Pythia) to this newer version of Champsim as well.

## Using Micro-MAMA

The code and the use of the code is not currently very well documented. This is a TO-DO for us, but in the meantime, the below should hopefully provide some direction. Please feel free to reach out with any questions.

The Micro-MAMA prefetcher system is implemented in the `prefetcher/naive_sampling` folder (and the Micro-MAMA system is called both `umama` and `naive sampling` throughout this codebase).
This follows the trend set by Pythia of naming the paper something different than what the prefetcher is called in the code :).

To provide some ease in launching simulations with different hyperparameters, you can use the `scripts/runsims.py` script. This allows for specifying non-default parameters to use, and also allows for launching several simulations with different parameters. During the course of this work, we primarily ran simulations on clusters using the [HTCondor](https://htcondor.org/) system, so this mode is what has been tested the most. Other modes of operation (local multiprocessing, slurm, or direct ssh) are not as well tested.

To see examples of how these scripts can be used, please see the `scripts/Micro25` folder, which contains many batch scripts used for launching the experiments referenced in our Micro 2025 paper.

Most of the rest of the scripts in the `scripts` directory are intended for analyzing the performance characteristics of Micro-MAMA or Bandit. 

## Citing this work

If you are only interested in using the [Champsim simulator](https://github.com/ChampSim/ChampSim), please use their most recent version and cite them appropriately.

If you use the Micro-MAMA or Micro-Armed Bandit in your work, please consider using one or both of the following citations, as appropriate. If you use our ports of Pythia or Bingo to this updated version of Champsim, please make sure to cite [Pythia](https://github.com/CMU-SAFARI/Pythia), from which we adapted the bulk of this code (and of course, please cite Bingo too). 

```
@inproceedings{10.1145/3725843.3756096,
    author = {Block, Charles and Gerogiannis, Gerasimos and Torrellas, Josep},
    title = {Micro-MAMA: Multi-Agent Reinforcement Learning for Multicore Prefetching},
    year = {2025},
    isbn = {9798400715730},
    publisher = {Association for Computing Machinery},
    address = {New York, NY, USA},
    url = {https://doi.org/10.1145/3725843.3756096},
    doi = {10.1145/3725843.3756096},
    booktitle = {Proceedings of the 58th IEEE/ACM International Symposium on Microarchitecture®},
    pages = {884–898},
    numpages = {15},
    keywords = {Multi-Agent Reinforcement Learning, Microarchitecture, Machine Learning for Architecture, Prefetching},
    location = {Seoul, South Korea},
    series = {MICRO '25}
}

@inproceedings{10.1145/3613424.3623780,
    author = {Gerogiannis, Gerasimos and Torrellas, Josep},
    title = {Micro-Armed Bandit: Lightweight \& Reusable Reinforcement Learning for Microarchitecture Decision-Making},
    year = {2023},
    isbn = {9798400703294},
    publisher = {Association for Computing Machinery},
    address = {New York, NY, USA},
    url = {https://doi.org/10.1145/3613424.3623780},
    doi = {10.1145/3613424.3623780},
    booktitle = {Proceedings of the 56th Annual IEEE/ACM International Symposium on Microarchitecture},
    pages = {698–713},
    numpages = {16},
    keywords = {Machine Learning for Architecture, Microarchitecture, Multi-Armed Bandits, Prefetching, Reinforcement Learning, Simultaneous Multithreading},
    location = {Toronto, ON, Canada},
    series = {MICRO '23}
}
```
