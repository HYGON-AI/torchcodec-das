#!/usr/bin/env bash
set -Eeo pipefail
trap 'echo "[ERROR] 构建失败：第 ${LINENO} 行执行出错"' ERR

cd "$(dirname "$0")/.."
ROOT="$PWD"
WORKDIR="$(mktemp -d)"

[[ -f /opt/dtk/env.sh ]] || { echo 'DTK: /opt/dtk/env.sh is missing' >&2; exit 1; }
source /opt/dtk/env.sh
command -v hipcc >/dev/null || { echo 'DTK: hipcc is missing' >&2; exit 1; }
command -v aicc >/dev/null || { echo 'aicc is missing' >&2; exit 1; }
python -c 'import torch' || { echo 'torch is missing' >&2; exit 1; }

download() {
  local out="$1" url="$2"
  if [[ -f "$out" ]] && gzip -t "$out" 2>/dev/null; then
    return 0
  fi
  curl -fL -C - -o "$out" "$url" || {
    rm -f "$out"
    curl -fL -o "$out" "$url"
  }
}

cd "$WORKDIR"
download MacCodecSDK-V1.23.tar.gz \
  'https://download.sourcefind.cn:65024/file/5/%E7%BC%96%E8%A7%A3%E7%A0%81%E5%BC%80%E5%8F%91%E5%B7%A5%E5%85%B7/%E5%BC%80%E5%8F%91%E5%B7%A5%E5%85%B7/MacCodecSDK/dtk26.04.1/MacCodecSDK-V1.23.tar.gz'
tar -zxf MacCodecSDK-V1.23.tar.gz
source "$WORKDIR/MacCodecSDK/env.sh"

download rppHeaderLib.tar.gz \
  'https://zzefile.scnet.cn:65011/efile/s/d/cWlhbnlqMQ==/c9d7a9b4fdba8153'
tar -zxf rppHeaderLib.tar.gz
if [[ -d /opt/dtk/include/rpp ]]; then
  rm -rf /opt/dtk/include/rpp.bak
  mv /opt/dtk/include/rpp /opt/dtk/include/rpp.bak
fi
cp -r "$WORKDIR/rppHeaderLib/rpp" /opt/dtk/include/
if [[ -f /opt/dtk/lib/librpp.so.6.0.0 ]]; then
  rm -f /opt/dtk/lib/librpp.so.6.0.0.bak
  mv /opt/dtk/lib/librpp.so.6.0.0 /opt/dtk/lib/librpp.so.6.0.0.bak
fi
cp "$WORKDIR/rppHeaderLib/librpp.so.6.0.0" /opt/dtk/lib/

python -m pip install pybind11 patchelf auditwheel
cd "$ROOT"
rm -rf build dist manylinux
export ENABLE_CUDA=1 I_CONFIRM_THIS_IS_NOT_A_LICENSE_VIOLATION=True
export pybind11_DIR="$(python3 -m pybind11 --cmakedir)"
export HIPCXX=/opt/dtk/llvm/bin/dcc
echo "pybind11_DIR=${pybind11_DIR}"
CC=hipcc CXX=hipcc python setup.py bdist_wheel

mkdir -p manylinux
source "$WORKDIR/MacCodecSDK/env.sh"
export PYTHON_VERSION="$(python3 --version | awk '{print $2}')"
TORCH_LOCATION="$(python -m pip show torch | awk -F': ' '/^Location:/ {print $2}')"
export LD_LIBRARY_PATH="${TORCH_LOCATION}/torch/lib:${LD_LIBRARY_PATH:-}"
export LD_LIBRARY_PATH="${TORCH_LOCATION}/torchcodec:${LD_LIBRARY_PATH}"
PLATFORM="$(ldd --version | awk 'NR==1 {split($NF,v,"."); print "manylinux_"v[1]"_"v[2]"_x86_64"}')"
echo "PLATFORM=${PLATFORM}"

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
  --exclude 'libpython*' -w manylinux dist/torchcodec-*.whl

python -m pip install --no-deps --force-reinstall manylinux/torchcodec-*.whl
ls -lh manylinux/
