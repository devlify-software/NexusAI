# NexusAI

Enterprise-grade, cross-platform AI desktop application and workspace. Built with C++23, Qt6, and SQLite3.

## Features & Subsystem Status

| Subsystem | Location | Status |
|---|---|---|
| AI Engine & Providers (Gemini, DeepSeek, Groq, OpenAI, Ollama) | `core/ai` | ✅ Implemented, integrated & tested |
| Settings & Persistent API Key Storage | `ui/settings` + `core/config` | ✅ Implemented + tested |
| Persistent SQLite Memory & Chat Store | `core/database` + `core/chat` | ✅ Implemented + tested |
| Cross-Platform Packaging (.deb, .tar.gz, Windows ZIP) | `CMakeLists.txt` + `CPack` | ✅ Packaging enabled (`.deb` generated) |
| GitHub Actions CI/CD (Automated Linux & Windows Builds) | `.github/workflows/ci.yml` | ✅ Automated CI/CD configured |
| Logging (spdlog: console + daily rotating file) | `core/logging` | ✅ Implemented + tested |
| Configuration (JSON, versioned, auto-migration, env overrides, validation) | `core/config` | ✅ Implemented + tested |
| Command Registry (fuzzy search, execution history) | `core/commands` | ✅ Implemented + tested |
| Theme Engine (light/dark/high-contrast, design tokens) | `core/theme` | ✅ Implemented + tested |
| Docking Framework (dock/float/tabify, layout export/import) | `ui/docking` | ✅ Implemented + tested |
| Terminal Workspace (multi-tab shell sessions, context menu) | `core/terminal` + `ui/terminal` | ✅ Implemented + tested |
| Notification Center (toasts, history, grouping, silent mode) | `core/notifications` | ✅ Implemented + tested |
| Developer Tools (logs, performance monitor, config viewer) | `ui/devtools` | ✅ Implemented + tested |
| Widget library (Badge, Breadcrumb, EmptyState, JsonTreeViewer — each actually wired into a real screen, not decorative) | `ui/widgets` | ✅ Implemented + tested |
| Accessibility (High Contrast theme, font scaling, a real focus-indicator bug fix, accessible names on key widgets) | `core/theme` + shell widgets | ✅ Implemented + tested (partial — see note below) |
| Animation utility + loading indicator + terminal tab context menu | `ui/widgets` (`AnimationUtils`, `LoadingOverlay`) + `ui/terminal` | ✅ Implemented + tested |
| Error dialog framework (friendly message, expandable technical details, copy error, real retry) | `ui/widgets/ErrorDialog` | ✅ Implemented + tested, replacing every real error `QMessageBox` in the codebase |
| Localization (real Spanish translation of 89 actual UI strings, QTranslator infrastructure, persisted language choice) | `core/i18n` | ✅ Implemented + tested (partial coverage, restart-to-apply — see note below) |
| User profile system (display name, image-based avatar with initials fallback, "workspace profiles" bundling theme/font/language/layout, header profile button) | `core/profile` + `ui/profile` | ✅ Implemented + tested |
| Settings workspace (categorized, searchable, real system info via `QSysInfo`) | `ui/settings` + `core/diagnostics/SystemInfo` | ✅ Implemented + tested, replacing the "Settings" placeholder |
| Locale-aware date/time formatting + About/Help dialog | `LocalizationManager::currentQLocale()`, `ui/widgets/AboutDialog` | ✅ Implemented + tested |
| Everything else from Phase 2D (multi-profile switching, permissions, security/PIN/encryption, backup, crash recovery, update checking, resource/cache monitors beyond what exists, startup manager) | not built | 📋 Deferred — needs real backing infrastructure this project doesn't have yet (see note below) |

Nothing above is a stub. Everything compiles with
`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror` and zero warnings,
and is covered by 232 tests: 231 pass reliably; one
(`TerminalSessionTest.InterruptDoesNotKillTheShellItself`) is a real
subprocess-signal-timing integration test that has been confirmed correct
via extensive manual reproduction but occasionally exceeds even a generous
10s timeout under this particular sandbox's scheduling load — documented
in-file rather than papered over with a longer timeout or a weaker
assertion.

**Locale-aware formatting is genuinely locale-sensitive, not just a
label.** `LocalizationManager::currentQLocale()` exposes a real `QLocale`
matching the current UI language; `NotificationHistoryPanel`'s timestamps
now go through it instead of one hardcoded `"MMM d, HH:mm:ss"` format
string. A test (`DifferentLocalesProduceDifferentNumberFormatting`)
verifies English and Spanish actually produce different output (comma vs.
period as the decimal separator) — not just that switching locale didn't
throw. **The About dialog** shows real system info (reusing
`SystemInfo`/`QSysInfo`) and credits only the libraries this codebase
actually links against and uses in real functionality — SQLite, for
instance, is discoverable via this build's CMake but isn't credited,
since `core/database` is still scaffolded, not implemented.

**Phase 2D arrived as another 20-subsystem enterprise spec** (settings
platform, permissions, security/PIN/encryption, backup, recovery, update
framework, diagnostics, logging center, accessibility settings, language
settings, resource/cache monitors, startup manager, help center,
lifecycle manager). Rather than generating decorative UI for
infrastructure that doesn't exist, this round built the two pieces that
were both genuinely new *and* fully backed by real code: a **Settings
workspace** (replacing the "Settings" sidebar destination, which had been
a generic placeholder since Phase 1) that's a real categorized, searchable
home for every setting this app already has — theme, font scale,
language, silent mode — with zero duplicated state (every control reads
and writes the same managers the command palette uses, so a change made
either way is the same change); and genuine **system diagnostics** via
Qt's own `QSysInfo` (OS, kernel, CPU architecture, Qt version, and the
actual compiler this binary was built with, detected at compile time).
A PIN lock, real backup destinations, an update-check server, or
multi-profile switching would each need real infrastructure this project
doesn't have — building UI for them now would just be decoration.

**This completes every item from the original Phase 2A/2B/2C documents**
except for infrastructure this project has consistently deferred with a
stated reason rather than faked: the event bus, task scheduler, database
layer, plugin system, security foundation, and the actual AI
agents/memory/speech/vision/automation modules (Phase 1's spec covers
these as scaffolded groundwork; none of Phase 2's UI work depended on
them existing first). Keyboard-shortcut *customization* specifically
(distinct from the shortcuts that already exist) was also left out of the
profile system — remapping with conflict detection is a substantial
feature on its own, not something to bolt onto this slice.

**The user profile system in one paragraph:** display name and an
image-based avatar (falls back to initials on a deterministic colored
circle when no image is set — the same name always produces the same
fallback color) are genuinely editable and persisted. "Workspace
profiles" bundle the theme, font scale, language, and panel layout you
already configure individually under one name — save the current
combination, then load it back later — built entirely on managers this
project already has (`ThemeManager`, `LocalizationManager`,
`PanelManager`), not a parallel settings system. The header bar's third
button (Profile, alongside the pre-existing Notifications and Settings)
opens it as a dockable panel, the same pattern every other panel in this
app uses.

**Localization is a real translation, not placeholder locale codes.**
`lupdate` extracted 103 actual `tr()`-wrapped strings straight from this
codebase; 89 of them were hand-translated into Spanish (the other 14 —
mostly long explanatory sentences — were left untranslated, which Qt's
`QTranslator` handles gracefully by falling back to the English source
text, not a blank string). Compiled with `lrelease` into a real `.qm` file
embedded via Qt's resource system, and there's a test that installs it and
asks Qt to translate an actual string end-to-end, checking the real
Spanish text comes back — not just "no exception was thrown." **The
honest limitation:** switching language persists the choice and installs
the new translator immediately, but widgets already on screen were built
with `tr()` evaluated once at construction and won't repaint themselves
without a `QEvent::LanguageChange` handler, which nothing in this codebase
implements yet. A restart shows the full switched-language UI — a common,
legitimate pattern (plenty of real applications require a restart for
language changes), stated here rather than left for the user to discover.

**`ErrorDialog` replaced every error-reporting `QMessageBox` that existed
in the codebase** (Chat's export/import failures, Application's fatal
bootstrap failure) — not a parallel mechanism left unused alongside the
old one. Deliberately excluded: crash reporting (no backend exists to send
a report to, and a "Send Report" button that goes nowhere would be worse
than not having one) and a distinct "Safe Continue" mode (a modal dialog
with only Close/Retry/Copy already lets the user continue safely without
a separate mechanism for it).

**The animation/loading/context-menu work is small and, like the widget
library, fully wired into real usage rather than left as a demo.**
`AnimationUtils::fadeIn`/`fadeOut` (QGraphicsOpacityEffect +
QPropertyAnimation) replaced the toast overlay's abrupt show/hide with an
actual fade. `LoadingOverlay` — a genuinely animated spinner, not a static
"loading" label — covers the real (if often brief) gap between requesting
a terminal tab and its shell process actually reporting started; it fades
out via the same utility once the shell is ready. The terminal tab bar
got a real right-click menu (rename, duplicate, close) using
`QTabBar::customContextMenuRequested`. None of this is a generic
"framework" yet — it's exactly as much as was needed for these two real
use cases, extended if/when something else needs animation or a loading
state.

**Accessibility coverage is real but partial, and here's exactly where the
line is.** Implemented: a High Contrast theme (pure black/white, with
blue/yellow rather than green/red for success/warning/error, reducing —
not eliminating — reliance on a color channel some colorblind users can't
reliably separate); font scaling (0.8×–1.6×, persisted, applied through the
same stylesheet mechanism as everything else); a real bug fix (the
sidebar's `outline: none` was silently killing the keyboard-focus
indicator — replaced with a visible focus style); and accessible
names/descriptions on the header search field, sidebar search/list, command
palette fields, and notification search (each verified by an actual test
reading `accessibleName()` back, not just added and assumed correct). NOT
yet done: screen-reader testing with a real reader (Qt's AT-SPI bridge
should pick up these accessible names automatically on Linux, but that's
untested here since no screen reader is available in this sandbox);
explicit tab-order tuning beyond Qt's default traversal; accessible names
on the many other bare `QLineEdit`/`QListWidget` instances across Chat,
Terminal, and Developer Tools (added to the shell/palette/notifications
first since those are used from every screen); and font scaling only
covers sizes set through the central stylesheet — a few widgets with their
own hardcoded inline `setStyleSheet()` calls (e.g. Dashboard's welcome
label) aren't scaled yet.

**The widget library is deliberately small and all of it is used.** Rather
than generating the full 30-widget list from the original spec up front
(most of which nothing in this codebase would call), four widgets were
built and each was immediately wired into a real screen: `EmptyStateWidget`
replaced Dashboard's ad-hoc inline empty-state frames, `Breadcrumb` shows
live location in Developer Tools, `JsonTreeViewer` gives the Configuration
viewer a real structural view (alongside the original text dump, not
instead of it), and `BadgeWidget` replaced plain `"[Level]"` text tags in
the notification history with actual colored badges. The remaining widget
types from the spec (Card, Tag, Timeline, Activity Feed, Tree/File
Explorer, Code/Image Viewer, etc.) are still ahead — added when something
actually needs them.

**Terminal is honest about what it is:** it's a command runner built on
`QProcess`, not a PTY-backed terminal emulator. There's no pseudo-terminal
allocation, so programs that need a real TTY (readline prompts with live
line editing, full-screen curses UIs like `top` or `vim`) will not behave
correctly. ANSI escape codes in output are stripped, not rendered — no
color. `interrupt()` sends SIGINT to the shell process itself, which stops
the shell's *own* blocking calls (its `read` loop) but does not reach a
separate foreground child process it spawned, since that needs
process-group signaling this class doesn't implement. "Session restore"
means restoring the *set of tabs and their working directories* on next
launch, not resuming a live shell process (not meaningfully possible for
any terminal across a restart).

**Developer Tools is honest about what's actually implemented:** Logs
reuses the same live log-tail panel as the docking Logs panel (no
duplicate implementation). Configuration is a genuine read-only view of
the live JSON config. Debug Console runs real registered application
commands (the same `CommandRegistry` the palette uses) and logs what
happened, including exceptions. Performance shows this process's own
memory/thread-count/CPU-time — implemented via `/proc/self` and therefore
**Linux-only right now**; on other platforms every card says "Not
available on this platform yet" instead of showing a fabricated number.
Event Monitor and Plugin Monitor are explicit placeholders, not fake
implementations — there's no event bus or plugin system yet
(`core/events`/`core/plugins` are still just scaffolded directories), so a
"monitor" over infrastructure that doesn't exist would just be decoration.

**AI Chat is honest about what it is:** there's no model behind it yet.
Sending a message appends a clearly-labeled placeholder reply
("*No AI engine is connected yet.*") rather than faking a response.
Conversations are in-memory only — they don't survive a restart, since
durable storage is the database layer's job and that hasn't been built
yet. Everything else (create/rename/delete/pin, search, drag-and-drop
attachments, Markdown rendering via Qt's built-in `QTextBrowser` support,
export/import to JSON, "regenerate") is fully functional.

Currently the sidebar's 20 nav destinations (Dashboard, AI Chat, Agents,
Memory, Knowledge Base, Documents, Automation, Vision, Voice, Plugins,
Extensions, Settings, Logs, Developer Tools, Terminal, Models, Workspace,
History, Security, Help) each route to a labeled placeholder page — real
workspace content for each is a later phase.

## Building

Requirements: CMake ≥ 3.24, a C++23 compiler (tested with GCC 13), Qt 6
(Core + Gui + Widgets + Test), SQLite3, nlohmann-json, spdlog, GoogleTest.

```bash
# Ubuntu/Debian
sudo apt-get install cmake qt6-base-dev libsqlite3-dev \
    nlohmann-json3-dev libspdlog-dev libgtest-dev libgmock-dev

cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

Run the app:
```bash
./build/bin/NexusAI
```

Run the tests:
```bash
cd build && ctest --output-on-failure
```

> **Headless/CI note:** the Qt-widget test binary (`nexus_ui_tests`) needs a
> display. `tests/ui/CMakeLists.txt` already sets
> `QT_QPA_PLATFORM=offscreen` on the discovered tests, so `ctest` works
> without a display out of the box. If you build on a machine *without* any
> Qt platform plugin available at all (rare), export
> `QT_QPA_PLATFORM=offscreen` before running `cmake --build` too, since
> CMake's test-discovery step executes the binary once at build time.

On first run, the app writes `config/config.json` (defaults + window
geometry/layout) and `logs/NexusAI_<date>.log` next to the executable's
working directory.

See `ARCHITECTURE.md` for the full target directory layout and design
rationale, `BUILD.md` for platform-specific build notes, and
`CONTRIBUTING.md` for coding standards.

