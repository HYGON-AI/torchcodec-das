#include "hip/hip_runtime.h"
// Copyright (c) Meta Platforms, Inc. and affiliates.
// All rights reserved.
//
// This source code is licensed under the BSD-style license found in the
// LICENSE file in the root directory of this source tree.
//
// Copyright (c) 2026 Hygon Information Technology Co., Ltd.
// SPDX-License-Identifier: BSD-3-Clause

#include "CUDACommon.h"
#include <torch/csrc/inductor/aoti_torch/c/shim.h>
#include "StableABICompat.h"
#include "ValidationUtils.h"

namespace facebook::torchcodec {

hipStream_t get_current_cuda_stream(int32_t device_index) {
  // This is the documented and blessed way to get the current HIP stream with
  // the stable ABI. aoti_torch_get_current_cuda_stream, TORCH_ERROR_CODE_CHECK,
  // and the corresponding torch/csrc/inductor/aoti_torch/c/shim.h header are
  // all safe to use:
  // https://github.com/pytorch/pytorch/blob/7bc8d4b0648e1d364dce0104c3aea2e7e3c1640a/docs/cpp/source/stable.rst?plain=1#L172-L179
  void* stream = nullptr;
  TORCH_ERROR_CODE_CHECK(
      aoti_torch_get_current_cuda_stream(device_index, &stream));
  // Note: no need for checking against nullptr stream, it's a valid default
  // stream value.
  return static_cast<hipStream_t>(stream);
}

// Make waitingStream wait until all work currently enqueued on runningStream
// has completed.
void sync_streams(hipStream_t running_stream, hipStream_t waiting_stream) {
  hipEvent_t event;
  hipError_t err = hipEventCreate(&event);
  STD_TORCH_CHECK(
      err == hipSuccess, "hipEventCreate failed: ", hipGetErrorString(err));

  err = hipEventRecord(event, running_stream);
  STD_TORCH_CHECK(
      err == hipSuccess, "hipEventRecord failed: ", hipGetErrorString(err));

  err = hipStreamWaitEvent(waiting_stream, event, 0);
  STD_TORCH_CHECK(
      err == hipSuccess,
      "hipStreamWaitEvent failed: ",
      hipGetErrorString(err));

  hipEventDestroy(event);
}

void initialize_cuda_context_with_pytorch(const StableDevice& device) {
  // It is important for pytorch itself to create the cuda context. If ffmpeg
  // creates the context it may not be compatible with pytorch.
  // This is a dummy tensor to initialize the cuda context.
  torch::stable::Tensor dummy_tensor_for_cuda_initialization =
      torch::stable::empty(
          {1}, kStableUInt8, std::nullopt, StableDevice(device));
  torch::stable::zero_(dummy_tensor_for_cuda_initialization);
}

void validate_pre_allocated_tensor_shape(
    const std::optional<torch::stable::Tensor>& pre_allocated_output_tensor,
    const FrameDims& frame_dims) {
  if (pre_allocated_output_tensor.has_value()) {
    auto shape = pre_allocated_output_tensor.value().sizes();
    STD_TORCH_CHECK(
        (shape.size() == 3) && (shape[0] == frame_dims.height) &&
            (shape[1] == frame_dims.width) && (shape[2] == 3),
        "Expected tensor of shape ",
        frame_dims.height,
        "x",
        frame_dims.width,
        "x3, got ",
        int_array_ref_to_string(shape));
  }
}

int get_device_index(const StableDevice& device) {
  // PyTorch uses int8_t as its torch::DeviceIndex, but FFmpeg and HIP
  // libraries use int. So we use int, too.
  int device_index = static_cast<int>(device.index());
  STD_TORCH_CHECK(
      device_index >= -1 && device_index < MAX_CUDA_GPUS,
      "Invalid device index = ",
      device_index);

  if (device_index == -1) {
    STD_TORCH_CHECK(
        hipGetDevice(&device_index) == hipSuccess,
        "Failed to get current HIP device.");
  }
  return device_index;
}

} // namespace facebook::torchcodec
