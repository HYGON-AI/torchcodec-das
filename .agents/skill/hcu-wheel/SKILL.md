---
name: hcu-wheel
description: Build, test, and publish the HCU torchcodec manylinux wheel.
---

# HCU wheel

Use the Hygon PyTorch 2.9.0 / DTK 26.04 Python 3.10 base image. The preparation script installs DTK 26.04.1, updates `/opt/dtk`, installs aicc 1.0.0 when needed, and selects the newest dated compatible Torch, Triton, flash-attn, and torchvision wheels from the DTK 2604 indexes.

```bash
bash packaging/prepare_hcu_env.sh
bash packaging/build_hcu_wheel.sh
bash packaging/test_hcu_wheel.sh
```

The build script checks DTK, torch, and aicc, installs MacCodecSDK and rppHeaderLib, replaces RPP in DTK, builds and installs the wheel. Its output is `manylinux/*.whl`. CI prepares the environment once in a GPU container, then builds, tests, and publishes in that container. Test runs in a new shell and sources only `/opt/dtk/env.sh`. The test script prints bounded per-module results and keeps full output in `log/*.log` and `log/*.xml`; the CI test step uses `continue-on-error: true`. Only push runs `packaging/publish_hcu_wheel.sh` with `NIGHTLY_PASSWORD` from a repository secret.
