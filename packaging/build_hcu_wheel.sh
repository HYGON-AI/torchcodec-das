#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

[[ -f /opt/dtk/env.sh ]] || { echo 'DTK: /opt/dtk/env.sh is missing' >&2; exit 1; }
source /opt/dtk/env.sh
command -v hipcc >/dev/null || { echo 'DTK: hipcc is missing' >&2; exit 1; }
command -v aicc >/dev/null || { echo 'aicc is missing' >&2; exit 1; }
python -c 'import torch' || { echo 'torch is missing' >&2; exit 1; }

python -m pip install 'setuptools>=81,<82' wheel auditwheel patchelf pybind11
if [[ ! -e /usr/lib/x86_64-linux-gnu/librt.so ]]; then
  ln -s /lib/x86_64-linux-gnu/librt.so.1 /usr/lib/x86_64-linux-gnu/librt.so
fi
if [[ ! -f MacCodecSDK/env.sh ]]; then
  curl -fL --retry 3 -o /tmp/MacCodecSDK-V1.23.tar.gz \
    'https://download.sourcefind.cn:65024/file/5/编解码开发工具/开发工具/MacCodecSDK/dtk26.04.1/MacCodecSDK-V1.23.tar.gz'
  tar xzf /tmp/MacCodecSDK-V1.23.tar.gz
fi
set +u
source MacCodecSDK/env.sh
set -u
export ENABLE_CUDA=1 I_CONFIRM_THIS_IS_NOT_A_LICENSE_VIOLATION=True
export pybind11_DIR="$(python -m pybind11 --cmakedir)"
CC=hipcc CXX=hipcc python setup.py bdist_wheel

mkdir -p manylinux
TORCH_LOCATION="$(python -c 'import os,torch; print(os.path.dirname(torch.__file__))')"
export LD_LIBRARY_PATH="${TORCH_LOCATION}/lib:${TORCH_LOCATION}:${LD_LIBRARY_PATH:-}"
PLATFORM="$(ldd --version | head -n1 | awk '{split($NF,v,"."); print "manylinux_"v[1]"_"v[2]"_x86_64"}')"
auditwheel repair --plat "$PLATFORM" --only-plat \
  --exclude libgalaxyhip.so.5 --exclude libMIOpen.so.1 --exclude librccl.so.1 \
  --exclude libhipblas.so.0 --exclude libhipfft.so --exclude libhiprand.so.1 \
  --exclude libhipsolver.so.0 --exclude libhipsparse.so.0 --exclude libhipnn.so \
  --exclude librocblas.so.0 --exclude librocsolver.so.0 --exclude librocfft.so.0 \
  --exclude librocrand.so.1 --exclude librocsparse.so.0 --exclude librocm_smi64.so.2 \
  --exclude librocfft-device-0.so.0 --exclude librocfft-device-1.so.0 \
  --exclude librocfft-device-2.so.0 --exclude librocfft-device-3.so.0 \
  --exclude libc10.so --exclude libc10_hip.so --exclude libtorch_cpu.so \
  --exclude libtorch_hip.so --exclude libtorch_python.so --exclude libtorch.so \
  --exclude libsox.so --exclude libomp.so --exclude libhipblaslt.so.0 \
  --exclude libhipblas.so.2 --exclude libhipfft.so.0 --exclude libhipsparse.so.1 \
  --exclude librocblas.so.4 --exclude librocsparse.so.1 --exclude libnuma.so.1 \
  --exclude 'libpython*' -w manylinux dist/*.whl
