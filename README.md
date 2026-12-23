# Nura Tricks

Kirigami / Qt6 companion app for **Nura Duranium** (immutable Linux on Coolpad CPDAY11) that manages:

- **Container China Mirror Switch**: Toggle Ubuntu 24.04 ARM64 APT repositories inside the rootless Distrobox/Podman app container (`nura-ai`) between **Tsinghua TUNA (`mirrors.tuna.tsinghua.edu.cn/ubuntu-ports`)** and official Ubuntu mirrors without modifying the immutable read-only host `/usr` or requiring root privileges.
- **One-tap Containerized Apps**: Install, check updates, upgrade, launch, and uninstall **Antigravity**, **ChatGPT**, **DSH Desktop**, and **native ARM64 Steam** inside a rootless Ubuntu 24.04 Distrobox container.

## Building & Testing

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
python3 test_nura_tricks.py
```
