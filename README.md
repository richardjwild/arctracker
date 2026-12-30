# How Arctracker is constructed
Arctracker comprises three distinct parts:
1. The engine. This implements module playback, maintains the module state, and handles I/O such as audio output and filesystem access. It is implemented in C and its code resides in `arctracker-engine`. The build system is managed by Meson and it builds a static library called `libarctracker`.
1. The UI. This is implemented in Typescript and uses [React](https://react.dev/) as the view tech. Its code resides in `arctracker-ui`. It is built into a desktop application by [Tauri](https://v2.tauri.app/). Tauri is similar to Electron; the main difference is that Tauri uses the system's built-in webview and a Rust backend, while Electron bundles Chromium and Node.js with every app.
1. The interface layer that bridges the gap between the engine and the UI. It is implemented in Rust. It is used by Tauri to provide an API for the UI and it calls the engine library by means of FFI. Its code resides in `arctracker-ui/src-tauri`. 

# How to build Arctracker for development
## Prerequisites
1. C development tools
    1. macOS: XCode command line development tools (or full XCode)
    1. Windows: MSVC
    1. Linux: GCC
1. Meson
1. CMake
1. Rust
1. Node
2. pnpm
1. (Linux only) `libasound2-dev`
## Instructions
First, generate the icons (you only need to do this once):
```shell
cd arctracker-ui
pnpm run tauri icon src-tauri/icons/arctracker-icon-square.png  # for macOS
pnpm run tauri icon src-tauri/icons/arctracker-icon-rounded.png # for Windows and Linux
```
Now run the 'web server' (quote marks because Arctracker is not really a web app):
```shell
cd arctracker-ui
npm install # you only need to do this the first time
npm run dev
```
Then, in another shell:
```shell
cd arctracker-ui/src-tauri
cargo clean # you only need to do this the first time
cargo run
```
Alternatively, you can run Arctracker with a single command:
```shell
cd arctracker-ui
npm run tauri dev
```
For development purposes you may find it more convenient to run `npm run dev` and `cargo run` separately as above to take advantage of hot reloading.

When some of the dependencies have been updated, it is necessary to do some permutation of `npm update`/`npm install`/`cargo clean`/`cargo update` to get moving again.

# How to do a release build

## macOS
To build the app bundle:
```shell
npm run tauri build -- --bundles app                                         # for macOS
sudo cp src-tauri/target/release/bundle/macos/Arctracker.app /Applications/. # for macOS (alternatively put it in ~/Applications)
```

## Windows
To build the installers:
```shell
npm run tauri build
```
* The .msi installer will be placed in: `arctracker\arctracker-ui\src-tauri\target\release\bundle\msi`
* The .exe installer will be placed in : `arctracker\arctracker-ui\src-tauri\target\release\bundle\nsis`

To build an MSIX installer (choose from these build options):
```shell
cd packaging\msix
.\build-msix.ps1                     # Build and package
.\build-msix.ps1 -Sign               # Build, package, sign
.\build-msix.ps1 -Install            # Build, package, sign, install
.\build-msix.ps1 -SkipBuild -Install # Package, sign, install without building
```

## Linux
```shell
npm run tauri build
```
* The .deb installer will be placed in: `arctracker/arctracker-ui/src-tauri/target/release/bundle/deb`
* The .rpm installer will be placed in: `arctracker/arctracker-ui/src-tauri/target/release/bundle/rpm`
* The pacman installer will be placed in: `arctracker/arctracker-ui/src-tauri/target/release/bundle/pacman`
* The appimage will be placed in: `arctracker/arctracker-ui/src-tauri/target/release/bundle/appimage`