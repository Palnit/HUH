#include <HUH/Cuda/stream.h>
#include <HUH/lib_defines.h>

#include "HUH/Cuda/definitions.h"

#include <cuda_runtime_api.h>

namespace HUH::Cuda {

Stream::Stream() {
    HUH_CUDA_ERR(cudaStreamCreate(&m_stream)) {
        HUH_ELOG(LogCuda, "Error During Initialization of cuda Stream: {}", err)
    }
}

void Stream::WaitFence(HUH::RHI::Fence* fence) {
    auto semaphore = GetSemaphore(fence->GetPlatformHandle());
    if (!semaphore) {
        HUH_WLOG(LogCuda, "No semaphore found for wait operation")
        return;
    }
    cudaExternalSemaphoreWaitParams params{};
    HUH_CUDA_ERR(cudaWaitExternalSemaphoresAsync(&semaphore, &params, 1, m_stream)) {
        HUH_ELOG(LogCuda, "Error while waiting semaphore: {}", err)
    }
}

void Stream::SignalFence(HUH::RHI::Fence* fence) {
    auto semaphore = GetSemaphore(fence->GetPlatformHandle());
    if (!semaphore) {
        HUH_WLOG(LogCuda, "No semaphore found for Signal operation")
        return;
    }
    cudaExternalSemaphoreSignalParams params{};
    params.flags = 0;
    params.params.fence.value = 0;
    HUH_CUDA_ERR(cudaSignalExternalSemaphoresAsync(&semaphore, &params, 1, m_stream)) {
        HUH_ELOG(LogCuda, "Error while signaling semaphore: {}", err)
    }
}

Stream::~Stream() {
    if (m_stream) {
        HUH_CUDA_ERR(cudaStreamDestroy(m_stream)) {
            HUH_ELOG(LogCuda, "Error During Destruction of cuda Stream: {}", err)
        }
    }
}

cudaExternalSemaphore_t Stream::GetSemaphore(HUH::RHI::PlatformHandle&& Handle) {
    auto result = m_fences.Find(Handle);
    if (!result) {
        return *result;
    }
    cudaExternalSemaphoreHandleDesc desc{};
#if defined(HUH_LINUX)
    desc.type = cudaExternalSemaphoreHandleTypeOpaqueFd;
    desc.handle.fd = Handle.Fd;
#elif defined(HUH_WIN)
#endif
    cudaExternalSemaphore_t info{};
    HUH_CUDA_ERR(cudaImportExternalSemaphore(&info, &desc)) {
        HUH_ELOG(LogCuda, "Importin external memory err: {}", err);
    }
    Handle.Deleter.Reset();
    return m_fences.FindOrAdd(std::move(Handle), info);
}

}// namespace HUH::Cuda
