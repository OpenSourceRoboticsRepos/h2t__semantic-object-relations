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
from confusion_matrix import ConfusionMatrix


#%%
def run_evaluation():
    
    #%% Prepare experiments
    
    utils.resetDirectory(cfg.experiments_dir)
    
    #%% Run experiments
    
    print("=== Running experiments ===")
    
    for scene_name in cfg.scene_names:
        
        print("== Experiment for scene {} ==".format(scene_name))
        
        pointcloud_file = utils.pointcloudFilePath(scene_name)
        
        output_dir = os.path.join(cfg.experiments_dir, scene_name)
        utils.resetDirectory(scene_name, cfg.experiments_dir)
        
        output_graph_name = os.path.join(output_dir, cfg.output_graph_name)
        
        # call the experiment executable
        print("Running experiment ...")
        
        args = [ pointcloud_file, output_graph_name, 
                cfg.params_common, cfg.params_strategy ]
        
        try:
            ret = subprocess.call( [ cfg.experiment_binary ] + args )
        except FileNotFoundError as e:
            print("[error] Experiment executable not found.")
            print("[error] Please build the experiment executable '{}'".format(
                    cfg.experiment_binary))
            return
        
        if ret == 0:
            print("Experiment finished.")
        else:
            print("Experiment finished with error: {}".format(ret))
    
        print("Results stored in: '{}'".format(output_dir))
        print("")
    
    
    #%% Relabel result graphs
    
    for scene_name in cfg.scene_names:
        print("Relabeling result graphs for scene {}".format(scene_name))
        for hypo_name in cfg.hypo_names:
            utils.relabelResultGraph(scene_name, hypo_name)
        
        
    #%% Run evaluation
    
    print("Allocating evaluation data frame ...")
    eval_data = utils.createEvalDataFrame()
    
    for scene_name in cfg.scene_names:
        
        print("Evaluating results for scene {} ...".format(scene_name))
        
        for hypo_name in cfg.hypo_names:
            
            cm = ConfusionMatrix(scene_name, hypo_name)
            
            row = eval_data.loc[scene_name, hypo_name]
            
            row.tp = cm.tp()
            row.fp = cm.fp()
            row.fn = cm.fn()
            row.tn = cm.tn()
            row.prec = cm.precision()
            row.rec = cm.recall()
            
    
    means = eval_data.groupby("hypo").mean()
    
    #%% Store results
    
    eval_data.to_csv("evaluation_data.csv")
    means.to_csv("evaluation_data_means.csv")

#%%
    
    
if __name__ == "__main__":
    run_evaluation()

