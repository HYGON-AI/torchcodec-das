#!/usr/bin/env bash
set -euo pipefail

# Run inside the Hygon PyTorch 2.9.0 / DTK 26.04 base image.
if [[ ! -f /opt/dtk-26.04.1/env.sh ]]; then
  curl -fL --retry 3 -o /tmp/DTK-26.04.1.tar.gz \
    http://42.228.13.241:18000/dtk-pkg/dtk26.04.1/DTK-26.04.1-Ubuntu20.04.1-x86_64.tar.gz
  tar xzf /tmp/DTK-26.04.1.tar.gz -C /opt
fi
ln -sfn /opt/dtk-26.04.1 /opt/dtk
ls -ld /opt/dtk
source /opt/dtk/env.sh
if ! command -v aicc >/dev/null; then
  curl -fL --retry 3 -o /tmp/hcu_llvm_installer.sh \
    http://42.228.13.241:18000/ai_cc/Nightly/hcu_llvm_installer.sh
  bash /tmp/hcu_llvm_installer.sh --major 1.0.0
  source /opt/dtk/env.sh
fi
command -v aicc >/dev/null || { echo 'aicc installation failed' >&2; exit 1; }

python -m pip install \
  'http://10.16.1.201:9929/das_nightly/dtk2604-rc4/+f/55c/e60571f73a277/torch-2.12.0+dtk2604.2611052218.g78bb65-cp310-cp310-manylinux_2_28_x86_64.whl#sha256=55ce60571f73a2779c2b2d7f08d4d7a0ef9d27f3c9d54974faee461738988dbe'
python -m pip install -i https://pypi.tuna.tsinghua.edu.cn/simple \
  numpy==2.1.0 scipy==1.13.1 numba==0.61.2 \
  tensorboard==2.18.0 tensorboard-data-server==0.7.2 pandas==2.2.3
