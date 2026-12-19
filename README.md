# mdocker — A Minimal Container Runtime

A lightweight container runtime implemented in C, inspired by the core concepts behind Docker and Linux containers.

## About

mdocker aims to demonstrate how Linux container isolation works internally by using Linux namespaces, filesystem isolation, and cgroups v2 resource management.

This is an educational project focused on understanding the underlying Linux mechanisms rather than building a production-ready container engine.

## Implemented Features

- [x] Basic process execution using `fork()`, `execvp()` and `waitpid()`
- [x] UTS namespace isolation
- [x] PID namespace isolation
- [x] Container init process with PID 1
- [x] Mount namespace isolation
- [x] Private mount propagation
- [x] Container-specific `/proc` filesystem

## Planned Features

- [ ] Minimal root filesystem using BusyBox
- [ ] Filesystem isolation using `pivot_root()`
- [ ] CPU resource limits using cgroups v2
- [ ] Memory resource limits using cgroups v2
- [ ] PID limits using cgroups v2
- [ ] Improved CLI and error handling
- [ ] Resource cleanup and testing

## Technology Stack

- **Language:** C (C11)
- **Compiler:** GCC
- **Build System:** GNU Make
- **Environment:** Ubuntu on WSL2
- **Kernel:** Linux
- **Isolation:** Linux namespaces
- **Resource Management:** cgroups v2
- **Version Control:** Git

## Build

```bash
make
```

## Run

```bash
sudo ./build/mdocker run /bin/bash
```

Example:

```bash
sudo ./build/mdocker run hostname
```

The current implementation provides UTS, PID and mount namespace isolation. A separate root filesystem and cgroup resource limits are still under development.

## Project Status

Currently under development.

## Disclaimer

This is an educational container-runtime implementation and is not intended to provide production-grade security or isolation for untrusted workloads.
