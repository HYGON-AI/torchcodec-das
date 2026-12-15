#!/usr/bin/env bash
set -Eeo pipefail
trap 'echo "[ERROR] Build failed at line ${LINENO}" >&2' ERR

cd "$(dirname "$0")/.."
ROOT="$PWD"
WORKDIR="$(mktemp -d)"
source /opt/dtk/env.sh

download() {
  local out="$1" url="$2"
  if [[ -f "$out" ]] && gzip -t "$out" 2>/dev/null; then return 0; fi
  curl -fL -C - -o "$out" "$url" || {
    rm -f "$out"
    curl -fL -o "$out" "$url"
  }
}

cd "$WORKDIR"
download MacCodecSDK-dtk-cbc635db-e8fbe21c-centos-7.6-umd-mergeid-339-vaapi.tar.gz \
  'https://zzefile.scnet.cn:65011/efile/s/d/cWlhbnlqMQ==/7bffe8378d16a7db'
tar -zxf MacCodecSDK-dtk-cbc635db-e8fbe21c-centos-7.6-umd-mergeid-339-vaapi.tar.gz
source "$WORKDIR/MacCodecSDK/env.sh"
python -m pip install pybind11 patchelf auditwheel wheel

cd "$ROOT"
rm -rf build dist manylinux
export ENABLE_CUDA=1 I_CONFIRM_THIS_IS_NOT_A_LICENSE_VIOLATION=True
export pybind11_DIR="$(python3 -m pybind11 --cmakedir)"
export HIPCXX=/opt/dtk/llvm/bin/dcc
CC=hipcc CXX=hipcc python setup.py bdist_wheel

mkdir -p manylinux
source "$WORKDIR/MacCodecSDK/env.sh"
export PYTHON_VERSION="$(python3 --version | awk '{print $2}')"
TORCH_LOCATION="$(python -m pip show torch | awk -F': ' '/^Location:/ {print $2}')"
export LD_LIBRARY_PATH="${TORCH_LOCATION}/torch/lib:${LD_LIBRARY_PATH:-}"
export LD_LIBRARY_PATH="${TORCH_LOCATION}/torchcodec:${LD_LIBRARY_PATH}"
PLATFORM="$(ldd --version | awk 'NR==1 {split($NF,v,"."); print "manylinux_"v[1]"_"v[2]"_x86_64"}')"

auditwheel repair --plat "$PLATFORM" \
  --exclude 'libgalaxyhip.so*' --exclude 'libMIOpen.so*' --exclude 'librccl.so*' \
  --exclude 'libhipblas.so*' --exclude 'libhipfft.so*' --exclude 'libhiprand.so*' \
  --exclude 'libhipsolver.so*' --exclude 'libhipsparse.so*' --exclude 'libhipnn.so*' \
  --exclude 'librocblas.so*' --exclude 'librocsolver.so*' --exclude 'librocfft.so*' \
  --exclude 'librocrand.so*' --exclude 'librocsparse.so*' --exclude 'librocm_smi64.so*' \
  --exclude 'librocfft-device-*.so*' --exclude 'libc10.so*' \
  --exclude 'libc10_hip.so*' --exclude 'libtorch_cpu.so*' \
  --exclude 'libtorch_hip.so*' --exclude 'libtorch_python.so*' --exclude 'libtorch.so*' \
  --exclude 'libtorchaudio*' --exclude '_torchaudio*' --exclude 'libsox*' \
  --exclude 'libhipblaslt.so*' --exclude 'libnuma.so*' --exclude 'libibverbs*' \
  --exclude 'libnl*' --exclude 'libmpi*' --exclude 'libpmix*' \
  --exclude 'libhipprof*' --exclude 'libomp.so*' \
  -w manylinux dist/torchcodec-*.whl

wheel=(manylinux/torchcodec-*.whl)
[[ ${#wheel[@]} -eq 1 && -f ${wheel[0]} ]] || { echo 'Expected one manylinux wheel' >&2; exit 1; }
python - "${wheel[0]}" <<'PY'
import sys
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as archive:
    names = archive.namelist()
required = ("avcodec", "avdevice", "avfilter", "avformat", "avutil", "va")
missing = [name for name in required if not any(
    path.startswith(f"torchcodec.libs/lib{name}-") or path.startswith(f"torchcodec.libs/lib{name}.")
    for path in names
)]
if missing:
    raise SystemExit(f"Missing bundled libraries: {', '.join(missing)}")
if any(path.startswith("torchcodec.libs/libnuma-") or path.startswith("torchcodec.libs/libnuma.") for path in names):
    raise SystemExit("libnuma must remain an external dependency")
print("Wheel library check passed")
PY

python -m pip install --no-deps --force-reinstall "${wheel[0]}"
CLEAN_LD_LIBRARY_PATH="$(python - <<'PY'
import os

print(":".join(path for path in os.environ.get("LD_LIBRARY_PATH", "").split(":") if "MacCodecSDK" not in path))
PY
)"
(cd /tmp && LD_LIBRARY_PATH="$CLEAN_LD_LIBRARY_PATH" python -c 'import torchcodec; print("Installed torchcodec:", torchcodec.__version__)')
ls -lh manylinux/
