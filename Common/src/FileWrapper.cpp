/*
 *  Copyright 2024 Diligent Graphics LLC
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

#include "FileWrapper.hpp"
#include "DataBlobImpl.hpp"

namespace Diligent
{
namespace
{

std::string_view GetFileName(const FileSystemLocation& Location)
{
    const Char* Path = Location.GetPath();
    return Path ? std::string_view{Path} : Location.GetName();
}

} // namespace

bool FileWrapper::ReadWholeFile(const FileSystemLocation& Location, std::vector<Uint8>& Data, bool Silent)
{
    if (!Location)
        return false;

    const auto  FilePath = GetFileName(Location);
    FileWrapper File{Location};
    if (!File)
    {
        if (!Silent)
        {
            LOG_ERROR_MESSAGE("Failed to open file '", FilePath, "'.");
        }
        return false;
    }

    const size_t Size = File->GetSize();
    Data.resize(Size);
    if (Size > 0 && !File->Read(Data.data(), Size))
    {
        if (!Silent)
            LOG_ERROR_MESSAGE("Failed to read file '", FilePath, "'.");
        return false;
    }

    return true;
}

bool FileWrapper::ReadWholeFile(const FileSystemLocation& Location, IDataBlob** ppData, bool Silent)
{
    if (ppData == nullptr)
    {
        DEV_ERROR("Data pointer must not be null");
        return false;
    }

    if (*ppData != nullptr)
    {
        DEV_ERROR("Data pointer must point to a null value");
        return false;
    }

    if (!Location)
        return false;

    const auto  FilePath = GetFileName(Location);
    FileWrapper File{Location};
    if (!File)
    {
        if (!Silent)
        {
            LOG_ERROR_MESSAGE("Failed to open file '", FilePath, "'.");
        }
        return false;
    }

    RefCntAutoPtr<DataBlobImpl> pData = DataBlobImpl::Create();
    if (!File->Read(pData))
    {
        if (!Silent)
        {
            LOG_ERROR_MESSAGE("Failed to read file '", FilePath, "'.");
        }
        return false;
    }

    *ppData = pData.Detach();
    return true;
}

bool FileWrapper::WriteFile(const FileSystemLocation& Location, const void* Data, size_t Size, bool Silent)
{
    if (!Location)
        return false;

    if (Data == nullptr)
    {
        DEV_ERROR("Data pointer must not be null");
        return false;
    }

    const auto  FilePath = GetFileName(Location);
    FileWrapper File{Location, EFileAccessMode::Overwrite};
    if (!File)
    {
        if (!Silent)
        {
            LOG_ERROR_MESSAGE("Failed to open file '", FilePath, "'.");
        }
        return false;
    }

    bool IsWriteSuccessful = File->Write(Data, Size);
#if PLATFORM_WEB
    if (IsWriteSuccessful)
        IsWriteSuccessful = File->Flush();
#endif
    if (!IsWriteSuccessful)
    {
        if (!Silent)
        {
            LOG_ERROR_MESSAGE("Failed to write to file '", FilePath, "'.");
        }
        return false;
    }

    return true;
}

} // namespace Diligent
