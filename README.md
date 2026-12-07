# cp2077-macos-input-fix

Fix Cyberpunk 2077's slide camera lock / snap-back on macOS (without needing Windows DLL mods like CET or TweakXL) and diagnose macOS Game Mode synchronous `CGEventTap` input stalls.

## What this solves

### 1. Slide camera lock & snap-back (`tweakdb.bin` patch)
In vanilla Cyberpunk 2077, `playerStateMachineLocomotion.slide.onEnterCameraParamsName` switches to `fppCameraParamSets.Slide`, which sets:
- `headingLocked = True` (locks body heading during the slide, causing camera rotation stalls and yaw snap-back when exiting the slide)
- `pitchMin = -15.0` (restricts looking down vs `-80.0` in `Default`)

`cp2077-slide-fix` dynamically locates these keys inside `r6/cache/tweakdb.bin` by CRC32 `TweakDBID` hash (no hardcoded byte offsets, so it survives game updates), keeps an automatic `.orig` backup, and patches only the 4-byte value indices cleanly in place.

### 2. macOS Game Mode + synchronous `CGEventTap` input buffering
When Apple Game Mode throttles background apps, any process holding an **active synchronous** `CGEventTap` (`options == 0`) on keyboard events (`KeyDown`/`KeyUp`/`FlagsChanged`) can stall WindowServer's input queue up to the 500 ms timeout:
- **Siri / `SiriNCService`** (`mask=0x1c00`, observed hitting **501–502 ms** live under Game Mode)
- **MonitorControl** (`mask=0x4400`, observed at **~42 ms** synchronous latency on `KeyDown`)
- Other window managers / hotkey tools (Magnet, Rectangle, BetterTouchTool, etc.)

`cp2077-slide-fix check-taps` queries `CGGetEventTapList` directly so you can verify zero blocking taps are active.

## Install

```bash
git clone https://github.com/tobiasbarthold/cp2077-macos-input-fix.git
cd cp2077-macos-input-fix
./install.sh
```

If `/Applications/MonitorControl.app` is installed, `./install.sh` also compiles and installs **`gamemode-pause-monitorcontrol`** as a LaunchAgent (`com.tobiasbarthold.gamemode-pause-monitorcontrol`):
- Zero-polling native C daemon using Darwin's `com.apple.system.game_mode_status_changed` notification.
- Automatically quits `MonitorControl` the instant Apple Game Mode activates (eliminating its synchronous `KeyDown` `CGEventTap`).
- Automatically relaunches `MonitorControl` in the background (`open -g`) 2 seconds after Game Mode deactivates (only if the daemon stopped it).
- Logs to `~/Library/Logs/gamemode-pause-monitorcontrol.log`.

## Usage

```bash
# Check current tweakdb.bin slide camera state
cp2077-slide-fix status

# Apply Variant 1 (recommended): keep Slide camera feel, unlock headingLocked = False
cp2077-slide-fix v1

# Apply Variant 2: use full Default camera during slide/slideFall/slideAfterFall
# (also removes the -15° pitchMin downward look limit)
cp2077-slide-fix v2

# Restore vanilla tweakdb.bin values
cp2077-slide-fix restore

# Check for blocking macOS CGEventTaps (MonitorControl, Siri, Magnet, etc.)
cp2077-slide-fix check-taps
```

You can also pass a custom path with `--file /path/to/tweakdb.bin`. Restart Cyberpunk 2077 after changing modes.

## Disabling the macOS Siri synchronous EventTap (optional)

If `cp2077-slide-fix check-taps` flags `Siri` / `SiriNCService`:

```bash
defaults write com.apple.assistant.support "Assistant Enabled" -bool false
/usr/libexec/PlistBuddy -c "Set :AppleSymbolicHotKeys:175:enabled false" ~/Library/Preferences/com.apple.symbolichotkeys.plist
/System/Library/PrivateFrameworks/SystemAdministration.framework/Resources/activateSettings -u
killall Siri SiriNCService 2>/dev/null || true
```

To re-enable Siri later:

```bash
defaults write com.apple.assistant.support "Assistant Enabled" -bool true
/usr/libexec/PlistBuddy -c "Set :AppleSymbolicHotKeys:175:enabled true" ~/Library/Preferences/com.apple.symbolichotkeys.plist
/System/Library/PrivateFrameworks/SystemAdministration.framework/Resources/activateSettings -u
```

## Notes
- Only patches `r6/cache/tweakdb.bin` (keeps `tweakdb.bin.orig` right next to it). Save files and game binaries are untouched.
- If a Steam update or "Verify integrity of game files" replaces `tweakdb.bin`, simply run `cp2077-slide-fix v1` (or `v2`) again — it detects the updated file and refreshes the backup automatically.
- No game assets or copyrighted files are included in this repository.
