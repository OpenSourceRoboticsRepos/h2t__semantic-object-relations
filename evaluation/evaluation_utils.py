#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Created on Mon Jul 23 11:31:35 2018

@author: kartmann
"""

import os
import evaluation_config as cfg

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
                if file not in cfg.scene_names:
                    print("Skipping directory '{}'".format(file))
            except Exception as e:
                print("Could not delete file '{}' in {}:\n{}".format(
                        file, cfg.experiments_dir, e))
                
                