import os
import subprocess

#%% Directories and param files

pointcloud_dir = "pointclouds"
ground_truth_dir = "ground_truths"
experiments_dir = "experiments"

params_common = "params-common.txt"
params_strategy = "params-strategy.txt"

#%% Location and name of binary to run the experiments

experiment_binary_dir = "../SemanticObjectRelations/build/bin"
experiment_binary_name = "SemanticObjectRelationsExperiment"

experiment_binary = os.path.join(experiment_binary_dir, experiment_binary_name)

#%% names of all scenes
scene_names = []
scene_names += ["R" + str(i) for i in range(1, 9)] # real scenes
scene_names += ["S" + str(i) for i in range(1, 5)] # simulated scenes
scene_names += ["VL", "VP"] # validation scenes

#%% 
def resetDirectory(dirname, basedir = "."):
    
    dir_path = os.path.join(basedir, dirname)
    
    if dirname not in os.listdir(basedir):
        print("Making directory '{}' in '{}'".format(dirname, basedir))
        os.mkdir(dir_path)
        
    else:
        print("Clearing directory '{}' in '{}'".format(dirname, basedir))
        for file in os.listdir(dir_path):
            try:
                os.remove(os.path.join(dir_path, file))
            except IsADirectoryError:
                if file not in scene_names:
                    print("Skipping directory '{}'".format(file))
            except Exception as e:
                print("Could not delete file '{}' in {}:\n{}".format(file, experiments_dir, e))

#%% Prepare experiments

resetDirectory(experiments_dir)    

#%% Run experiments

print("=== Running experiments ===")

for scene_name in scene_names:
    
    print("== Experiment for scene {} ==".format(scene_name))
    
    pointcloud_file = os.path.join(pointcloud_dir, scene_name + ".pcd")
    
    output_dir = os.path.join(experiments_dir, scene_name)
    resetDirectory(scene_name, experiments_dir)
    
    output_graph_name = os.path.join(output_dir, "graph")
    
    # call the experiment executable
    print("Running experiment ...")
    
    args = [ pointcloud_file, output_graph_name, params_common, params_strategy ]    
    ret = subprocess.call( [experiment_binary] + args )
    
    if ret == 0:
        print("Experiment finished.")
    else:
        print("Experiment finished with error: {}".format(ret))

    print("Results stored in: '{}'".format(output_dir))
    print("")


#%% Run evaluation


