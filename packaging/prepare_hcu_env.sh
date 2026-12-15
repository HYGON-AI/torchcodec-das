#!/usr/bin/env bash
set -euo pipefail

: "${HCU_DTK:?Set HCU_DTK from the CI matrix}"
: "${HCU_TORCH:?Set HCU_TORCH from the CI matrix}"
: "${HCU_TORCHVISION:?Set HCU_TORCHVISION from the CI matrix}"
: "${HCU_TRITON:?Set HCU_TRITON from the CI matrix}"
: "${HCU_PYTHON:?Set HCU_PYTHON from the CI matrix}"

if [[ "$HCU_DTK" == 26041 ]]; then
  if [[ ! -f /opt/dtk-26.04.1/env.sh ]]; then
    curl -fL --retry 3 -o /tmp/DTK-26.04.1.tar.gz \
      http://42.228.13.241:18000/dtk-pkg/dtk26.04.1/DTK-26.04.1-Ubuntu20.04.1-x86_64.tar.gz
    tar xzf /tmp/DTK-26.04.1.tar.gz -C /opt
  fi
  ln -sfn /opt/dtk-26.04.1 /opt/dtk
  wheel_dtk=dtk2604
  indexes=(
    http://10.16.1.201:9929/das_nightly/dtk2604-rc4/+simple/
    http://12.12.12.201:9929/das_nightly/dtk2604-rc4/+simple/
  )
  aicc_major=1.0.0
else
  wheel_dtk=dtk2610
  indexes=(http://10.16.1.201:9929/das_nightly/dtk2610/+simple/)
  aicc_major=2.0.0
fi
ls -ld /opt/dtk
source /opt/dtk/env.sh
if [[ "$HCU_DTK" == 2610 ]] || ! command -v aicc >/dev/null; then
  curl -fL --retry 3 -o /tmp/hcu_llvm_installer.sh \
    http://42.228.13.241:18000/ai_cc/Nightly/hcu_llvm_installer.sh
  bash /tmp/hcu_llvm_installer.sh --major "$aicc_major"
  source /opt/dtk/env.sh
fi
command -v aicc >/dev/null || { echo 'aicc installation failed' >&2; exit 1; }

repo_root="$(cd "$(dirname "$0")/.." && pwd)"
index_args=()
for index in "${indexes[@]}"; do index_args+=(--index "$index"); done
selection="$(python "$repo_root/packaging/select_hcu_wheels.py" \
  --dtk "$wheel_dtk" --python "$HCU_PYTHON" --torch "$HCU_TORCH" \
  --torchvision "$HCU_TORCHVISION" --triton "$HCU_TRITON" \
  --flash-attn 2.8.4 "${index_args[@]}")"
mapfile -t wheel_urls <<< "$selection"
python -m pip install -i https://pypi.tuna.tsinghua.edu.cn/simple "${wheel_urls[@]}"
python -m pip install -i https://pypi.tuna.tsinghua.edu.cn/simple \
  numpy==2.1.0 scipy==1.13.1 numba==0.61.2 \
  tensorboard==2.18.0 tensorboard-data-server==0.7.2 pandas==2.2.3 \
  'pytest>=8.2,<9' 'pytest-asyncio>=0.24,<1' 'pluggy>=1.5,<2' pillow \
  'setuptools>=81,<82'
if [[ "$HCU_DTK" == 26041 ]]; then
  python -m pip install 'http://10.16.1.201:9929/open/deps/+f/600/4bb8d8b831c55/hcusmi-1.0.0+630c16a6.dirty-py3-none-any.whl#sha256=6004bb8d8b831c552a867633ac0c91102f4e8b9882e7b0e1387bd5421c31131b'
fi
