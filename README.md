# Q

![Q with its chrome logo, particle field and painted library poster](docs/preview.jpg)

Q is a standalone Dear ImGui loader interface for Windows. Move the pointer across the particle field, then switch pages to see the old screen break into shards. Choosing a different library entry paints a new poster into the same space.

## Try it

- Switch between the sign-in and license key forms. Enter sample text and choose **Continue**.
- Select one of the six library entries and open its details. Try the tabs, dropdowns and switches.
- Use **Back to Library** to return. **Insert** hides or restores the window and **Alt+F4** closes it.

The controls use local sample data. Sign-in, status messages and progress are visual simulations. The application runs offline and leaves other processes untouched.

## Build on Windows

Install **Visual Studio 2026** with **Desktop development with C++**, the x64 MSVC toolchain and a Windows SDK. Open [Q.sln](Q.sln), select **Release | x64** and press **Ctrl+F5**.

The build embeds the [fonts](framework/data/fonts), artwork and shaders in `bin/Release/Q.exe`. Keep the [data folder](framework/data) with the source when moving the project.

To build and test in PowerShell, run `.\build.ps1 -Test` from the repository root. The test runs 600 frames with simulated pointer and keyboard input.

## Inside the project

- [Page flow](framework/gui.cpp) coordinates sign-in, library and detail screens.
- [Metal](framework/widgets/metal.cpp), [particles](framework/widgets/dust.cpp) and [posters](framework/widgets/poster.cpp) draw the animated artwork.
- [Shatter](framework/widgets/shatter.cpp) and the [HLSL shaders](framework/data/shaders) handle transitions.
- [Playback scripts](framework/tests) include a [full tour](framework/tests/tour.play).

The [Visual Studio project](framework/Q.vcxproj) uses [Project.props](framework/settings/Project.props) for build paths. The [Win32 host](framework/main.cpp), [DirectX 11 renderer](framework/helpers/gpu.cpp), [headers](framework/headers) and [settings](framework/settings) are separate from the bundled [Dear ImGui sources](thirdparty/imgui).

## Credits

Code Engine recreated the interface from [Lyapos Designer’s Q showcase](https://www.youtube.com/watch?v=B0rgAw1ayws). This independent project uses different poster artwork from the reference.

[Dear ImGui](thirdparty/imgui/LICENSE.txt) uses the MIT license. [Inter](framework/data/fonts/Inter-OFL.txt) and [Nunito](framework/data/fonts/Nunito-OFL.txt) use the SIL Open Font License. Some posters incorporate game artwork. Their respective owners retain the rights to the design, game imagery and trademarks. This repository grants no redistribution rights for third-party artwork.
