
#%% Location and name of binary to run the experiments

experiment_binary_dir = "../SemanticObjectRelations/build/bin/"
experiment_binary_name = "SemanticObjectRelationsExperiment"

experiment_binary = experiment_binary_dir + experiment_binary_name

#%% names of all scenes
scene_names = []
scene_names += ["R" + str(i) for i in range(1, 9)] # real scenes
scene_names += ["S" + str(i) for i in range(1, 5)] # simulated scenes
scene_names += ["VL", "VP"] # validation scenes

#%%




