#pragma once

#include "HUH/Types/map.h"

#include <HUH/RHI/Types/fence.h>
#include <HUH/definitions.h>
#include <HUH/lib_defines.h>
#include <driver_types.h>

namespace HUH::Cuda {
class HUH_CUDA_API Stream {
public:
    friend class Function;
    Stream();
    void WaitFence(HUH::RHI::Fence* fence);
    void SignalFence(HUH::RHI::Fence* fence);
    ~Stream();

protected:
    cudaStream_t m_stream = nullptr;
    cudaExternalSemaphore_t GetSemaphore(HUH::RHI::PlatformHandle&& Handle);
    Map<HUH::RHI::PlatformHandle, cudaExternalSemaphore_t> m_fences;
};
}// namespace HUH::Cuda
