# Bedrock Offhand Keybind V2 (Windows)

A small Windows DLL that provides a configurable keyboard shortcut for a
Shift + Left Click input sequence, plus a compact settings window.

## Defaults

- `F`: send one Shift + Left Click sequence per key press (no repeat while held)
- `K`: show/hide the settings window
- Rebind the action key from the settings window
- Enable/disable toggle
- Adjustable Shift-to-click delay: 0–250 ms (default 30 ms)
- Delay setting is saved alongside the action key and enabled state
- Settings saved to `%APPDATA%\BedrockOffhandKeybind\settings.ini`

## Build with GitHub Actions

1. Create a GitHub repository and upload/push all files in this project.
2. Open the repository's **Actions** tab.
3. Run **Build Windows DLL** with **Run workflow**, or push a commit.
4. Open the completed workflow run and download the artifact named
   `BedrockOffhandKeybind-V2-Windows-x64-Release`.

The workflow uses `windows-latest`, CMake, MSVC x64, and Release configuration.

## Important limitations

- This is an input automation DLL, not a Minecraft engine mod or a true native
  offhand-keybind implementation.
- The click is sent at the current mouse cursor position. It only performs the
  Shift + Left Click action supported by the current Minecraft UI context.
- The delay setting controls the pause after Shift is pressed and before the
  left click is sent. It is a timing adjustment to test, not a guaranteed fix.
- It does not automatically identify inventory slots or move items by itself.
- Some games or input paths may ignore synthetic `SendInput` events.
- The source has not been tested against Bedrock 1.26.65. Build success does
  not guarantee in-game compatibility.
- Only load DLLs you have built or otherwise trust. DLL injection can crash
  the game; test in a backup/safe world first.

## Build locally

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```
