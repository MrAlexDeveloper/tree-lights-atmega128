#!/bin/bash

if [ ! -f "../tree_sim.c" ]; then
    echo "../tree_sim.c not found"
    exit 1
fi

cp -v ../tree_sim.c .

make clean
make

ls -la tree_sim*
