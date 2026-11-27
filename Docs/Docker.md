# Docker

Docker allows us to containerize our app to ensure the environment is the same across all everyone's separate computers. The Docker container determines what is installed into the container that the code runs in.

In order to develop the project, you must start the docker container and develop from within it. See StartHere.md for installations.
How to develop within a container is dependent on your IDE. Visual Studio Code (or a fork capable of using extensions built for vscode) is the recommended approach. If your IDE is not on your list, you'll have to figure out how to develop inside a docker container yourself. Creating a new section for your IDE would be appreciated.

## VSCode
* Open the repository in vscode
* Make sure the [Dev Containers](https://marketplace.visualstudio.com/items?itemName=ms-vscode-remote.remote-containers) extension by Microsoft is installed
* From you command palette (ctrl/cmd on mac + shift + p) run the  `Dev containers rebuild and reopen in container` command.
* When running for the first time, this will take a long time.
You can tell the container is open if the bar at the top of vscode shows `Neptune [Dev Container: neptune]`

Later, you can relaunch directly in the container by choosing the Neptune [Dev Container] option when you select your workspace.

## Neovim
If you are using Neovim as your text editor, the following setup has been verified to work with **v0.11.5**. Instead of trying to remote into the container, since Devcontainers automatically bind-mounts the working directory, it is easier to simply invoke Neovim from your host machine's shell, rather than installing Neovim within the container and replicating your plugin stack therein.
The only important quality of life concern, therefore, is running the C++ language server inside of the container, and orchestrating its communication with Neovim outside of the container. The [Dockerfile](../neptune/Dockerfile) installs [`clangd`](https://github.com/clangd/clangd) as a language server within the container (no need to manually include another one). The main plugin to add to your host machine's Neovim config is [**devcontainers.nvim**](https://github.com/jedrzejboczar/devcontainers.nvim), along with its dependency [**netman.nvim**](https://github.com/miversen33/netman.nvim), using your preferred package manager (example with [Lazy.nvim](https://github.com/folke/lazy.nvim)):
```lua
    {
        'jedrzejboczar/devcontainers.nvim',
        dependencies = { 'miversen33/netman.nvim' },
        opts = {
            always_mount = true,
        }
    },
```
The following configuration is required, though the `clangd` options may be omitted according to personal preference. The important thing is to tell the Neovim LSP client to use the devcontainer injection command provided by `devcontainers.nvim`, which knows nothing in particular about the nature of `clangd`; we simply tell it to invoke `clangd` with these options within the running container.
```lua
vim.lsp.config('clangd', {
  cmd = require('devcontainers').lsp_cmd({
    'clangd',
    '--background-index',
    '--clang-tidy',
  })
})
```
Installing the aforementioned plugins and configuring them is all that is required for a rich LSP experience based on the existing container. Lastly, the LSP will be most reliable when invoking Neovim from [`neptune/`](../neptune) rather than any other directory, and when initially opening an entrypoint like [`src/main.cpp`](../neptune/src/main.cpp) or [`src/sim_main.cpp](../neptune/src/sim_main.cpp) rather than any other files.

### Alternative Approach
The primary aspect by which `devcontainers.nvim` is uniquely advantageous is that it provides filepath mapping for files which are *not* bind-mounted and therefore not openable by or accessible to the Neovim process on your host machine. The singular benefit gained by installing `devcontainers.nvim` and `netman.nvim` is the ability to jump to and read definitions in included library headers and other files that have been installed only in the container (ie `#include <lgpio.h>`). Installing `devcontainers.nvim` alone does not offer that functionality, since it delegates to `netman.nvim` to allow Neovim to browse those files.
Therefore, for completeness, this alternative approach is also documented, and functions entirely on its own without any other plugins to provide a language server, barring the specific case of viewing container-specific library headers. The following Lua is ideally placed in a file like <code>[neptune/](../neptune).nvim.lua</code>, making it a project-specific configuration that automatically loads as long as you globally set `vim.opt.exrc = true;` to tell Neovim to load it. 
```lua
-- neptune/.nvim.lua
-- Adapted from https://gist.github.com/jedrzejboczar/829c5c4eaf4d0bb33007193621bc9d2d

local root_dir = vim.fs.joinpath(vim.fn.getcwd());
local container_workdir = '/workspaces/Neptune/neptune'

require('lspconfig').clangd.setup {
    cmd = {
        'devcontainer', 'exec',
        'clangd',
        '--background-index',
        '--clang-tidy',
        string.format('--path-mappings=%s=%s', root_dir, container_workdir),
    },
}
```
