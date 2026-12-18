# Project contributions and AI assistance

## Project owner · Ausgewanderten

- Selected LastTicket from the proposed topics, set up the public GitHub project and revised the README.
- Chose the Ningbo to Nanjing journey for the booking example.
- **Linux Makefile author** — Ausgewanderten, with assistance from OpenAI Codex. The [Makefile](../Makefile) defines how to build the application and tests, run both booking modes and clean the Linux binaries.

## AI assistance and verification

| Task or file | Assistance from OpenAI ChatGPT / Codex | Verification |
| --- | --- | --- |
| Project scope | Suggested booking scenarios and discussed seat reuse and minimum-change planning. | Compared the workflow with the course requirements. |
| Linux build | Supplied the initial Makefile rules and helped verify the build on Ubuntu under WSL 2. | Ran `make test`, `make demo`, `make run` and `make clean` with g++ 15.2.0. |
| C++ implementation | Generated the initial train model, planner, file handling and command-line interface in `include/` and `src/`. | Built on Windows and Linux and checked booking conflicts, cancellation and persistence. |
| Tests and sample data | Created synthetic orders, C++ tests and the restart scripts in `tests/`. | Compared the planner with exhaustive search in 40,960 cases and tested saves across separate processes. |
| Documentation and Windows scripts | Drafted the README, design notes, demonstration guide, test records, `build.bat` and `demo.bat`. | Checked commands and expected results against local runs. |
| Ningbo to Nanjing example | Updated the station list, demo instructions and save filenames. | Checked the seat change at Wuxi East and confirmed that previous route files remained unchanged. |

No third-party application code was copied into this project.
