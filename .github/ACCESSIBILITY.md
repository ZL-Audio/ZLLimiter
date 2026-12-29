# ZL Limiter Accessibility

ZL Limiter provides keyboard navigation and screen reader support built on [JUCE's accessibility API](https://github.com/juce-framework/JUCE/blob/master/docs/Accessibility.md).

## Supported Environments

Nightly builds for macOS and Windows include accessibility support. Tagged releases have it disabled. For custom builds, see [Build from Source in the README](../README.md#build-from-source).

- **macOS:** VoiceOver and keyboard navigation
- **Windows:** UI Automation screen readers (such as NVDA and Narrator) and keyboard navigation
- **Linux:** Keyboard navigation and screen reader support are unavailable.

## What Is Supported

### Accessible Controls and Tab Order

Controls are organized into three named groups in keyboard traversal order:

1. **Main Controls**
   - **Input Gain** (slider, dB)
   - **Input/Output Link** (choice: `Input`, `Linked`)
   - **Main Lookahead** (slider, ms)
   - **Main Recovery** (slider, ms)
   - **Support Attack** (slider, ms)
   - **Support Release** (slider, ms)
   - **Stereo Delta** (slider, dB — available on stereo channels only)
2. **Output and Monitoring**
   - **Output Ceiling** (slider, dB)
   - **Oversampling** (choice: `Off`, `2x`, `4x`, `8x`, `16x`, `32x`)
   - **Dither Mode** (choice: `Off`, `Flat`, `Shaped`)
   - **Dither Bit Depth** (choice: `16-bit`, `24-bit`)
   - **True Peak Limiting** (toggle)
   - **Delta Audition** (toggle)
   - **Plugin Bypass** (toggle)
3. **Meters** (read on demand so live audio updates do not interrupt speech)
   - **Maximum True Peak** (dBTP)
   - **Stereo Correlation** (current and average — available on stereo channels only)
   - **Momentary Loudness** (current and maximum, LUFS)
   - **Short-Term Loudness** (current and maximum, LUFS)
   - **Loudness Range** (LU, including provisional status when applicable)
   - **Integrated Loudness** (LUFS)

A visual focus banner at the top of the plugin displays the active group, focused control, current value, and validation or status messages.

### Keyboard Controls

Outside text entry, the controls leave `Space` and most `Cmd`, `Ctrl`, and `Alt` shortcuts to the host. A focused toggle can respond to `Enter` or `Return` even with a modifier held. During text entry, the editor handles spaces and standard editing shortcuts. Which keys reach the plugin depends on your DAW's keyboard routing.

#### Navigation
- **`Tab` / `Shift+Tab`:** Enter the accessible control list from the plugin window and move between controls.

#### Sliders
- **`Up` / `Right` and `Down` / `Left`:** Increase or decrease by one step (1% of the normalized range, or the parameter's discrete step if larger).
- **`Shift + Arrow`:** Fine adjustment (one-tenth of a normal step).
- **`Page Up` / `Page Down`:** Coarse adjustment (10% of the normalized range).
- **`Home` / `End`:** Jump to minimum or maximum value.
- **`Enter` / `Return`** (or screen reader press action): Open exact text entry. Accepts numbers with optional unit suffixes (`dB` for decibel controls; `ms`, `s`, `sec`, or `secs` for time controls).
  - **`Enter` / `Return`** commits the edit and **`Esc`** cancels it. Both return focus to the slider.
  - **`Tab` / `Shift+Tab`** commits the edit and moves to the next or previous control. Moving focus away also commits the edit.
  - Numbers outside the slider's range are clamped to the nearest limit. For example, entering `99 dB` for **Input Gain** sets it to `24 dB`.
  - Malformed numbers and unsupported units leave the parameter unchanged. The plugin displays an error in the overlay and requests a high-priority screen reader announcement.
- **`Backspace` / `Delete`:** Reset to the parameter's default value.

#### Choice Controls (Combo Boxes)
- **`Up` / `Left` and `Down` / `Right`:** Select the previous or next choice.
- **`Home` / `End`:** Select the first or last choice.
- **`Enter` / `Return`** (or screen reader press action): Cycle through choices in place without opening a popup menu.

#### Toggles
- **`Enter` / `Return`** (or screen reader press/toggle action): Toggle the control on or off.

#### Meters
- **`Enter` / `Return`** (or screen reader press action): Announce the focused meter's current reading.
- **`Shift + Enter` / `Shift + Return`** announces all accessible meters in tab order from a single snapshot, even if their readouts are hidden in the analyzer.
- **`Backspace` / `Delete`** resets the focused meter and announces confirmation. **Maximum True Peak** and **Stereo Correlation** reset independently. Resetting any loudness meter clears all four loudness measurements.

### Visual Customization

The main interface also includes resizable window bounds, scalable or static font sizing, light and dark colour palettes with customizable colours, configurable refresh rates, and multilingual tooltips.

## Known Limitations

- The **Meters** group covers the readings listed above. The separate peak gain reduction and output peak values above the level meters are unavailable to screen readers.
- The **Preset Browser**, **UI Settings** panel, **Analyzer** display settings, and real-time waveform and gain-reduction graphs are outside the accessible controls. You can use your DAW's preset manager to save and recall plugin settings.
- **Host keyboard focus differences:** Keyboard focus routing into plugin editors depends on the host DAW and plugin format (VST3 / AU / LV2). Some hosts require focusing the plugin window before `Tab` enters the control list. On Windows, screen reader announcements are only emitted while the plugin editor holds keyboard focus.
- **English-only spoken labels:** Accessible control names, help text, and spoken announcements are currently in English only, regardless of the visual tooltip language.

## Architecture and Contributor Notes

The `ZL_ACCESSIBILITY` option defaults to `OFF` and is always disabled on Linux. When enabled, it turns on `EDITOR_WANTS_KEYBOARD_FOCUS` and includes the components in `source/accessibility/`.

- `PluginEditor` mounts `AccessibleLayer` (rendered transparent via `NoPaintLookAndFeel`) and `AccessibleOverlayHost` alongside `MainPanel`, with `MainPanel` and the resize corner marked `setAccessible(false)` so controls are exposed once.
- `AccessibleLayer` groups `AccessibleSlider`, `AccessibleComboBox`, `AccessibleToggleButton`, and `AccessibleMeterGroup` inside `AccessibleGroup` containers, synchronizing parameter values and mono/stereo layout changes on the message thread.
- When adding, renaming, or removing audio parameters or meters, update `AccessibleLayer` and, where applicable, `AccessibleMeterGroup`. Verify the tab order and screen reader announcements against the visual UI.

## Further Reading

- [JUCE Accessibility documentation](https://github.com/juce-framework/JUCE/blob/master/docs/Accessibility.md)
- [Apple NSAccessibility protocol](https://developer.apple.com/documentation/appkit/nsaccessibility?language=objc)
- [Microsoft UI Automation for Win32 applications](https://learn.microsoft.com/en-us/windows/win32/winauto/entry-uiauto-win32)
