Bloody Code for Linux x86-64

To install:   ./install.sh
              It installs for you alone, in ~/.local, and needs no root.
To start it:  from the menu, or in a terminal: bloody-code FOLDER
              bloody-code --help lists the rest.
To update:    the same with the newer archive.
To remove:    ~/.local/lib/bloody-code/uninstall.sh
              Your settings stay in ~/.config/bloody-code, and copies of unsaved
              text in ~/.local/state/bloody-code.

It needs glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36), a processor
with AVX2, and a Vulkan driver. When no window opens, bloody-code --wait says
why.
