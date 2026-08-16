# FlowDictate

FlowDictate is a desktop AI dictation application for fast, local, hands-free text entry. It listens for a global hotkey, captures live microphone audio, transcribes speech locally with Whisper, refines and normalizes the resulting text with a local LLM, and injects the final text into the active application window.

This codebase is a generated C++20 + Qt6 + QML project designed around local-first speech recognition, adaptive correction learning, and a lightweight floating UI inspired by Wispr Flow-style transcription tools.

## Project overview

FlowDictate aims to deliver a privacy-preserving dictation experience that:

- runs locally on the user machine
- does not require a cloud transcription service
- uses an always-on-top micro UI for low-friction capture
- supports direct text injection into active apps
- learns from user corrections to improve future prompts and outputs
- works as a companion tool for writing, coding, messaging, and executive dictation

## Build status and known limitations

FlowDictate is currently a generated scaffold and is not yet build-verified in this environment.

The project is blocked by a missing Qt 6 installation or Qt 6 CMake discovery path. A fresh configure attempt currently fails with:

```text
CMake Error at CMakeLists.txt:13 (find_package):
Could not find a package configuration file provided by "Qt6"
```

This means the app has not yet been confirmed to compile successfully on the current machine. The source tree is organized for a Qt 6 + CMake build, but the toolchain must be installed and configured before a successful release build can be claimed.

## What FlowDictate does

At a high level, FlowDictate performs the following pipeline:

1. The user triggers a global hotkey (Right Alt + Comma on Windows by default).
2. The app captures live microphone audio in real time.
3. Whisper transcribes the speech into text.
4. A local llama.cpp model refines or rewrites the result into polished output.
5. The final text is typed into the active application window using platform-native text injection APIs.
6. User edits and corrections are saved in SQLite and used to improve future prompt construction.

## Key features

- Global hotkey recording with cross-platform support scaffolding
- Real-time audio capture and waveform visualization
- Local speech-to-text via whisper.cpp
- Local text generation/refinement via llama.cpp
- QML floating UI with translucent glassmorphism styling
- Adaptive prompt construction based on domain, history, and user preferences
- User learning profile persisted in SQLite
- Correction detection from model output versus final user edits
- Privacy-focused local processing model
- Cross-platform platform integrations for Windows, macOS, and Linux

## Architecture

The project is organized around a main application orchestrator and a set of focused service components.

Core architecture:

- `App` is the root Qt singleton that coordinates the dictation workflow.
- `AudioEngine` captures microphone audio using miniaudio.
- `WhisperEngine` loads and runs whisper.cpp transcription.
- `LlamaEngine` loads and runs local llama.cpp inference for text refinement.
- `HotkeyManager` registers the configured global hotkey.
- `TextTyper` injects the final text into the active application.
- `UserProfileManager` stores user learning data and vocabulary in SQLite.
- `EditDetector` compares model output against user edits to extract learning signals.
- `AdaptivePromptBuilder` dynamically builds contextual prompts for the local LLM.

UI architecture:

- `ui_qml/main.qml` hosts the root transparent floating window.
- `ui_qml/FlowBar.qml` is the main floating pill UI.
- `ui_qml/WaveformWidget.qml` renders the audio waveform.
- `ui_qml/GlowAnimator.qml` provides the animated activation glow.

## Technology stack

- C++20
- Qt 6 (Core, Gui, Widgets, Quick, Qml, QuickControls2)
- QML
- CMake
- vcpkg
- SQLite3
- whisper.cpp
- llama.cpp
- miniaudio
- nlohmann/json
- spdlog
- Git submodules

## Project structure

```text
.
├── CMakeLists.txt
├── README.md
├── .gitignore
├── .gitmodules
├── vcpkg.json
├── main.cpp
├── assets/
├── data/
├── models/
├── src/
│   ├── adaptive/
│   ├── core/
│   ├── platform/
│   ├── ui/
│   ├── utils/
│   ├── app.h
│   └── app.cpp
├── third_party/
├── ui_qml/
│   ├── main.qml
│   ├── FlowBar.qml
│   ├── WaveformWidget.qml
│   └── GlowAnimator.qml
├── build/
└── .vscode/
```

Notes:

- `build/` is generated local output and must not be committed.
- `models/` is intended for local model files and should remain untracked unless explicitly added.
- `third_party/` is reserved for whisper.cpp and llama.cpp submodules or vendored sources.
- `data/` stores runtime artifacts such as SQLite files and config state.

## Build prerequisites

Before building, install the following:

- CMake 3.22 or newer
- A modern C++ compiler (MSVC, Clang, or GCC)
- Qt 6 development libraries
- Git with submodule support
- vcpkg (recommended dependency manager)

Minimum target platform requirements:

- Windows 10/11 with Visual Studio 2022 or MinGW toolchains
- macOS with Xcode command-line tools and Qt 6 installed
- Linux with Qt 6 development packages and X11 build dependencies

## Windows/macOS/Linux support status

Status overview:

- Windows: Primary target. Hotkey and text injection are implemented for Win32 APIs.
- macOS: Platform scaffolding is included for Carbon/Cocoa and hotkey integration, but verification is pending.
- Linux: Platform scaffolding is included for X11/XTest and global hotkey handling, but verification is pending.

Current status: the repository is a generated scaffold with platform-specific implementation patterns in place. Full runtime validation requires a working Qt 6 toolchain and the appropriate native dependencies on each target OS.

## Dependency setup

The project declares dependencies in `vcpkg.json`.

Use vcpkg with a manifest install, for example:

```bash
vcpkg install
```

When configuring CMake, point it at your Qt 6 installation and the vcpkg toolchain, for example:

```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
```

If Qt is not found automatically, set:

```bash
CMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/msvc_64
```

or set `Qt6_DIR` appropriately.

## Model setup

FlowDictate expects local AI models to be downloaded and stored in the `models/` directory.

Typical setup:

- `models/ggml-small.bin` or equivalent Whisper model
- `models/qwen2.5-1.5b-q4_k_m.gguf` or another local GGUF model for refinement

These files are intentionally local and should not be committed to git. They are large binary assets and must be managed separately from source control.

## Build instructions

From the repository root:

```bash
cmake -S . -B build
cmake --build build
```

With an explicit vcpkg toolchain:

```bash
cmake -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
```

## Run instructions

After a successful build:

```bash
./build/FlowDictate
```

On Windows:

```powershell
.\build\FlowDictate.exe
```

The app should start as a low-profile, floating transcription helper. The UI is designed to sit near the bottom center of the primary display and stay on top of other windows.

## Configuration

The project includes runtime configuration hooks for:

- model file paths
- profile database path
- hotkey configuration
- UI state and app behavior
- user profile learning data

The repository currently includes a `data/` directory and `flowdictate.json`-style runtime conventions, but runtime configuration files should not be committed if they include local machine paths or secrets.

## Keyboard shortcuts

Planned and implemented shortcuts include:

- Right Alt + Comma: start/stop dictation capture
- Escape: cancel active recording
- Tray visibility toggles and minimal UI controls are designed for app-level management

Platform behavior may vary slightly depending on OS and input focus rules.

## Adaptive-learning architecture

FlowDictate is not only a transcription app; it is also designed as a learning interface.

The adaptive pipeline includes:

- `UserProfileManager`: stores vocabulary, corrections, and style patterns
- `EditDetector`: compares raw model output with final user-authored text
- `AdaptivePromptBuilder`: composes context-aware prompts using user profile and correction history

This lets the local LLM become more personalized over time by incorporating:

- domain-specific phrasing
- recurring transcription mistakes
- user wording preferences
- correction patterns across sessions

## Privacy/local-processing model

FlowDictate is designed around a local-first privacy model:

- audio capture stays on-device
- transcription runs via local whisper.cpp inference
- text refinement runs via local llama.cpp inference
- user data and learning history are stored in a local SQLite database
- no cloud transcription service is required for the core workflow

This approach reduces external data exposure and supports offline usage.

## Known limitations

This repository is a generated foundation and not yet a polished production release. Known limitations include:

- Qt 6 must be installed and found by CMake
- large local model files are required for actual transcription and refinement
- submodules for whisper.cpp and llama.cpp need to be present
- OS-specific platform integration must be verified on each target system
- hotkey behavior depends on permission and system-level accessibility settings
- QML UI and tray behaviors may require additional polishing for final release quality
- runtime model paths and user data are local machine-specific

## Development guide

For contributors:

1. Keep the app architecture layered: app orchestration, core engines, adaptive learning, UI.
2. Preserve the separation between platform-specific code and cross-platform application logic.
3. Prefer local-first data handling and avoid cloud dependencies unless explicitly added.
4. Keep model paths and runtime outputs outside version control.
5. Validate changes with a clean CMake configure before release.
6. Update the README when adding new features, configuration flags, or platform support.

Suggested workflow:

```bash
git submodule update --init --recursive
cmake -S . -B build
cmake --build build
```

## Testing

This repository is currently in a generated scaffold state. There is no full test suite in place yet.

Recommended checks before release:

- CMake configure passes on target OS
- Qt 6 is discovered correctly
- model files load successfully
- hotkey registration works on the target platform
- audio capture begins and stops cleanly
- transcription and refinement pipeline runs end-to-end
- SQLite writes and reads succeed
- tray and QML UI remain responsive

## Roadmap

Planned next steps:

- complete platform-specific verification for Windows/macOS/Linux
- finalize model and path configuration defaults
- add robust configuration file handling
- improve tray integration and QML runtime behavior
- add automated tests around adaptive learning and transcription pipeline
- package and distribute official release builds for each platform
- formalize project licensing and release management

## License

This repository does not yet include an explicit source license file. Before a public release or first production commit, select and add a license such as MIT or Apache 2.0 and ensure it matches the intended distribution model.

## Release readiness notes

This repository is prepared as a code review-ready workspace, not as a public GitHub release. The project is intentionally kept source-first, with generated binaries, model weights, build artifacts, and local runtime files excluded from version control.

## Dependency and repository hygiene

The following should remain excluded from the repository:

- build directories
- compiler outputs
- generated binaries
- downloaded model weights and GGUF files
- local SQLite databases
- logs and caches
- personal machine paths
- secrets, keys, tokens, and environment files

The repository is intended to keep human-authored source code and project configuration only.
