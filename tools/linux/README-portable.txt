Bloody Code for Linux x86-64, portable

To start it:  ./bloody-code, or in a terminal ./bin/bloody-code FOLDER,
              which gives the terminal back at once. --help lists the rest.
What it keeps: settings, open files, logs and copies of unsaved text, all in
              the folder data here. Take the whole folder along to take them
              with you. Without the folder data it uses your home folder.
Its icon:     under Wayland, the window shows it only with an installed version,
              because it comes from the entry in the menu.
To update:    unpack the new version, delete its folder data, and move the
              folder data from here into it.
To remove it: delete this folder.

It needs glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36), a processor
with AVX2, and a Vulkan driver. When no window opens, bin/bloody-code --wait
says why.

The folder servers has the language servers for JavaScript, TypeScript, CSS,
HTML and JSON, and Node.js to run them, which needs libatomic.so.1 (libatomic1
on Ubuntu and Debian, libatomic on Fedora). Their licenses are in NOTICES.txt there.
