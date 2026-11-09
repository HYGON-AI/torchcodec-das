---
name: hcu-wheel
description: Build, test, and publish the HCU torchcodec manylinux wheel.
---

# HCU wheel

Use the Hygon PyTorch 2.9.0 / DTK 26.04 Python 3.10 base image. The preparation script installs DTK 26.04.1, updates `/opt/dtk`, and installs aicc 1.0.0 when needed.

```bash
bash packaging/prepare_hcu_env.sh
bash packaging/build_hcu_wheel.sh
python -m pip install --no-deps --force-reinstall manylinux/torchcodec-*.whl
bash packaging/test_hcu_wheel.sh
```

The build script checks DTK, torch, and aicc before installing its other build dependencies. Its output is `manylinux/*.whl`. CI uses the same script for PR and push builds, then tests the installed wheel. Test failures produce `log/*.log` and `log/*.xml`; the CI test step uses `continue-on-error: true`. Only the push release job runs `packaging/publish_hcu_wheel.sh` with `NIGHTLY_PASSWORD` from a repository secret.
