<div align="center">

# TorchCodec for HCU

</div>

## Open Source Attribution

This repository is based on [TorchCodec](https://github.com/meta-pytorch/torchcodec.git) and contains changes for HCU/HIP and MacCodecSDK environments.

* Direct upstream: [Meta PyTorch TorchCodec](https://github.com/meta-pytorch/torchcodec.git)
* Upstream branch: release/0.15
* Upstream tag: v0.15.0
* Upstream baseline commit: dc0f10da1fa2c807dedb7ed97de7b36d762b968b
* Third-party inventory: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
* License: BSD-3-Clause
* Upstream-derived historical reference: [README_ORIGIN.md](README_ORIGIN.md)

## Modification Scope

The changes adapt TorchCodec decoding, encoding, build, packaging, and tests for HCU/HIP and MacCodecSDK. Unless explicitly stated otherwise, upstream-originated files remain governed by their inherited BSD-3-Clause license terms.

Modified by Hygon Information Technology Co., Ltd.

## Build and Installation

### Requirements

* DTK 26.04.1
* Python >= 3.10
* PyTorch built for the target HCU environment, Pytorch >= 2.12
* MacCodecSDK built for the target HCU environment
* Pybind11 built for the target HCU environment

### Prepare the Environment

```Bash
source /opt/dtk/env.sh
curl -f -C - \
    -o MacCodecSDK-V1.23.tar.gz \
    "https://download.sourcefind.cn:65024/file/5/编解码开发工具/开发工具/MacCodecSDK/MacCodecSDK-V1.23.tar.gz"
tar -xzvf MacCodecSDK-V1.23.tar.gz
source MacCodecSDK/env.sh
pip install pybind11
```

### Build from Source

Build the source wheel with the HCU toolchain:

```Bash
export ENABLE_CUDA=1
export I_CONFIRM_THIS_IS_NOT_A_LICENSE_VIOLATION=True
export pybind11_DIR=/usr/local/lib/python3.10/dist-packages/pybind11/share/cmake/pybind11/

CC=hipcc CXX=hipcc python setup.py bdist_wheel
```

### Package and Install

Repair the generated wheel for the current manylinux platform:

```Bash
mkdir -p manylinux
export PYTHON_VERSION="$(python3 -c 'import platform; print(platform.python_version())')"
export TORCH_LOCATION=$(pip show torch | awk -F': ' '/^Location:/ {print $2}')
export LD_LIBRARY_PATH="${TORCH_LOCATION}/torch/lib:${LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH="${TORCH_LOCATION}/torchcodec:${LD_LIBRARY_PATH}"
export PLATFORM=$(ldd --version | awk '{print $NF}' | head -n1 | awk -F "." '{print "manylinux_"$1"_"$2"_x86_64"}')
pip install auditwheel patchelf

auditwheel repair --plat "${PLATFORM}" --only-plat \
    --exclude libgalaxyhip.so.5 \
    --exclude libMIOpen.so.1 \
    --exclude librccl.so.1 \
    --exclude libhipblas.so.0 \
    --exclude libhipfft.so \
    --exclude libhiprand.so.1 \
    --exclude libhipsolver.so.0 \
    --exclude libhipsparse.so.0 \
    --exclude libhipnn.so \
    --exclude librocblas.so.0 \
    --exclude librocsolver.so.0 \
    --exclude librocfft.so.0 \
    --exclude librocrand.so.1 \
    --exclude librocsparse.so.0 \
    --exclude librocm_smi64.so.2 \
    --exclude librocfft-device-0.so.0 \
    --exclude librocfft-device-1.so.0 \
    --exclude librocfft-device-2.so.0 \
    --exclude librocfft-device-3.so.0 \
    --exclude libc10.so \
    --exclude libc10_hip.so \
    --exclude libtorch_cpu.so \
    --exclude libtorch_hip.so \
    --exclude libtorch_python.so \
    --exclude libtorch.so \
    --exclude libsox.so \
    --exclude libomp.so \
    --exclude libhipblaslt.so.0 \
    --exclude libhipblas.so.2 \
    --exclude libhipfft.so.0 \
    --exclude libhipsparse.so.1 \
    --exclude librocblas.so.4 \
    --exclude librocsparse.so.1 \
    --exclude libnuma.so.1 \
    --exclude 'libpython*' \
    -w ./manylinux \
    dist/*.whl

pip install ./manylinux/torchcodec-*.whl --no-deps --force-reinstall
```

Source wheels are written to `dist/`, and repaired wheels are written to `manylinux/`.

## Testing and Accuracy

Start a new terminal that has not sourced the MacCodecSDK environment, then run the configured public TorchCodec test modules:

```Bash
source /opt/dtk/env.sh
source MacCodecSDK/env.sh
export IN_FBCODE_TORCHCODEC=1
python -m pytest test -vs
```

## References

* [TorchCodec direct upstream](https://github.com/meta-pytorch/torchcodec.git)
* [Upstream-derived historical reference](README_OGIGIN.md)

## License

BSD-3-Clause License

Additional modifications copyright: Copyright 2026 Hygon Information Technology Co., Ltd.
