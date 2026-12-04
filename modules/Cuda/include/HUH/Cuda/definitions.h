#pragma once

#include <HUH/logging.h>
#include <cuda.h>
#include <driver_types.h>
#include <nvJitLink.h>

inline HUH::LogCategory LogCuda("Cuda");

std::string HUH_CUDA_API ToString(cudaError_t err);
std::string HUH_CUDA_API ToString(CUresult err);
std::string HUH_CUDA_API ToString(nvJitLinkResult err);

namespace HUH {

#define HUH_CUDA_ERR(Func) \
    if (auto err = Func; err != cudaSuccess)

#define HUH_CU_ERR(Func) \
    if (auto err = Func; err != CUDA_SUCCESS)

#define HUH_JITLIINK_ERR(Func) \
    if (auto err = Func; err != NVJITLINK_SUCCESS)

}// namespace HUH
