#!/bin/bash

# Copy files required for syntax highlighting in user's home (as hidden directory)
SYNT_HIGH_DIR="syntax_highlighting_src"

if [ -d "${HOME}/.${SYNT_HIGH_DIR}}" ]; then
    rm -r "${HOME}/.${SYNT_HIGH_DIR}"
fi

cp -r $SYNT_HIGH_DIR "${HOME}/.${SYNT_HIGH_DIR}"

# Build BED executable
if [ -f "./build/bed" ]; then
    make clean
fi
make

# Copy bed executable in user's home (bin directory, if existent)
if [ -d ${HOME}/bin ]; then
    cp ./build/bed ${HOME}/bin 
fi
