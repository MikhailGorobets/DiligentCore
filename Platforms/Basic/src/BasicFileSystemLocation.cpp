/*
 *  Copyright 2026 Diligent Graphics LLC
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

#include "BasicFileSystemLocation.hpp"
#include "BasicFileSystem.hpp"

#include <utility>

namespace Diligent
{

BasicFileSystemLocation::BasicFileSystemLocation(const Char* Path) :
    BasicFileSystemLocation{String{Path ? Path : ""}}
{}

BasicFileSystemLocation::BasicFileSystemLocation(String Path) :
    m_Path{std::move(Path)}
{
    BasicFileSystem::CorrectSlashes(m_Path);
}

std::string_view BasicFileSystemLocation::GetName() const noexcept
{
#if PLATFORM_WIN32 || PLATFORM_UNIVERSAL_WINDOWS
    constexpr const Char* Separators = "/\\";
#else
    constexpr const Char* Separators = "/";
#endif
    const std::string_view Path{m_Path};
    const size_t           End = Path.find_last_not_of(Separators);
    if (End == std::string_view::npos)
        return {};
    const size_t Separator = Path.find_last_of(Separators, End);
    const size_t Start     = Separator == std::string_view::npos ? 0 : Separator + 1;
    return Path.substr(Start, End - Start + 1);
}

} // namespace Diligent
