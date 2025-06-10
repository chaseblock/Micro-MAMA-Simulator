# Launch simulation jobs, given a particular configuration file and a list of traces.

import os
import sys
import argparse
import datetime
import shutil
import subprocess
import re
import itertools
import json
import copy
import time
import threading
import socket
import multiprocessing
import random

def setup_logging(logfile):
    """
    Duplicate stdout to tee so that we can log everything going on during the build/simulation process.
    """

    tee = subprocess.Popen(["tee", logfile], stdin=subprocess.PIPE)
    # Cause tee's stdin to get a copy of our stdin/stdout (as well as that
    # of any child processes we spawn)
    os.dup2(tee.stdin.fileno(), sys.stdout.fileno())
    os.dup2(tee.stdin.fileno(), sys.stderr.fileno())


def parse_arguments():
    parser = argparse.ArgumentParser(
        prog="runsims.py",
        description="Compile the simulator with a given configuration and run simulations",
    )

    parser.add_argument(
        "--name",
        type=str,
        required=True,
        help="The name of the simulation being run (will be appended to a timestamp)",
    )
    parser.add_argument(
        "--tracefile",
        "-t",
        type=str,
        required=True,
        help="A file specifying the traces to simulate",
    )
    parser.add_argument(
        "--config",
        "-c",
        type=str,
        required=True,
        help="The config file in .json format",
    )
    parser.add_argument(
        "--warmup",
        "-w",
        type=int,
        default=0,
        help="The number of warmup instructions to run",
    )
    parser.add_argument(
        "--instructions",
        "-i",
        type=int,
        default=10000,
        help="The number of instructions to run",
    )
    parser.add_argument(
        "--condor",
        "-H",
        action="store_true",
        help="Use HTCondor to run the simulations instead of running serially",
    )
    parser.add_argument(
        "--slurm",
        action="store_true",
        help="Use Slurm to run the simulations instead of running serially",
    )
    parser.add_argument(
        "--no-exec",
        "-N",
        action="store_true",
        help="Do everything except actually run the simulations (useful for generating condor files)",
    )
    parser.add_argument(
        "--dry-run",
        "-n",
        action="store_true",
        help="Do not actually compile/simulate, but just report what would happen",
    )
    parser.add_argument(
        "--test-param",
        "-P",
        action="append",
        type=str,
        help="Specify how parameters in the config file should be replaced",
    )
    parser.add_argument(
        "--sim-root",
        "-d",
        type=str,
        help="The folder to place the simulation results in (which will be created if it does not already exist",
    )
    parser.add_argument(
        "--param-set",
        "-S",
        action="append",
        type=str,
        help="Specify a set of parameters that should be set together",
    )
    parser.add_argument(
        "--nice-user",
        action="store_true",
        help="Use nice_user (low-priority) setting when using condor",
    )
    parser.add_argument(
        "--ssh",
        type=str,
        nargs="+",
        help="Machines to connect to over ssh in order to run experiments",
    )
    parser.add_argument(
        "--nt", type=int, default=1, help="Number of threads to use per remote machine"
    )
    parser.add_argument(
        "--no-duplicate",
        type=str,
        help="Do not run any simulations that are already completed in the provided folder"
    )
    parser.add_argument(
        "--reference-results",
        type=str
    )
    parser.add_argument(
        "--max-traces",
        type=int,
        default=1000000,
    )
    parser.add_argument(
        "--rand-trace-seed",
        type=int
    )

    args = parser.parse_args()

    return args


import itertools

def find_existing_experiments(folder):
    return [
            f.removesuffix(".out")
            for f in os.listdir(folder)
            if f.endswith(".out")
            ]
    

def product_dict(**kwargs):
    keys = kwargs.keys()
    for instance in itertools.product(*kwargs.values()):
        yield dict(zip(keys, instance))


def parse_params(args):

    param_regex = re.compile(r"(?P<param>[a-zA-Z\._0-9]+)=(?P<values>.*)")

    if args.test_param is None and args.param_set is None:
        return args

    parameter_settings = {}

    # parse the basic parameter options
    if args.test_param is not None and len(args.test_param) > 0:
        for param_string in args.test_param:
            if m := param_regex.match(param_string):
                m = m.groupdict()
                values = m["values"].split(",")

                # Determine if we can convert all of these values into
                # either integers or floats
                try:
                    values = [int(v) for v in values]
                except:
                    try:
                        values = [float(v) for v in values]
                    except:
                        if all([v.lower() in ["true", "false"] for v in values]):
                            values = [
                                True if v.lower() == "true" else False for v in values
                            ]

                parameter_settings[m["param"]] = values

            else:
                print(
                    f'!ERROR! Parameter specification "{param_string}" not of the right form!'
                )
                print(f'!ERROR! Must be like "module.setting=value1,value2"')
                raise ValueError("!ERROR! Bad parameter specification!")

    simulations = list(product_dict(**parameter_settings))
    named_sims = {}
    for simulation in simulations:
        name = args.name + "-".join(
            [""] + [str(param) for param in simulation.values()]
        )
        named_sims[name] = simulation

    args.test_param = named_sims

    # parse the parameter set options
    if args.param_set is not None and len(args.param_set) > 0:

        # Fill an empty entry if nothing else
        if len(args.test_param) == 0:
            args.test_param[""] = {}

        new_test_param = {}

        # Augment the existing tests with the param set options
        for param_set_string in args.param_set:

            # If this experiment was deliberately named, then pick up on that
            set_name = None
            if len(name_split := param_set_string.split(":")) > 1:
                set_name = name_split[0]
                param_set_string = name_split[1]

            param_specs = param_set_string.split(",")
            param_dict = {s.split("=")[0]: s.split("=")[1] for s in param_specs}

            # Convert the parameters to the appropriate value types
            for param in param_dict:
                v = param_dict[param]
                try:
                    param_dict[param] = int(v)
                except:
                    try:
                        param_dict[param] = float(v)
                    except:
                        if v.lower() == "true":
                            param_dict[param] = True
                        elif v.lower() == "false":
                            param_dict[param] = False

            # Insert/replace the parameters
            for simulation in args.test_param:
                if set_name is None:
                    new_name = simulation + "-".join(
                        [""] + [str(param) for param in param_dict.values()]
                    )
                else:
                    new_name = simulation + "-" + set_name

                new_test_param[new_name] = copy.deepcopy(args.test_param[simulation])

                for param in param_dict:
                    # Do not replace if the parameter is already specified as a test parameter
                    if param not in new_test_param[new_name]:
                        new_test_param[new_name][param] = param_dict[param]

        args.test_param = new_test_param

    # Print out some helpful information about the configurations that will be used
    # in this simulation.

    print()
    print("The following simulations will be run:")
    for sim_name in args.test_param:
        print(f"    {sim_name}: {args.test_param[sim_name]}")

    return args


def setup_compilation_environment(project_root, config_file, compile_root):
    """
    Set up the compilation environment in a separate folder so that we can compile multiple
    different configurations simultaneously.
    """

    # Link to the source code paths.
    link_src = lambda d: os.symlink(f"{project_root}/{d}", f"{compile_root}/{d}")
    for p in os.listdir(project_root):
        if (
            ".json" in p
            or ".csconfig" in p
            or ".out" in p
            or "bin" in p
            or p.startswith(".")
        ):
            continue

        link_src(p)

    # Copy the configuration file to the build directory
    shutil.copyfile(config_file, f"{compile_root}/conf.json")


def setup_config(compile_root, base_config, sim_name, params):
    """
    Create a new config file for this simulation
    """

    base_json = None
    with open(base_config, "r") as f:
        base_json = json.loads(f.read())

    for param in params:
        param_parts = param.split(".")

        obj = base_json
        for param_part in param_parts[:-1]:
            try:
                obj = obj[param_part]
            except:
                raise ValueError(f"Cannot find param {param}")

            if not isinstance(obj, dict) and not isinstance(obj, list):
                raise ValueError(f"Cannot index into scalar {param_part} from {param}")

            # Currently, only supported lists of length one. Should be enough for symmetric configurations.
            while isinstance(obj, list):
                if len(obj) > 1:
                    raise ValueError(
                        f"This script only supports modifications to lists of length=1 (from {param})"
                    )

                obj = obj[0]

        if param_parts[-1] not in obj:
            print(
                f"!WARNING! The parameter [{param}] was not found in the default config file!"
            )

        obj[param_parts[-1]] = params[param]

    # Write this configuration back out
    new_config = f"{compile_root}/{sim_name}-config.json"
    with open(new_config, "w+") as f:
        f.write(json.dumps(base_json))

    # Copy this configuration to the location that it's expected at
    shutil.copyfile(new_config, f"{compile_root}/conf.json")


def cleanup_config(compile_root, sim_name):
    """
    Copy the binary to a new location, using the name of the
    simulation that it will be used for.
    """

    # Move the binary
    old_binary = f"{compile_root}/bin/champsim"
    new_binary = f"{old_binary}-{sim_name}"
    shutil.move(old_binary, new_binary)

    # Remove the unneeded copy of the configuration file
    os.remove(f"{compile_root}/conf.json")


def compile_simulation(project_root, compile_root):
    """
    Compile the project.
    """

    # Change to the build directory
    os.chdir(compile_root)

    # Configure and compile
    rc = subprocess.run(f"./config.sh conf.json".split(" "))
    if rc.returncode != 0:
        raise Exception("!ERROR! Failed to configure champsim!")

    rc = subprocess.run(
        f"make -j32".split(" ")
    )  # TODO: scale to the number of available cores
    if rc.returncode != 0:
        raise Exception("!ERROR! Failed to build champsim!")

    os.chdir(project_root)


def prepare_simulation_commands(
    compile_root, tracefile, tracedir, warmup, instrs, test_params, excluded_tsets=[]
):
    """
    Prepare a list of commands that are needed to run the simulations
    """

    # Read the trace file.
    # The trace file consists of groups of lines of the form
    #   NAME=name_of_trace_set
    #   TRACE=path/to/trace0 path/to/trace1 ... path/to/traceN
    #   KNOBS=
    # but we don't care about the knobs.
    trace_sets = {}
    try:
        with open(tracefile, "r") as f:
            current_set_name = "UNK"
            for line in f:
                if line.startswith("NAME="):
                    current_set_name = line.removeprefix("NAME=").strip()
                elif line.startswith("TRACE="):
                    trace_sets[current_set_name] = (
                        line.removeprefix("TRACE=").strip().split(" ")
                    )
    except FileNotFoundError:
        print(f'Cannot find the trace file at "{tracefile}"')
        raise

    if args.max_traces < len(trace_sets):
        if args.rand_trace_seed is not None:
            print(f"Found {len(trace_sets)}, but randomly selecting {args.max_traces} using {args.rand_trace_seed}")
            random.seed(args.rand_trace_seed)
            trace_sets = {k: trace_sets[k] for k in random.sample(sorted(trace_sets), args.max_traces)}
        else:
            print(f"Found {len(trace_sets)}, but only using the first {args.max_traces}")
            trace_sets = {k: trace_sets[k] for k in list(trace_sets)[:args.max_traces]}

    print(f"Found {len(trace_sets)} trace sets to simulate")
    print(f"Found {len(test_params)} configurations to compile")
    print(f"Total of {len(trace_sets) * len(test_params)} unqiue simulations to run")

    # Verify that all of the traces in these sets can be found in the traces/ folder
    for trace_set in trace_sets:
        for trace in trace_sets[trace_set]:
            filename = f"{tracedir}/{trace}"
            if not os.path.isfile(filename):
                print(f"Could not find trace {trace} from set {trace_set}")
                raise FileNotFoundError(filename)

    # Generate the commands to be used for each of these
    commands = {}
    if test_params is None:
        for trace_set in trace_sets:
            commands[trace_set] = (
                f'{compile_root}/bin/champsim -w {warmup} -i {instrs} {" ".join([tracedir + "/" + trace for trace in trace_sets[trace_set]])}'
            )
    else:
        for sim_name in test_params:
            for trace_set in trace_sets:
                if sim_name != "":
                    binary = f"{compile_root}/bin/champsim-{sim_name}"
                    commands[f"{sim_name}:{trace_set}"] = (
                        f'{binary} -w {warmup} -i {instrs} {" ".join([tracedir + "/" + trace for trace in trace_sets[trace_set]])}'
                    )
                else:
                    commands[trace_set] = (
                        f'{compile_root}/bin/champsim -w {warmup} -i {instrs} {" ".join([tracedir + "/" + trace for trace in trace_sets[trace_set]])}'
                    )
    
    for tset in excluded_tsets:
        if tset in commands:
            del commands[tset]

    if args.reference_results:
        for k in commands:
            commands[k] = commands[k] + " --1c-results " + args.reference_results

    return commands, trace_sets


def create_condor_jobfile(
    sim_root,
    outputs_root,
    commands,
    trace_sets,
    param_sets,
    num_sim_cpus,
    nice_user=False,
):

    initial_memory_mb = max(512 * num_sim_cpus, 1024)
    excluded_machines = [
        "iacoma201.cs.illinois.edu",
        "iacoma202.cs.illinois.edu",
        "iacoma203.cs.illinois.edu",
        "iacoma204.cs.illinois.edu",
        "iacoma205.cs.illinois.edu",
        "iacoma206.cs.illinois.edu",
        "iacoma207.cs.illinois.edu",
        "iacoma208.cs.illinois.edu",
    ]
    excluded_machines = " && ".join(
        ['(Machine != "' + machine + '")' for machine in excluded_machines]
    )

    with open(f"{sim_root}/jobfile.submit", "w+") as f:
        # Hard-code common options
        f.write("Universe = vanilla\n")
        #f.write(f'Requirements = (Arch == "X86_64") && {excluded_machines}\n')
        f.write(
            f"Request_memory = ifthenelse(MemoryUsage =!= undefined, MAX({{MemoryUsage * 2, {initial_memory_mb}}}), {initial_memory_mb})\n"
        )
        f.write(
            "Periodic_release = (JobStatus == 5) && (HoldReasonCode == 34) && (NumJobStarts < 10)\n"
        )
        f.write("Getenv = true\n")
        # f.write('stream_error = true\n')
        # f.write('stream_output = true\n')
        f.write("MAXJOBRETIREMENTTIME = 60 * 60 * 24 * 4 * 10\n")
        f.write(f"Nice_user = {str(nice_user).lower()}\n")

        # Add some comments near the top of the jobfile
        f.write("#\n")
        f.write("# Traces:\n")
        for trace_set in trace_sets:
            f.write("#    ")
            f.write(trace_set)
            f.write("\n")
        f.write("#\n")
        f.write("#\n")
        f.write("# Parameter settings:\n")
        for sim_name in param_sets:
            f.write(f"#    {sim_name}: {param_sets[sim_name]}\n")
        f.write("#\n")
        f.write("#\n")

        # Set the executable and arguments as given in the commands that were passed in
        for trace_set in commands:
            split_command = commands[trace_set].split(" ")
            ex = split_command[0]
            args = " ".join(split_command[1:])

            f.write(f"Executable = {ex}\n")
            f.write(f"Arguments = {args}\n")
            f.write(f"Output = {outputs_root}/{trace_set}.out\n")
            f.write(f"Error = {outputs_root}/{trace_set}.err\n")
            f.write(f"Log = {outputs_root}/{trace_set}.log\n")
            f.write(f"batch_name = {os.path.basename(ex)}\n")
            f.write("queue\n")
            f.write("\n")


def run_ssh_jobs(
    machines: list[str],
    nt: int,
    commands,
    sim_root: str,
    trace_dir: str,
    outputs_root: str,
):
    """
    Run the provided commands on the remote machines.

    Use a reverse-proxy style connection to mount local
    folders on the remote machines so that their results
    end up back here.
    """

    hk = '-o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null'

    # For each machine, mount the necessary local files
    procs = []
    for i, m in enumerate(machines):

        print("Configuring sshd on remote machine...")

        # Connect once to add the machine to the known hosts file
        subprocess.run(
            f"ssh {hk} blocked@{m} -x test".split(" ")
        )

        # Increase the number of concurrent connections that this machine will support
        subprocess.run(
            f"ssh {hk} blocked@{m} -x ".split(" ")
            + [
                "sudo sed -i -e 's/.*MaxStartups.*/MaxStartups 256/' /etc/ssh/sshd_config && "
                "sudo sed -i -e 's/.*MaxSessions.*/MaxSessions 256/' /etc/ssh/sshd_config && "
                "sudo systemctl restart ssh"
            ]
        )
        time.sleep(0.5)

        # Ensure that each machine has sshfs installed
        print("Installing sshfs on remote machine...")
        subprocess.run(
            f"ssh {hk} blocked@{m} -x sudo apt update".split(" "), capture_output=True
        )
        subprocess.run(
            f"ssh {hk} blocked@{m} -x sudo apt install sshfs".split(" "), capture_output=True
        )

        print(f"Mounting sim root ({sim_root}) on remote machine...")

        sftp_location = "/usr/lib/openssh/sftp-server"
        if not os.path.isfile(sftp_location):
            sftp_location = "/usr/libexec/openssh/sftp-server"

        # Mount the simulation root
        i = i + 34567
        procs.append(subprocess.Popen(f"ncat -l -p {i} -e {sftp_location}".split(" ")))
        time.sleep(1)
        procs.append(
            subprocess.Popen(
                f"ssh {hk} -t -R {i+256}:localhost:{i} blocked@{m} -x".split(" ")
                + [
                    f"mkdir -p sim_root; sshfs {hk} localhost:{sim_root} sim_root -o directport={i+256};"
                ]
            )
        )

        print(f"Mounting traces ({trace_dir}) on remote machine...")

        # Mount the trace root
        i += 1024
        procs.append(subprocess.Popen(f"ncat -l -p {i} -e {sftp_location}".split(" ")))
        time.sleep(1)
        procs.append(
            subprocess.Popen(
                f"ssh {hk} -t -R {i+256}:localhost:{i} blocked@{m} -x".split(" ")
                + [
                    f"mkdir -p traces; sshfs {hk} localhost:{trace_dir} traces -o directport={i+256};"
                ]
            )
        )

    for trace_set in commands:
        commands[trace_set] = (
            commands[trace_set]
            .replace(sim_root, "sim_root")
            .replace(trace_dir, "traces")
        )

    outputs_root = outputs_root.replace(sim_root, "sim_root")

    # Spawn a number of threads to handle each simulation, and do some amount of work-sharing
    def run_commands(m: str):
        while len(commands) > 0:
            next_trace_set = next(iter(commands))
            next_command = commands.pop(next_trace_set)

            print(f"Running trace {next_trace_set} on machine {m}")
            # print(f"  command: {next_command}")
            # print(f"  output: {outputs_root}/{next_trace_set}.out")
            # print(f"  error: {outputs_root}/{next_trace_set}.err")

            final_command = f"nohup ssh {hk} blocked@{m} -x".split(" ") + [
                f"{next_command}"
                f" < /dev/null"
                f" > {outputs_root}/{next_trace_set}.out"
                f" 2> {outputs_root}/{next_trace_set}.err"
            ]
            # print(f"  total cmd: {final_command}")

            rc = subprocess.run(
                final_command,
                capture_output=True,
            )

    threads = []
    for m in machines:
        for i in range(nt):
            #  actually spawn the threads
            t = threading.Thread(target=run_commands, args=(m,))
            t.start()
            threads.append(t)

            time.sleep(1)

    for t in threads:
        t.join()

    time.sleep(30)

    print("It appears that all of the jobs have completed.")
    print("Please confirm and then press enter to continue.")
    input()

    for proc in procs:
        try:
            proc.kill()
        except:
            pass


if __name__ == "__main__":
    args = parse_arguments()

    # Determine important paths
    project_root = os.path.realpath(
        os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
    )
    sim_name = f'{args.name}-{datetime.datetime.now().strftime("%Y-%m-%d-%H%M%S")}'
    if args.sim_root is None:
        sim_root = f"{project_root}/sims/{sim_name}"
    else:
        sim_root = f"{os.path.realpath(args.sim_root)}/{sim_name}"
    sim_root = os.path.realpath(sim_root)
    outputs_root = os.path.realpath(f"{sim_root}/outputs")
    tracedir = os.path.realpath(f"{project_root}/traces")
    compile_root = os.path.realpath(f"{sim_root}/build")

    if not args.dry_run:
        # Make the compilation path
        os.makedirs(compile_root, exist_ok=True)
        os.makedirs(outputs_root, exist_ok=True)

        # Copy STDOUT to a logfile
        setup_logging(f"{sim_root}/runsims.log")

    print("Command:", " ".join(sys.argv))

    # Parse the extra parameter substitutions
    args = parse_params(args)

    print()
    print("Compiling ChampSim...")
    print(flush=True)

    if args.dry_run:
        print("DRY RUN -- Not actually compiling champsim")
    else:
        setup_compilation_environment(project_root, args.config, compile_root)

        if args.test_param is None:  # Single-simulation mode
            compile_simulation(project_root, compile_root)
        else:  # Multi-simulation mode
            for config_name in args.test_param:
                setup_config(
                    compile_root, args.config, config_name, args.test_param[config_name]
                )
                compile_simulation(project_root, compile_root)
                cleanup_config(compile_root, config_name)

    print()
    print("Done compiling champsim.")
    print()
    print("Preparing to run simulations...")
    print(flush=True)

    # If we didn't receive any parameters, just run the default
    if args.test_param is None:
        args.test_param = {"": {}}

    commands, trace_sets = prepare_simulation_commands(
        compile_root,
        args.tracefile,
        tracedir,
        args.warmup,
        args.instructions,
        args.test_param,
        find_existing_experiments(args.no_duplicate) if args.no_duplicate else [],
    )

    num_cpus = len(trace_sets[next(iter(trace_sets))])
    print(f"Jobs are simulating {num_cpus} cpus")

    # If using HTCondor to run these simulations, then we'll create a job file
    if not args.dry_run:
        if args.condor:
            create_condor_jobfile(
                sim_root,
                outputs_root,
                commands,
                trace_sets,
                args.test_param,
                num_cpus,
                nice_user=args.nice_user,
            )

    print()
    print("Beginning simulations...")
    print(flush=True)

    # Launch the jobs
    if args.dry_run:
        print("DRY RUN -- Not actually running anything")
    else:
        if args.no_exec:
            print("In no-exec mode, so not running anything.")
        else:
            os.chdir(sim_root)
            if args.condor:
                hostname = socket.gethostname()

                if 'iacoma' in hostname:
                    rc = subprocess.run(
                        "condor_submit -name iacoma200-sched -pool iacoma200-sched jobfile.submit".split(
                            " "
                        )
                    )
                else:
                    rc = subprocess.run("condor_submit jobfile.submit".split(" "))

                if rc.returncode != 0:
                    raise Exception("!ERROR! Could not submit condor jobs!")
            
            elif args.ssh:
                print("Running simulations on remote machines!")

                run_ssh_jobs(
                    args.ssh, args.nt, commands, sim_root, tracedir, outputs_root
                )

            elif args.slurm:

                # TODO: a lot of this is hard-coded right now. Need to
                #       fix this later.
                chunk_size = 64
                batch_args = [
                    "#!/bin/bash",
                    #"--nodes=1",
                    "#SBATCH --mem-per-cpu=4g",
                    f"#SBATCH --tasks={chunk_size}",
                    "#SBATCH --cpus-per-task=1",
                    "#SBATCH --partition=IllinoisComputes",
                    #"--job-name=champ",
                    "#SBATCH --time=72:00:00",
                    f"#SBATCH --account={os.getenv('SLURM_ACCOUNT')}",
                ]

                num_errors = 0
                k = 0

                def get_chunks():
                    keys = [k for k in commands]
                    for i in range(0, len(keys), chunk_size):
                        yield keys[i:i+chunk_size]

                for command_subset in get_chunks():
                    k += 1
                    script_location = f"{sim_root}/launchjobs{k}.sbatch"
                    with open(script_location, "w+") as f:
                        f.write('\n'.join(batch_args) + '\n')
                        f.write('\n')

                        for trace_set in command_subset:
                            srun_command = (
                                    f"srun --partition=IllinoisComputes --ntasks=1 --exclusive -c 1 --output={outputs_root}/{trace_set}.out --error={outputs_root}/{trace_set}.err {commands[trace_set]} &"
                            )

                            f.write(srun_command + '\n')

                    rc = subprocess.run(f"bash {script_location}".split(" "))

                    if rc.returncode != 0:
                        num_errors += 1

                if num_errors > 0:
                    raise Exception(
                        f"!ERROR! Encountered {num_errors} when running simulations!"
                    )
                    

            else:
                def run_trace_set(tset):
                    with open(f"{outputs_root}/{tset}.out", "w+") as stdout:
                        with open(f"{outputs_root}/{tset}.err", "w+") as stderr:
                            return subprocess.run(commands[tset].split(" "),
                                                    stdout=stdout,
                                                    stderr=stderr)

                num_errors = 0
                pool = multiprocessing.Pool(args.nt)
                errs = pool.map(run_trace_set, commands)
                for rc in errs:
                    if rc.returncode != 0:
                        num_errors += 1
                if num_errors > 0:
                    raise Exception(
                        f"!ERROR! Encountered {num_errors} when running simulations!"
                    )

    print(f"Artifacts located in {sim_root}")
