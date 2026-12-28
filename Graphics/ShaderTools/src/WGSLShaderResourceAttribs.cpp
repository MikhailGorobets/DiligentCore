/*
 *  Copyright 2024-2026 Diligent Graphics LLC
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 *  In no event and under no legal theory, whether in tort (including negligence),
 *  contract, or otherwise, unless required by applicable law (such as deliberate
 *  and grossly negligent acts) or agreed to in writing, shall any Contributor be
 *  liable for any damages, including any direct, indirect, special, incidental,
 *  or consequential damages of any character arising as a result of this License or
 *  out of the use or inability to use the software (including but not limited to damages
 *  for loss of goodwill, work stoppage, computer failure or malfunction, or any and
 *  all other commercial damages or losses), even if such Contributor has been advised
 *  of the possibility of such damages.
 */

#include "WGSLShaderResources.hpp"

namespace Diligent
{

namespace
{

WEB_GPU_BINDING_TYPE GetWebGPUTextureBindingType(WGSLShaderResourceAttribs::TextureSampleType SampleType, bool IsMultisample, bool IsUnfilterable)
{
    using TextureSampleType = WGSLShaderResourceAttribs::TextureSampleType;
    switch (SampleType)
    {
        case TextureSampleType::Float:
            return IsMultisample ?
                (IsUnfilterable ? WEB_GPU_BINDING_TYPE_UNFILTERABLE_FLOAT_TEXTURE_MS : WEB_GPU_BINDING_TYPE_FLOAT_TEXTURE_MS) :
                (IsUnfilterable ? WEB_GPU_BINDING_TYPE_UNFILTERABLE_FLOAT_TEXTURE : WEB_GPU_BINDING_TYPE_FLOAT_TEXTURE);

        case TextureSampleType::UInt:
            return IsMultisample ?
                WEB_GPU_BINDING_TYPE_UINT_TEXTURE_MS :
                WEB_GPU_BINDING_TYPE_UINT_TEXTURE;

        case TextureSampleType::SInt:
            return IsMultisample ?
                WEB_GPU_BINDING_TYPE_SINT_TEXTURE_MS :
                WEB_GPU_BINDING_TYPE_SINT_TEXTURE;

        case TextureSampleType::UnfilterableFloat:
            return IsMultisample ?
                WEB_GPU_BINDING_TYPE_UNFILTERABLE_FLOAT_TEXTURE_MS :
                WEB_GPU_BINDING_TYPE_UNFILTERABLE_FLOAT_TEXTURE;

        case TextureSampleType::Depth:
            return IsMultisample ?
                WEB_GPU_BINDING_TYPE_DEPTH_TEXTURE_MS :
                WEB_GPU_BINDING_TYPE_DEPTH_TEXTURE;

        default:
            UNEXPECTED("Unexpected texture sample type");
            return WEB_GPU_BINDING_TYPE_DEFAULT;
    }
}

} // namespace

WGSLShaderResourceAttribs::WGSLShaderResourceAttribs(const char*        _Name,
                                                     ResourceType       _Type,
                                                     Uint16             _ArraySize,
                                                     RESOURCE_DIMENSION _ResourceDim,
                                                     TEXTURE_FORMAT     _Format,
                                                     TextureSampleType  _SampleType,
                                                     uint16_t           _BindGroup,
                                                     uint16_t           _BindIndex,
                                                     Uint32             _BufferStaticSize) noexcept :
    Name{_Name},
    ArraySize{_ArraySize},
    Type{_Type},
    ResourceDim{_ResourceDim},
    Format{_Format},
    BindGroup{_BindGroup},
    BindIndex{_BindIndex},
    SampleType{_SampleType},
    BufferStaticSize{_BufferStaticSize}
{
}

SHADER_RESOURCE_TYPE WGSLShaderResourceAttribs::GetShaderResourceType(ResourceType Type)
{
    static_assert(Uint32{WGSLShaderResourceAttribs::ResourceType::NumResourceTypes} == 13, "Please handle the new resource type below");
    switch (Type)
    {
        case WGSLShaderResourceAttribs::ResourceType::UniformBuffer:
            return SHADER_RESOURCE_TYPE_CONSTANT_BUFFER;

        case WGSLShaderResourceAttribs::ResourceType::ROStorageBuffer:
            return SHADER_RESOURCE_TYPE_BUFFER_SRV;

        case WGSLShaderResourceAttribs::ResourceType::RWStorageBuffer:
            return SHADER_RESOURCE_TYPE_BUFFER_UAV;

        case WGSLShaderResourceAttribs::ResourceType::Sampler:
        case WGSLShaderResourceAttribs::ResourceType::ComparisonSampler:
            return SHADER_RESOURCE_TYPE_SAMPLER;

        case WGSLShaderResourceAttribs::ResourceType::Texture:
        case WGSLShaderResourceAttribs::ResourceType::TextureMS:
        case WGSLShaderResourceAttribs::ResourceType::DepthTexture:
        case WGSLShaderResourceAttribs::ResourceType::DepthTextureMS:
            return SHADER_RESOURCE_TYPE_TEXTURE_SRV;

        case WGSLShaderResourceAttribs::ResourceType::WOStorageTexture:
        case WGSLShaderResourceAttribs::ResourceType::ROStorageTexture:
        case WGSLShaderResourceAttribs::ResourceType::RWStorageTexture:
            return SHADER_RESOURCE_TYPE_TEXTURE_UAV;

        case WGSLShaderResourceAttribs::ResourceType::ExternalTexture:
            LOG_WARNING_MESSAGE("External textures are not currently supported");
            return SHADER_RESOURCE_TYPE_UNKNOWN;

        default:
            UNEXPECTED("Unknown WGSL resource type");
            return SHADER_RESOURCE_TYPE_UNKNOWN;
    }
}

PIPELINE_RESOURCE_FLAGS WGSLShaderResourceAttribs::GetPipelineResourceFlags(ResourceType Type)
{
    return PIPELINE_RESOURCE_FLAG_NONE;
}

WebGPUResourceAttribs WGSLShaderResourceAttribs::GetWebGPUAttribs(SHADER_VARIABLE_FLAGS Flags) const
{
    WebGPUResourceAttribs WebGPUAttribs;
    static_assert(Uint32{WGSLShaderResourceAttribs::ResourceType::NumResourceTypes} == 13, "Please handle the new resource type below");
    switch (Type)
    {
        case ResourceType::UniformBuffer:
        case ResourceType::ROStorageBuffer:
        case ResourceType::RWStorageBuffer:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_DEFAULT;
            break;

        case ResourceType::Sampler:
            WebGPUAttribs.BindingType = (Flags & SHADER_VARIABLE_FLAG_NON_FILTERING_SAMPLER_WEBGPU) ? WEB_GPU_BINDING_TYPE_NON_FILTERING_SAMPLER : WEB_GPU_BINDING_TYPE_FILTERING_SAMPLER;
            break;

        case ResourceType::ComparisonSampler:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_COMPARISON_SAMPLER;
            break;

        case ResourceType::Texture:
        case ResourceType::TextureMS:
            WebGPUAttribs.BindingType = GetWebGPUTextureBindingType(SampleType, /* IsMultisample = */ Type == ResourceType::TextureMS, /* IsUnfilterable = */ (Flags & SHADER_VARIABLE_FLAG_UNFILTERABLE_FLOAT_TEXTURE_WEBGPU));
            break;

        case ResourceType::DepthTexture:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_DEPTH_TEXTURE;
            break;

        case ResourceType::DepthTextureMS:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_DEPTH_TEXTURE_MS;
            break;

        case ResourceType::WOStorageTexture:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_WRITE_ONLY_TEXTURE_UAV;
            break;

        case ResourceType::ROStorageTexture:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_READ_ONLY_TEXTURE_UAV;
            break;

        case ResourceType::RWStorageTexture:
            WebGPUAttribs.BindingType = WEB_GPU_BINDING_TYPE_READ_WRITE_TEXTURE_UAV;
            break;

        case ResourceType::ExternalTexture:
            LOG_WARNING_MESSAGE("External textures are not currently supported");
            break;

        default:
            UNEXPECTED("Unknown WGSL resource type");
    }

    if (Type == ResourceType::Texture ||
        Type == ResourceType::TextureMS ||
        Type == ResourceType::DepthTexture ||
        Type == ResourceType::DepthTextureMS ||
        Type == ResourceType::WOStorageTexture ||
        Type == ResourceType::ROStorageTexture ||
        Type == ResourceType::RWStorageTexture)
    {
        WebGPUAttribs.TextureViewDim = GetResourceDimension();
    }
    WebGPUAttribs.UAVTextureFormat = Format;
    return WebGPUAttribs;
}

} // namespace Diligent
