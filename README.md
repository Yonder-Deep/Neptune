<div align="center">
    <img src="https://github.com/Yonder-Deep/Neptune/blob/main/logo.png" alt="Yonder Deep Logo" width="200">
    <h1>Neptune</h1>
    <p>Software for Yonder Deep's 2026 - 2027 USV</p>
</div>

## Getting Started:
The project is divided such that onboard C++ code resides within [**neptune/**](neptune/) and the Python/Typescript GUI is found in [**web_app/**](web_app/). The simulation software is separately developed at [**Yonder-Deep/Neptune-sim**](https://github.com/Yonder-Deep/Neptune-sim).

### The C++ Container in [**neptune/**](neptune/)
After cloning this repository, ensure you have both **Make** (likely already on your system) and a recent-ish version of **Docker** installed and available on your path. The docker container is orchestrated via [devcontainers](https://containers.dev/).
* If you are using VSCode, you can use the [devcontainers extension](https://marketplace.visualstudio.com/items?itemName=ms-vscode-remote.remote-containers).
* Otherwise, install the [devcontainers cli](https://github.com/devcontainers/cli), either by their included [shell script](https://github.com/devcontainers/cli#install-script) or via `npm install -g @devcontainers/cli`.

The project is intended to be run primarily via **Make**. Calling `make` or `make help` in the repo root or in [**neptune/**](neptune/) will print a help message with the list of Make commands. You must build and run the docker container by either manipulating the VSCode extension (see [**Docs/Docker.md**](Docs/Docker.md)), or from the CLI you may run `make container` to build the container and `make up` to launch it. (Ensure `dockerd` is active, it is required for the container to build or run). Once built, the container need not be rebuilt in order to relaunch it, unless changes to the container are desired.

Assuming the container is running, you may type `make enter` to enter a bash shell inside the container or `make build` to build the code (binaries output into `build/bin/`). Consult `make help` for additional commands.

More detailed info at [`Docs/StartHere.md`](Docs/StartHere.md).

### The Python/Typescript in [**web_app/**](web_app/)
See [**web_app/README.md**](web_app/README.md).

## Branch and Commit Management

A general guideline is to follow  the [conventional commit standard](https://www.conventionalcommits.org/en/v1.0.0/)  and the [conventional branch standard](https://conventionalbranch.org/).

### Main Branch
- `main` is the primary working branch and should always contain stable, tested code.
- All code in `main` must pass automated tests, simulation, and peer review.
- Do not force push to `main`, create your own branch before working on your issue.

### Merge Process
1. Create a pull request from your branch to `main`
2. Ensure all tests pass (and write your own as needed)
3. Test in simulation if possible
4. Request review from at least one team member
5. Address review comments
6. Merge only after approval


## Inline Comments
- Use inline comments for complex logic or non-obvious decisions
- Explain the "why," not the "what"
- Keep comments up-to-date with code changes
- Please do not fill files with obvious comments


## AI Coding Policy
There is no enforced rule about which agents can or cannot be used. You are welcome to use AI according to your own judgement. However:
1. You are always responsible for *all* of the code within pull requests you open, regardless of if you or an agent produced it.
2. You are expected to check AI code yourself, to follow good coding practices, and to match the style of the codebase before you ask for review.
3. Write pull requests descriptions yourself. It is better to produce a short description of what you understand rather than generate one you do not. If you do not know enough about the code you are pushing to write a description for a pr, you are likely violating point 2.

## Contact
If you have any questions or concerns about this project, please contact us:
- Team members should use the discord channels
- Non team members: Open a Github issue.
