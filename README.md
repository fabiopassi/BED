# BED

`BED` (Buggy EDitor) is a terminal-based text editor for LINUX written in C.

It has basic editing functionalities (copy, cut, paste, undo, find, ...) and basic syntax highlighting for some popular programming languages.

## Installation

The only dependency required to use `BED` is the `ncurses` library, used for rendering in the terminal.  
If you do not have it installed on your LINUX system, you can find the instructions to install it [at this link](https://ostechnix.com/how-to-install-ncurses-library-in-linux/ "Link for ncurses").  
For your comfort, I also report here the commands required to install ncurses with the most popular package managers (taken from the link above):

```bash
sudo pacman -S ncurses                              # For arch-based distros
sudo yum install ncurses-devel                      # Fedora & co
sudo dnf install ncurses-devel                      # Fedora & co
sudo apt install libncurses5-dev libncursesw5-dev   # Debian and Ubuntu-based distros
```

> At the link above you can also find instructions on how to build ncurses from source (useful for systems where you cannot use `sudo`, like HPC clusters).

Before using the editor, run the following command in this directory:

```bash
chmod +x setup.sh
./setup.sh
```

This command copies the files required for syntax highlighting in your home (as a hidden directory), builds the bed executable and copies it in the user's bin directory  (if `$HOME/bin` exists).

## Usage

To edit a file with `BED`, simply type in the terminal:

```bash
./build/bed ${PATH_TO_FILE}
```

Where `${PATH_TO_FILE}` is the path to the file you want to edit.  
If the file does not exist, an empty file is created.

Once you are into `BED`, type `CTRL+H` to open the help, where all the commands are listed. Re-type `CTRL+H` to exit the help.

> NOTE: If you have a $HOME/bin directory and it is part of your $PATH environment variable, then you can call `bed` from anywhere after the installation (like any shell command).
>
> NOTE: By default, syntax highlighting is disabled. Activate it with `CTRL+Y`.

## Uninstall

To uninstall `BED` and clean the auxiliary files copied by `setup.sh`, simply type in the terminal:

```bash
chmod +x uninstall.sh
./uninstall.sh
cd ..
rm -rf BED
```

## BED preview

Hereafter is a preview of `BED` during execution (with syntax highlighting enabled) and of `BED`'s help.

![BED modifying BED](./images/bed_exec.png)

![BED help](./images/bed_help.png)
