#!/bin/bash

# Remove files for syntax highlighting in user's home (copied in setup.sh as hidden directory)
SYNT_HIGH_DIR="syntax_highlighting_src"

if [ -d "${HOME}/.${SYNT_HIGH_DIR}" ]; then
    rm -r "${HOME}/.${SYNT_HIGH_DIR}"
fi

# Remove bed executable in user's home (bin directory, if existent)
if [ -f ${HOME}/bin/bed ]; then
    rm ${HOME}/bin/bed
fi

# Optional ncurses removal
echo "NOTE: Remember to uninstall ncurses if you do not want it anymore on your machine."
