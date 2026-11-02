# Copyright (c) Meta Platforms, Inc. and affiliates.
# All rights reserved.
#
# This source code is licensed under the BSD-style license found in the
# LICENSE file in the root directory of this source tree.
#
# Copyright (c) 2026 Hygon Information Technology Co., Ltd.
# SPDX-License-Identifier: BSD-3-Clause

import os
import sys
from pathlib import Path

if sys.platform.startswith("linux"):
    # Prefer CLI tools shipped by the wheel over host ffmpeg/ffprobe.
    _package_dir = Path(__file__).resolve().parent
    _bundled_bin_dir = _package_dir / "bin"
    if _bundled_bin_dir.is_dir():
        _path_entries = os.environ.get("PATH", "").split(os.pathsep)
        if str(_bundled_bin_dir) not in _path_entries:
            os.environ["PATH"] = os.pathsep.join(
                [str(_bundled_bin_dir), *_path_entries]
            )

# Note: usort wants to put Frame and FrameBatch after decoders and samplers,
# but that results in circular import.
from ._frame import AudioSamples, Frame, FrameBatch  # usort:skip # noqa
from . import decoders, encoders, samplers, transforms  # noqa

try:
    # Note that version.py is generated during install.
    from .version import __version__  # noqa: F401
except Exception:
    pass

# cmake_prefix_path is needed for downstream cmake-based builds that use
# torchcodec as a dependency to tell cmake where torchcodec is installed and where to find its
# CMake configuration files.
# Pytorch itself has a similar mechanism which we use in our setup.py!
cmake_prefix_path = Path(__file__).parent / "share" / "cmake"
# Similarly, these are exposed for downstream builds that use torchcodec as a
# dependency.
from ._core import core_library_path, ffmpeg_major_version  # usort:skip


# Leverage the Python plugin mechanism to load out-of-the-tree device extensions.
# See https://github.com/pytorch/pytorch/pull/127074 that enabled the same
# plugin support in torch.
# This block should be kept at the end to ensure all the other functions in this
# module that may be accessed by an autoloaded backend are defined.
_TORCHCODEC_DEVICE_BACKEND_AUTOLOAD_VAR_NAME = "TORCHCODEC_DEVICE_BACKEND_AUTOLOAD"
if os.getenv(_TORCHCODEC_DEVICE_BACKEND_AUTOLOAD_VAR_NAME, "1") == "1":
    from importlib.metadata import entry_points

    _backend_extensions = entry_points(group="torchcodec.backends")

    for _backend_extension in _backend_extensions:
        try:
            _entrypoint = _backend_extension.load()
            _entrypoint()
        except Exception as _err:
            raise RuntimeError(
                f"Failed to load the backend extension: {_backend_extension.name}. "
                f"You can disable extension auto-loading with {_TORCHCODEC_DEVICE_BACKEND_AUTOLOAD_VAR_NAME}=0."
            ) from _err
