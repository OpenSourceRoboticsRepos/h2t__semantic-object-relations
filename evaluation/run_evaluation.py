#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Run experiments and evaluation.

@author: kartmann
"""

#%%
import os
import subprocess

import evaluation_config as cfg
import evaluation_utils as utils

#%% Prepare experiments

utils.resetDirectory(cfg.experiments_dir)

#%% Run experiments

print("=== Running experiments ===")

for scene_name in cfg.scene_names:
    
    print("== Experiment for scene {} ==".format(scene_name))
    
    pointcloud_file = os.path.join(cfg.pointcloud_dir, scene_name + ".pcd")
    
    output_dir = os.path.join(cfg.experiments_dir, scene_name)
    utils.resetDirectory(scene_name, cfg.experiments_dir)
    
    output_graph_name = os.path.join(output_dir, "graph")
    
    # call the experiment executable
    print("Running experiment ...")
    
    args = [pointcloud_file, output_graph_name, 
            cfg.params_common, cfg.params_strategy ]
    
    ret = subprocess.call( [ cfg.experiment_binary ] + args )
    
    if ret == 0:
        print("Experiment finished.")
    else:
        print("Experiment finished with error: {}".format(ret))

    print("Results stored in: '{}'".format(output_dir))
    print("")


#%% Run evaluation



































