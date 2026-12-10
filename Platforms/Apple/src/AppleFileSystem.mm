/*
 *  Copyright 2019-2026 Diligent Graphics LLC
 *  Copyright 2015-2019 Egor Yusov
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

#include "AppleFileSystem.hpp"

#include <cstdlib>
#include <stdexcept>
#include <CoreFoundation/CoreFoundation.h>

#include "CFObjectWrapper.hpp"
#include "Errors.hpp"
#include "DebugUtilities.hpp"

namespace Diligent
{

std::string AppleFileSystem::FindResource(const std::string& FilePath)
{
    std::string dir, name;
    Diligent::BasicFileSystem::GetPathComponents(FilePath, &dir, &name);
    auto        dotPos = name.find(".");
    std::string type   = (dotPos != std::string::npos) ? name.substr(dotPos + 1) : "";
    if (dotPos != std::string::npos)
        name.erase(dotPos);

    // Naming convention established by Core Foundation library:
    // * If a function name contains the word "Create" or "Copy", you own the object.
    // * If a function name contains the word "Get", you do not own the object.
    // If you own an object, it is your responsibility to relinquish ownership
    // (using CFRelease) when you have finished with it.
    // https://developer.apple.com/library/content/documentation/CoreFoundation/Conceptual/CFMemoryMgmt/Concepts/Ownership.html

    // get bundle and CFStrings
    CFBundleRef               mainBundle       = CFBundleGetMainBundle();
    Diligent::CFStringWrapper cf_resource_path = CFStringCreateWithCString(NULL, dir.c_str(), kCFStringEncodingUTF8);
    Diligent::CFStringWrapper cf_filename      = CFStringCreateWithCString(NULL, name.c_str(), kCFStringEncodingUTF8);
    Diligent::CFStringWrapper cf_file_type     = CFStringCreateWithCString(NULL, type.c_str(), kCFStringEncodingUTF8);
    if (mainBundle == nullptr || cf_resource_path == nullptr || cf_filename == nullptr || cf_file_type == nullptr)
        return {};

    Diligent::CFURLWrapper    cf_url_resource  = CFBundleCopyResourceURL(mainBundle, cf_filename, cf_file_type, cf_resource_path);
    std::string               resource_path;
    if (cf_url_resource != NULL)
    {
        Diligent::CFStringWrapper cf_url_string = CFURLCopyFileSystemPath(cf_url_resource, kCFURLPOSIXPathStyle);
        if (cf_url_string == nullptr)
            return {};

        const CFIndex Capacity = CFStringGetMaximumSizeForEncoding(CFStringGetLength(cf_url_string), kCFStringEncodingUTF8) + 1;
        if (Capacity <= 0)
            return {};
        resource_path.resize(static_cast<size_t>(Capacity));
        if (!CFStringGetCString(cf_url_string, resource_path.data(), Capacity, kCFStringEncodingUTF8))
            return {};
        resource_path.resize(std::char_traits<char>::length(resource_path.c_str()));
    }
    return resource_path;
}


AppleFile* AppleFileSystem::OpenFile(const FileOpenAttribs& OpenAttribs)
{
    if (!OpenAttribs.Location)
        return nullptr;

    const Char* Path = OpenAttribs.Location.GetPath();
    // Absolute locations refer directly to the filesystem, never to bundle resources.
    if (IsPathAbsolute(Path))
        return LinuxFileSystem::OpenFile(OpenAttribs);

    const auto resource_path = FindResource(Path);

    AppleFile* pFile = nullptr;
    if (!resource_path.empty())
    {
        try
        {
            pFile = new AppleFile{FileOpenAttribs{FileSystemLocation::FromNativePath(resource_path), OpenAttribs.AccessMode}};
        }
        catch (const std::runtime_error& err)
        {
        }
    }

    if (pFile == nullptr)
    {
        try
        {
            pFile = new AppleFile{OpenAttribs};
        }
        catch (const std::runtime_error& err)
        {
        }
    }
    return pFile;
}


bool AppleFileSystem::FileExists(const FileSystemLocation& Location)
{
    if (LinuxFileSystem::FileExists(Location))
        return true;

    return Location.HasPath() && !IsPathAbsolute(Location.GetPath()) && !FindResource(Location.GetPath()).empty();
}


#if PLATFORM_IOS || PLATFORM_TVOS || PLATFORM_VISIONOS
std::string AppleFileSystem::GetLocalAppDataDirectory(const char* /*AppName*/, bool /*Create*/)
{
    std::string AppDataDir = getenv("HOME");
    AppDataDir += "/Library/Caches";
    return AppDataDir;
}
#endif

} // namespace Diligent
