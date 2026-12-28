# GameCompReady UI Style Guide

Use the native main window as the visual reference for interface changes. Update this guide and apply shared changes consistently across the affected views.

## Colors

| Use | Color |
|---|---|
| Window background | `#111316` |
| Cards and panels | `#1E2126` |
| Game Custom Resolution and Game Custom Audio background | `#232220` |
| Game Custom Resolution and Game Custom Audio border | `#A35819` |
| Input fields | `#111316` |
| Buttons | `#272C34` |
| Standard and card borders | `#353A42` / `#414852` |
| Primary accent, headings and hover | `#FF9F45` |
| Section headings | `#FFBE7D` |
| Selected border | `#BB6722` |
| Primary text | `#EBEDF0` |
| Secondary text | `#A5AFB9` |
| Delete actions and errors | `#F06464` |

Use text or a symbol alongside color to convey state. Check contrast in normal, selected and disabled states.

## Typography and layout

- Use Segoe UI. At 96 DPI, use 14 logical pixels for body text, 14 semibold for section headings, 16 bold for main headings, 21 bold for values and 28 bold for the product title.
- Use title case for English headings and standard German capitalization for German headings. Keep product names as written by their publishers.
- Use orange for prominent headings and a lighter orange for group headings. Keep supporting text readable.
- In the GameCompReady product title, use the primary orange accent for G, C and R and the primary text color for the remaining letters.
- Group related content in dark cards with thin borders and rounded corners. Match the spacing and alignment of the main window.
- Maintain English and German labels, messages, tooltips and dialogs. Update text on language changes and check for clipping.

## Buttons and symbols

- Use consistent rounded corners for cards, inputs, dropdowns, application rows and buttons. The GDI reference uses `RoundRect` with an ellipse diameter of 6–8 logical pixels, scaled for the monitor DPI. Scale down the rounding for smaller controls.
- Standard buttons use `#272C34` with a `#414852` border and light text. On hover, use an orange border and, where appropriate, an orange icon. The pressed fill is `#3C424B`. Keep keyboard focus visible and retain readable contrast when disabled.
- Use orange for primary actions and red for destructive ones. Give the same action the same symbol across views.
- Draw action symbols as scalable project artwork. Match stroke weight, rounding, size and optical centering. Check normal, hover, focus and disabled states at 96 DPI and above.
- Use category symbols at 16 logical pixels. A window represents game platforms and FACEIT, a gamepad represents games, four tiles represent desktop tools and a speech bubble represents voice chat. Use light strokes with an orange accent. Dim both colors for disabled rows.
- Use the play triangle and four corners for RUN and the application icon. Draw action icons, chevrons and checkmarks as project artwork. Show numbered displays in their detected arrangement and mark the selected left or right starting side with a vertical strip inside the window symbol.

- Place the 18-logical-pixel app scan icon beside the localized label. Use a light window outline and an orange circular arrow. Keep the two colors visible on hover and dim both when scanning is unavailable.
- Give each flag in the language switch a thin, muted light-gray border so its dark areas stay distinct from the button background.

## Controls and interaction

- Use dark input and dropdown backgrounds, subtle borders and orange highlights for hover or focus. Keep selection and keyboard focus visually distinct.
- Use dark checkboxes with an orange checkmark. Visibly dim unavailable controls.
- When Windows requests a keyboard focus cue, use a short solid line beneath the focused control. Keep the line readable on dark and orange buttons. Selection retains its existing checkmark or highlight.
- Give icon buttons localized tooltips, visible hover and keyboard focus, and comfortable click targets. Use readable text for dependencies and status. Localize accessible names and tooltips.
- Highlight the save icon while a profile has unsaved changes and use the save prompt when leaving a modified profile.
- Redraw only the affected area without unnecessary background erasure. Reuse controls and preserve their geometry when changing language or profile. Paint the main background together with its cards and borders. When scrolling a dialog, apply position changes together before repainting.
- Write specific instructions and error messages. Clearly label destructive actions and preserve existing animations and profiles.

## App lists and Original Settings

- Use the same heading style for Original Settings and Apps. Inside Original Settings, stack Main Display, Game Custom Resolution, Game Custom Colors and Game Custom Audio in that order. Show the Windows main display’s graphics adapter below its original resolution in a smaller bold font. Align the name with the original mode value and scale it horizontally to match the value’s text width.
- Show only the game selected under Games in Game Custom Resolution and Game Custom Colors. With no selection, use a short localized message in each card. For the selected game, show the localized AMD Adrenalin or NVIDIA graphics driver requirement in Game Custom Colors and expose the controls available for the active display. Use the same gamepad icon and text alignment in both rows. Synchronize sliders with numeric input and show unsupported settings with disabled controls and localized support labels.

- Use separate Games and Platforms groups. Allow one checked game at a time and show each required platform as checked and unavailable for manual deselection. Sort entries alphabetically within each group. Add 10 logical pixels of separation before each group after the first and before Not Installed. Leave 7 logical pixels between a heading and its first app row. Use orange semibold group headings and regular-weight app names, including for unavailable apps. A disabled checkbox must leave the app name readable.
- Space the checkbox, category icon and app name consistently. Wrap long names as needed and measure row heights so text and borders fit. Avoid overlapping or clipping adjacent rows. Keep hover, selection and focus distinct.
- Display game resolutions with a gamepad icon and the format `Game | Width × Height`. Hide the refresh rate in this list. When Windows rejects the mode on the main display, append `(not supported)` or `(nicht unterstützt)` and disable its checkbox. Clearly label missing resolutions and modes that cannot be checked.
- Size the Game Custom Resolution card to its hint and the selected game row, with a small inset below the row.
- Give Original Settings and the launch log independent scroll areas. Scroll the four inner cards together inside Original Settings. Show a scrollbar inside a panel only when its content overflows. Keep the panel widths fixed and route the mouse wheel to the scroll area under the pointer. Leave the window margin and gaps clear.
- Put missing apps in their own collapsible section inside the Apps scroll area. Scroll the app list inside its card, keep the heading and count visible and avoid moving the profile, display and launch-log areas when the list is expanded.
- Use a fixed 898-logical-pixel client width with a 410-pixel apps column and a 428-pixel right column. Wrap longer lines and keep the width stable when changing language or expanding the app list. Fit the window to the monitor and allow resizing vertically. Keep the profile and status areas fixed. During launch, show a labeled muted-red cancel button with a stop icon and a brighter hover state in the footer in place of RUN and the display and audio restore action. Align the right edges of the display and log cards with the profile card, even when a panel has overflow. In narrow windows, stack the Apps and Original Settings areas and handle any overflow inside each area. Allow resolution rows to wrap. The main window has no outer scrollbar.

### Game Custom Audio

- Match the warm background and orange border of Game Custom Resolution. Carry the card background through its labels and radio rows. Use the same padding and heading style as Main Display. Directly below **Game Custom Audio**, show the original Windows multimedia output in 16-logical-pixel bold type. Wrap long device names to the card width. Measure the device name, status and instruction so each has room at the active DPI and in both languages.
- Show the saved multimedia output while a restore snapshot exists. Before a snapshot exists, show the current Windows multimedia default. Use a short localized status under the bold value to identify the saved or current state, prompt the user to reconnect a saved device, or explain when the original output cannot be read.
- Below the status, use a localized **Choose audio output for gaming:** row with the same right/down chevron and keyboard focus cue as the game color editor. Start collapsed. The row contains the prompt and the chevron. When expanded, start the radio group with **Keep Windows Default** and use an orange dot for the selected output. If the chosen device is unavailable, keep its entry selected and disabled in the expanded group.

## Dropdowns and dialogs

- Main window and Settings dropdowns share the same dark style, corner rounding, right-aligned chevron, height, padding, hover and focus treatment. Check readability in both languages and at different DPI settings.
- Use matching 560-logical-pixel dialogs for Settings and Info, with dark cards, 12-pixel padding and gaps, and orange semibold headings. In Settings, group monitor and starting position together, and place language beside launcher behavior. Keep Diagnostics, Profiles and optional Updates in separate cards with Save and Cancel in the footer.
- Settings, Info and the unsaved profile confirmation are modal. Center them over the main window on its display, fit them to the work area, and fall back to the main display if the original display is unavailable. Use the launcher icon in the title bar and taskbar.
- In the unsaved profile confirmation, use an orange heading, an orange Save button, a muted red Discard action and a neutral Cancel button. Give Cancel initial keyboard focus.
- Keep the selected scale on small work areas. Use a scrollbar to make all content reachable and scroll the focused control into view when navigating by keyboard.
- In Info, place the publisher and a keyboard-accessible link to the official repository below the title. Then show games and apps, game resolution, game colors, game audio, recommended tools and game updates, in that order. Put Games and Apps in matching cards. Place the scan notice beneath the list inside the Apps card in secondary text. Group the three settings in one card with a thin divider between entries and keep each description brief. Sort entries within each group. Give Dual Monitor Tools and Intelligent Standby List Cleaner separate full-width cards stacked vertically under Recommended Tools. Use a matching full-width card for Game Updates. Name the tool's purpose, a concrete use and any setup it requires.
- In Diagnostics, explain the local export and show the URL opened by **Report a bug**. Keep the address readable and copyable on small displays.

## Verification

- Check the main window, Settings, Info and changed dialogs in both languages. Compare headings, chevrons, icons, borders, spacing, hover and focus.
- Check empty and full lists, long names, missing resolutions, unsupported modes and disabled controls at several DPI settings and window sizes. Scale geometry and typography from the 96-DPI reference per monitor.
- In Game Custom Audio, check that selecting a gaming output leaves the bold original value intact. Compare the current default, a saved original and an unavailable output in both languages. Check that collapsing the options retains the profile selection and removes the hidden options from keyboard navigation. In a short window, expand the group and scroll to the last option.
- Switch between two available games and clear the game selection. Check that the right-hand resolution and color cards follow the selection and that the required platform stays checked while its game is active.
- Check modal behavior and dialog positioning on a secondary display. Check monitor loss and fallback separately.
- Preserve keyboard operation, logical tab order, accessible names and visible focus. Use tooltips to supplement accessible names. Report automated checks and direct visual observations separately.
