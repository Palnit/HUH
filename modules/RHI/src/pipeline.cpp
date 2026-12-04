#include <HUH/RHI/Types/image.h>
#include <HUH/RHI/pipeline.h>

#include <HUH/enum_helper.h>

namespace HUH::RHI {

void Pipeline::Destroy() {
    for (Buffer* buffer : m_createdBuffers) {
        buffer->Destroy();
        delete buffer;
    }
    for (Image* buffer : m_createdImages) {
        buffer->Destroy();
        delete buffer;
    }
}

bool Pipeline::DestroyBuffer(Buffer* buffer) {
    if (buffer == nullptr) {
        return true;
    }
    buffer->Destroy();
    delete buffer;
    return true;
}

bool Pipeline::DestroyImage(Image* buffer) {
    if (buffer == nullptr) {
        return true;
    }
    buffer->Destroy();
    delete buffer;
    return true;
}

std::string ToString(Pipeline::Stages type) {
    std::string result = "";
    if (HUH::CheckFlag(type, Pipeline::Stages::Unknown)) {
        result += "Unknown | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::TopOfPipe)) {
        result += "TopOfPipe | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::DrawIndirect)) {
        result += "DrawIndirect | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::VertexInput)) {
        result += "VertexInput | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::VertexShader)) {
        result += "VertexShader | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::TessellationControlShader)) {
        result += "TessellationControlShader | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::TessellationEvaluationShader)) {
        result += "TessellationEvaluationShader | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::GeometryShader)) {
        result += "GeometryShader | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::FragmentShader)) {
        result += "FragmentShader | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::EarlyFragmentTests)) {
        result += "EarlyFragmentTests | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::LateFragmentTests)) {
        result += "LateFragmentTests | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::ColorAttachmentOutput)) {
        result += "ColorAttachmentOutput | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::ComputeShader)) {
        result += "ComputeShader | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::Transfer)) {
        result += "Transfer | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::BottomOfPipe)) {
        result += "BottomOfPipe | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::Host)) {
        result += "Host | ";
    }
    if (HUH::CheckFlag(type, Pipeline::Stages::AllGraphics)) {
        result += "AllGraphics | ";
    }
    result = result.substr(0, result.size() - 3);
    return result;
}
}// namespace HUH::RHI