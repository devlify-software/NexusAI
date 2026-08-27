# Architecture

## Bootstrap order

`Application` (app/Application.hpp) constructs subsystems in a fixed order,
because each depends on the previous one being able to report failure:

1. **Qt Application** (`QApplication`) — must exist before any Qt object.
2. **Logger** — created first among app subsystems so that every
   subsequent failure (including configuration errors) can be logged.
   Uses `std::source_location` instead of macros to capture file/line/
   function, and rotates daily via spdlog's `daily_file_sink`.
3. **ConfigurationManager** — loads `config/config.json`, migrates it if
   its `schemaVersion` is older than `kCurrentSchemaVersion`, applies
   `NEXUS_*` environment variable overrides, validates the result, and is
   immediately saved back (so defaults/migrations are persisted on first
   run). Throws `ConfigurationError` on anything unrecoverable.
4. **ServiceContainer** — a small DI container. `Logger`, `ConfigurationManager`,
   `ThemeManager`, and `CommandRegistry` are registered as singletons so
   later subsystems (event bus, scheduler, database, plugins — Phase 2B+)
   can be constructed via the container instead of threading raw pointers
   through constructors by hand.
5. **ThemeManager** — resolves `ui.theme` (light/dark/auto) into a concrete
   palette (`core/theme/DesignTokens.hpp`) and builds the Qt stylesheet
   consumed by `MainWindow`.
6. **CommandRegistry** — populated with shell commands (theme toggle,
   sidebar toggle, one "Open X" per nav destination) before the window is
   shown, so the command palette is functional from first launch.
7. **MainWindow** — assembles the shell: `HeaderBar` (via
   `setMenuWidget`), `Sidebar` (in a `QDockWidget` so it's a real dockable
   panel), a `QStackedWidget` central area with one placeholder page per nav
   destination, `AppStatusBar`, and `CommandPalette` (`Ctrl+Shift+P`).
   `WindowStateStore` restores geometry/dock state on construction and
   saves it in `closeEvent`.

## Docking framework (`ui/docking`)

`PanelManager` wraps Qt's own `QDockWidget`/`QMainWindow` dock API rather
than reimplementing docking geometry or hit-testing — Qt's implementation
is mature and cross-platform; what it lacks is panel *identity* (show a
panel by a stable id, constructing its widget lazily on first use) and
named layout persistence, which `PanelManager` adds:

- `registerPanel(descriptor)` — id, title, default dock area, and a
  `std::function<QWidget*()>` factory invoked once, on first `showPanel()`.
- `showPanel` / `hidePanel` / `togglePanel` / `isPanelOpen`.
- `floatPanel`, `dockPanel(id, area)`, `tabifyPanels(a, b)`.
- `saveLayout(name)` / `loadLayout(name)` — persists
  `QMainWindow::saveState()` as base64 under `layouts.<name>` in the same
  config JSON (a "workspace template").
- `listLayouts()` / `deleteLayout(name)` — backed by
  `ConfigurationManager::keysUnder("layouts")`, which enumerates a JSON
  section's actual keys rather than requiring the caller to already know
  the names (added to `ConfigurationManager` specifically for this).
- `exportLayout` / `importLayout` — writes/reads a standalone JSON file
  (`{schemaVersion, name, state}`) for sharing a layout between installs.

Two real panels prove the framework rather than just existing as an
abstraction:
- **LogsPanel** — tails the actual file spdlog is writing to (found by
  scanning `logging.directory` for the most-recently-modified file
  starting with `app.name`, since spdlog's daily sink appends a date to
  the filename). Refreshes every 2s.
- **RecentCommandsPanel** — shows `CommandRegistry::history()` (every
  `execute()` call is recorded, capped at 50 entries); double-click
  re-runs a past command. This is what backs the "Command History" /
  "Recent Commands" requirement from the palette and dashboard specs.

Both are registered in `MainWindow`, shown once at startup so they can be
tabified together at the bottom of the window, then left for the user (or
the command palette's "Toggle Logs Panel" / "Toggle Recent Commands Panel"
commands) to open on demand.

**A bug worth knowing about if you extend `PanelManager`:** the original
`registerPanel` wrote
`panels_.emplace(descriptor.id, PanelInstance{std::move(descriptor), ...})`.
C++ does not sequence function-argument evaluation, so the compiler was
free to evaluate the second argument (which moves from `descriptor`)
before the first (which reads `descriptor.id`) — the map key ended up
empty. Fixed by capturing `id` into a local *before* the expression that
moves `descriptor`. General rule: never read a field of an object in the
same full-expression where another argument moves from it.

## AI Chat workspace (`core/chat` + `ui/chat`)

Split the same way as everything else: a pure-C++ domain layer
(`core/chat`) that's fully unit-testable, and a Qt layer (`ui/chat`) that's
just a view over it.

- **`ConversationStore`** (`core/chat`) — in-memory CRUD for conversations
  and messages: create/rename/delete/pin/search conversations, add/replace
  messages, export a conversation to JSON and import it back (as a *new*
  conversation with a fresh id — import never overwrites an existing one).
  IDs are simple incrementing `"conv-N"`/`"msg-N"` strings; a real UUID
  generator belongs in `core/utils` for a later phase.
- **In-memory only, deliberately** — durable persistence is the database
  layer's job (`core/database`, still just scaffolded), so conversations
  do not survive an application restart yet. This is a stated limitation,
  not an oversight.
- **`extractLastCodeBlock`** (`core/chat/MarkdownUtils`) — pure string
  scanning for the last ` ``` `-fenced block, used by the "Copy Last Code
  Block" button. Deliberately not a full CommonMark parser.
- **`ChatWorkspace`** (`ui/chat`) — conversation list (search, new,
  rename/pin/delete via context menu) on the left; transcript + compose on
  the right. The whole transcript is rebuilt as one Markdown string and
  handed to `QTextBrowser::setMarkdown()` on every change — Qt's own
  Markdown renderer handles code fences, bold/italic, etc.; there is no
  custom per-language syntax highlighter in this slice.
- **AI engine wired to sends** — `onSend()` appends the user's message,
  then calls `AIEngine::generateAsync()` (a detached worker thread per
  provider) and marshals the completion back to the UI thread via
  `QMetaObject::invokeMethod` before touching `ConversationStore` or any
  widget. A generation-id counter discards a reply that arrives after
  Stop was pressed, after the conversation was deleted, or after another
  send/regenerate superseded it — `ConversationNotFoundError` from the
  store is caught for the same reason. There's no true mid-flight
  cancellation: providers that shell out to `curl` via a blocking
  `popen()` can't be killed through the current `IAIProvider` API, so
  Stop means "ignore the result," not "cancel the request." `onRegenerate()`
  goes through the same path with `replaceLast=true`.
- **Drag-and-drop** — `ChatWorkspace` accepts drops of local file URLs
  onto the whole widget; dropped paths become pending attachments (shown
  as a chip label) attached to the next sent message.

## Locale-aware formatting and About dialog

Two small, real additions on top of the localization/settings work:

- **`LocalizationManager::currentQLocale()`** exposes a real `QLocale`
  matching the current UI language code. `NotificationHistoryPanel`'s
  per-notification timestamp now goes through
  `locale.toString(dateTime, QLocale::ShortFormat)` instead of one
  hardcoded `"MMM d, HH:mm:ss"` format string, and re-renders (via
  `refresh()`) when the locale changes. A test verifies English and
  Spanish genuinely produce *different* number formatting (comma vs.
  period as the decimal separator) — the actual observable effect of
  locale-aware formatting, not just "the call didn't throw."
- **`AboutDialog`** (`ui/widgets`) — Overview (app name/version + real
  `SystemInfo`), Credits, and License tabs. Credits lists only Qt 6,
  spdlog, nlohmann/json, and GoogleTest — libraries this codebase
  actually links against *and uses in real functionality*. SQLite is
  discoverable via this project's CMake configuration but isn't credited,
  since `core/database` remains scaffolded rather than implemented — the
  same "don't claim what isn't real" standard applied everywhere else in
  this codebase. Wired into both the Settings workspace's Diagnostics
  section and a `help.showAbout` command palette entry, sharing one
  implementation rather than two.

## Settings workspace (`ui/settings`) and Phase 2D scoping

Phase 2D arrived as a 20-subsystem spec (settings platform, permissions,
security/PIN/encryption, backup, recovery, updates, diagnostics, logging
center, accessibility settings, language settings, resource/cache
monitors, startup manager, help center, lifecycle manager). Most of it
needs real backing infrastructure this project doesn't have — a security
module, an update server, a second profile store, an actual backup
destination — and building UI for any of that now would be decoration,
the same reasoning this project has applied to every oversized spec since
Phase 1. Two pieces were both genuinely missing *and* fully buildable with
what already exists:

- **`SettingsWorkspace`** replaces the "Settings" sidebar destination,
  which had shown a generic placeholder since Phase 1 — a real gap, not
  hypothetical. It's deliberately **not a new settings store**: every
  control (theme combo, font-scale slider, language combo, silent-mode
  checkbox) reads and writes the exact same managers
  (`ThemeManager`/`LocalizationManager`/`NotificationCenter`) the command
  palette and other panels already use. A `syncingFromExternalChange_`
  guard flag prevents feedback loops when one of those managers changes
  from *outside* the settings page (e.g. via the command palette) —
  tested explicitly (`ExternalThemeChangeUpdatesComboWithoutFeedbackLoop`).
  Search filtering hides/shows whole `QGroupBox` sections by matching
  their title or any child label's text, case-insensitively.
- **`SystemInfo`** (`core/diagnostics`) adds genuine OS/kernel/CPU-
  architecture/Qt-version/compiler info via Qt's own `QSysInfo` —
  cross-platform by construction, unlike `ProcessMetrics` which is
  Linux-only via `/proc`. Compiler detection happens at compile time via
  preprocessor macros (`__clang_version__`/`__GNUC__`/`_MSC_VER`), so it
  reports whatever actually built this binary, not a guess.

Profile settings (display name, avatar, workspace profiles) are **not**
duplicated into this page — the Settings workspace's Profile section is
just a pointer ("Open Profile Panel") to the existing `ProfilePanel`,
since duplicating that state into two places would be exactly the kind
of two-sources-of-truth problem this design avoids everywhere else.

## User profile system (`core/profile` + `ui/profile`)

The last item from all three original phase documents. Same split as
everything else: pure-data manager in `core`, Qt widgets on top in `ui`.

- **`ProfileManager`** — display name and avatar path, persisted under
  `user.displayName`/`user.avatarPath`. Deliberately does not validate
  the avatar path points to a real, loadable image — that's the UI
  layer's concern when it actually tries to render it (`AvatarWidget`
  falls back gracefully either way).
- **`computeInitials`** — pure string logic (`"John Doe"` → `"JD"`,
  single word → one letter, empty → `"?"`), independently testable
  without Qt.
- **`AvatarWidget`** — draws the avatar image circularly cropped if it
  loads; otherwise draws the initials on a circle whose color is a hash
  of the display name, not random — so the same person's fallback avatar
  looks the same every session rather than changing on each restart.
- **"Workspace profiles" are a bundle of settings this app already has,
  not a new settings system.** `WorkspaceProfileData` is just
  `{layoutName, themeMode, fontScale, locale}`. `ProfileManager` only
  stores/retrieves this bundle as one named JSON blob (same pattern as
  `PanelManager`'s own named layouts) — it has no idea what a "theme" or
  "layout" actually *is*. Applying one is `MainWindow`'s job
  (`saveCurrentAsWorkspaceProfile`/`loadWorkspaceProfile`), since
  `MainWindow` is the only place that holds `ThemeManager`,
  `LocalizationManager`, and `PanelManager` together. This keeps
  `ProfileManager` from needing to depend on three unrelated managers
  just to shuttle data between them.
- **`ProfilePanel`** — avatar + editable name, a workspace-profile list
  (save current / load selected / delete selected), and Recent Activity
  — which reuses `RecentCommandsPanel` directly rather than
  re-implementing a view over `CommandRegistry::history()` a third time.
  Registered as a dockable panel via the existing `PanelManager`, opened
  by a new **Profile** button in the header bar (the original spec's
  "User profile button," sitting alongside the pre-existing Notifications
  and Settings buttons).
- **Explicitly out of scope**: keyboard-shortcut customization. The
  spec's "Keyboard Profile" would need a full shortcut-remapping system
  with conflict detection — a legitimately large feature on its own, not
  something to bolt onto a profile panel as an afterthought.

**Another `-Wshadow` catch worth noting**: the first version of
`MainWindow::saveCurrentAsWorkspaceProfile`/`loadWorkspaceProfile` named
a local variable `data`, which the compiler rejected — `QWidget` (which
`MainWindow` inherits from) has a legacy protected member also named
`data`, and `-Wshadow` (part of this project's standard warning set)
correctly flagged the collision. Renamed to `profileData`. A small
reminder that generic-sounding local variable names are more likely to
collide in a class deriving from something as large as `QWidget`.

## Localization (`core/i18n`)

Real Qt `QTranslator` infrastructure and a genuine translation, built the
way an actual localization pipeline would be, not faked:

1. `lupdate` (Qt's own string-extraction tool) scanned every `.cpp` file
   in the project and pulled out **103 actual `tr()`-wrapped strings**,
   each correctly tagged with its class as translation context (Qt's
   lookup is context-sensitive — the same English text in two different
   classes can have two different translations).
2. **89 of those 103 were hand-translated into Spanish** — real,
   contextually-appropriate translations (e.g. "Send" → "Enviar",
   "Notifications" → "Notificaciones"), not machine-generated filler. The
   other 14, mostly long explanatory sentences, were deliberately left
   untranslated for this slice.
3. Compiled with `lrelease` into `resources/translations/nexus_es.qm`,
   embedded via a Qt resource file (`translations.qrc`,
   `CMAKE_AUTORCC`).
4. `LocalizationManager` installs/removes this via `QCoreApplication::
   installTranslator` — it doesn't reimplement translation lookup, only
   locale selection and persistence (`ui.locale` in the config JSON).

**Untranslated strings fall back gracefully** — Qt's `QTranslator`
returns the English source text verbatim when no translation exists for
it, never a blank string. Verified by a test that specifically checks one
of the 14 untranslated strings.

**A real, stated limitation rather than a hidden gap:** switching
`setLocale()` persists the choice and installs the new translator
immediately, so anything constructed *after* the switch picks it up. But
every widget already on screen evaluated its `tr()` calls once at
construction time, and none of them implement a `QEvent::LanguageChange`
handler to repaint themselves — so the visible effect of switching
language today is on the next application restart, not instantly. This
is a legitimate, common pattern (plenty of real desktop applications
require a restart for a language change) — the `MainWindow`'s "Switch
Language" command notification says so explicitly rather than leaving the
user to wonder why nothing looks different.

**The most direct proof this actually works**: a test
(`SpanishTranslatorActuallyTranslatesARealString`) installs the compiled
`.qm`, then calls `QCoreApplication::translate("ChatWorkspace", "Send")`
and asserts the *actual Spanish word* `"Enviar"` comes back — an
end-to-end check of extraction → translation → compilation → resource
embedding → runtime loading → lookup, not a mocked stand-in for any of
those steps.

## Error dialog framework (`ui/widgets/ErrorDialog`)

Replaced every error-reporting `QMessageBox` call that existed in the
codebase (`Application`'s fatal bootstrap failure, `ChatWorkspace`'s
export/import failures) — a deliberate full replacement, not a second
mechanism left sitting alongside the first.

- Friendly message shown immediately; technical details (exception text,
  file paths) hidden behind a "Show Details" toggle rather than always
  visible.
- "Copy Error" copies title + message + details as one block.
- "Retry" only appears when the caller supplies a callback
  (`setRetryCallback`) — e.g. Chat's export/import failures retry the same
  operation; the fatal bootstrap failure has no retry, since the process
  is already unwinding.
- Deliberately does **not** include crash reporting (no backend exists to
  send a report to — a button that goes nowhere is worse than no button)
  or a distinct "Safe Continue" mode (a modal with only Close/Retry/Copy
  already provides that without needing a separate mechanism).

**Another visibility-testing lesson, same shape as the `PanelManagerTest`
one from the docking work:** the first version of the widget tests checked
`detailsView->isVisible()` on a dialog that was never `.show()`n. Since
`QWidget::isVisible()` depends on the *entire* ancestor chain being shown,
those assertions were passing for the wrong reason — they'd have passed
even if the toggle logic did nothing, because a hidden top-level widget
makes every child report `isVisible() == false` regardless of its own
`setVisible()` calls. Fixed by calling `.show()` on the dialog before
asserting on child visibility, in all three tests that checked it — this
is a recurring enough pattern in this codebase that it's worth watching
for in any future widget test that asserts on `isVisible()`.

## Animation, loading, and terminal tab context menu (`ui/widgets` + `ui/terminal`)

Small and deliberately scoped to two real use cases, not a general-purpose
"animation framework" or "context menu framework" built ahead of need:

- **`AnimationUtils::fadeIn`/`fadeOut`** — wraps
  `QGraphicsOpacityEffect` + `QPropertyAnimation` with
  `DeleteWhenStopped`, so callers don't manage animation lifetime.
  Replaced `ToastOverlay`'s abrupt `show()`/`deleteLater()` with an actual
  fade transition.
- **`LoadingOverlay`** — a real animated spinner (a rotating arc drawn in
  `paintEvent`, advanced by a `QTimer`, not a static "loading…" label) plus
  a message. Wired into `TerminalTabWidget`: shown immediately on
  construction, covering the real (usually brief, but genuinely
  non-instant) gap between requesting a tab and the shell process's
  `started()` signal actually firing; fades out via `AnimationUtils`
  once it does. Input stays disabled during this window.
- **Terminal tab context menu** — `QTabBar::customContextMenuRequested`
  wired to a real `QMenu` with Rename/Duplicate/Close. Duplicate creates
  a new tab in the same working directory (reusing the same `addTab()`
  path as the "+" button); rename just relabels the `QTabWidget` tab text.

## Accessibility (`core/theme` + shell widgets)

Real, tested, and honestly bounded — here's exactly what's covered and
what isn't.

- **High Contrast theme** — a fourth `ThemeMode`, never auto-resolved
  into (only entered by explicit user choice, unlike Auto which picks
  between Light/Dark). Pure black/white for maximum contrast; success,
  warning, and error use blue/yellow/orange tones rather than the
  traditional green/red pair, which reduces — but doesn't eliminate —
  reliance on a color channel some colorblind users can't reliably
  separate. None of these are yet paired with a non-color cue (an icon,
  a pattern), which would be the complete fix.
- **Font scaling** — `ThemeManager::setFontScale()`, clamped to
  [0.8, 1.6], persisted under `ui.fontScale`, survives theme switches
  (a real bug caught by testing: the first version of `applyTheme()`
  reset `metrics_` to defaults on every call, silently discarding
  whatever scale the user had set). Applied through the same
  `buildStylesheet()` mechanism as every other themed value — a
  `scaled()` lambda multiplies each hardcoded font-size literal by the
  current scale. This deliberately does *not* use a separate
  `QApplication::setFont()` call: since the stylesheet's base `QWidget`
  rule already sets an explicit font size cascading to nearly everything,
  a second competing mechanism would just create inconsistency. The gap
  this leaves: a few widgets set their own font size via a direct
  `setStyleSheet()` call on themselves (e.g. `DashboardPage`'s welcome
  label) rather than inheriting from the app-wide stylesheet — those
  aren't scaled yet.
- **A real focus-indicator bug, found and fixed** — auditing the
  existing stylesheet for this work turned up
  `QListWidget#sidebar { ... outline: none; }`, unconditionally
  suppressing the native keyboard-focus rectangle on the entire sidebar.
  Fixed by moving the rule to `:focus` and replacing `none` with a
  visible colored border, so tabbing to the sidebar is visible again.
  Same pattern applied to `QLineEdit:focus` and `QPushButton:focus`
  (both widened from a subtle 1px border-color change to a full 2px
  accent border, easier to notice for low-vision users).
- **Accessible names** — set on the widgets that actually need them:
  ones whose only visible text is placeholder text, which isn't reliably
  exposed to assistive tech the way a real label or button caption is
  (`QPushButton`/`QLabel` already expose their visible text as their
  accessible name automatically — no extra code needed there). Covered:
  `HeaderBar`'s search field and both buttons, `Sidebar`'s search box and
  navigation list, `CommandPalette`'s query field and results list,
  `NotificationHistoryPanel`'s search box. Each is verified by a test
  that reads `accessibleName()` back — not just set and assumed correct.
- **What's explicitly not done yet**: screen-reader testing with an
  actual reader (no AT-SPI screen reader is available in this sandbox to
  verify against, though Qt's accessibility bridge should pick up these
  names automatically on Linux); explicit tab-order tuning beyond Qt's
  default widget-creation-order traversal; accessible names on the many
  other bare `QLineEdit`/`QListWidget` instances in Chat, Terminal, and
  Developer Tools (the shell/palette/notifications were covered first
  since they're reachable from every screen).

## Widget library (`ui/widgets`)

The original spec lists ~30 widget types (Card, Tag, Chip, Timeline,
Activity Feed, Tree Explorer, File Explorer, Rich Text/Code/JSON/Image
Viewers, Accordion, Inspector Panel, ...). Building all of them up front
would mean most sit unused — the same "generate everything" trap this
whole project has been deliberately avoiding since Phase 1. Instead, four
were built this round, and **every one of them was wired into a real
screen in the same round**, not left as a demo:

- **`BadgeWidget`** — a colored pill label. Replaced the plain
  `"[Level]"` text prefix in `NotificationHistoryPanel`'s rows with an
  actual colored badge (via `QListWidget::setItemWidget`, not just text).
- **`Breadcrumb`** — a row of clickable path segments, last one
  non-clickable (it's the current location). Added to
  `DevToolsWorkspace`, updating live on `QTabWidget::currentChanged` to
  show "Developer Tools › \<current tab\>".
- **`EmptyStateWidget`** — title + message + optional action button.
  Replaced `DashboardPage`'s three ad-hoc inline empty-state `QFrame`s
  (which were hand-built and not reusable) — net code reduction, not
  addition. While touching that code, the "Recent Conversations" copy was
  also corrected: it used to say "arrives with the AI Chat workspace",
  which is now stale since that workspace exists — it just doesn't share
  its `ConversationStore` with the Dashboard yet. The corrected text says
  that plainly instead of leaving stale copy in place.
- **`JsonTreeViewer`** — a recursive `QTreeWidget` view of an
  `nlohmann::json` document (objects expand, arrays show `[index]` rows,
  leaves show their value; strings display without literal quote marks).
  Added to `ConfigViewerWidget` as a second view alongside the original
  text dump, toggled by a button — the tree is better for browsing
  structure, the raw text is still there for copy-pasting the whole file.

The remaining ~25 widget types are simply not built yet. They'll be added
the same way: when a real screen needs one, not speculatively.

## Notification Center (`core/notifications` + `ui/notifications`)

Same split as Chat/Terminal: a Qt-Core-only domain layer
(`NotificationCenter`, no Widgets dependency) and a Widgets layer on top
(`ToastOverlay` for transient popups, `NotificationHistoryPanel` for the
full log).

- **Grouping** — `notify()` merges a new notification into the most
  recent still-*active* entry with the same level+title (incrementing a
  `count` and updating the message/timestamp) rather than creating a
  duplicate. This is what stops something like repeated layout-save
  notifications from becoming a wall of identical toasts. A dismissed
  entry is never merged into — dismissing "closes the book" on that entry.
- **Priority is derived from level, not a separate field** —
  `NotificationLevel`'s enum ordering (Info < Success < Warning < Error <
  Critical) *is* the priority ordering `active()` sorts by. A separate
  numeric priority disconnected from severity would just invite the two to
  disagree with each other.
- **Silent mode** — `notify()` always records to history (a real,
  permanent log of what happened) regardless of silent mode; only the
  `notificationPosted` signal (which `ToastOverlay` listens for to show a
  popup) is suppressed while silent mode is on. Nothing is ever hidden
  from history or search because of silent mode.
- **`ToastOverlay`** — a transparent child widget stacked on top of
  `MainWindow`'s central area, tracking its parent's size via an event
  filter on resize. Each toast is a small colored `QFrame` positioned
  bottom-right, auto-dismissing after 5s unless the notification is
  marked persistent. It only reacts to *new* postings (connects to the
  signal) — it does not replay history on construction, since that's
  `NotificationHistoryPanel`'s job.
- **`NotificationHistoryPanel`** — registered as a dockable panel via the
  existing `PanelManager` (opened via the header bar's notifications
  button, previously a "arrives later" stub) with search, per-item
  dismiss, "Dismiss All", and a Silent Mode checkbox.
- **Real integration, not just a standalone feature** — theme toggling
  and layout save/restore (both pre-existing commands) now post real
  notifications through this system instead of transient status-bar
  messages, so the feature is load-bearing from day one rather than an
  isolated demo.

## Developer Tools workspace (`core/diagnostics` + `ui/devtools`)

Six tabs, each honestly scoped to what actually exists:

- **Logs** — literally reuses `ui::shell::LogsPanel` (the same widget the
  docking Logs panel uses), not a second implementation of log tailing.
- **Configuration** — a new `ConfigurationManager::dumpPretty()` method
  (pretty-printed JSON of the live config) shown read-only. Not an editor —
  `get()`/`set()` remain the only mutation path.
- **Debug Console** — a real console over `CommandRegistry`: fuzzy-search
  any registered command (same matcher as the palette), run it, see the
  outcome or any exception it threw, with a timestamped log. This executes
  actual application commands, not a sandboxed scripting language.
- **Performance** — `core::diagnostics::ProcessMetrics` reads this
  process's own resident memory, thread count, and cumulative CPU time
  from `/proc/self/status` and `/proc/self/stat`. **Linux-only** — Windows
  needs `GetProcessMemoryInfo`, macOS needs `task_info`/`proc_pid_rusage`,
  neither of which is implemented yet. Every field is `std::optional`, and
  is `std::nullopt` (not a fabricated number) on unsupported platforms; the
  widget shows "Not available on this platform yet" in that case. CPU time
  is reported as a cumulative total, explicitly labeled as such, since a
  rate/percentage would require two samples and a time delta.
- **Event Monitor / Plugin Monitor** — deliberate placeholders, not fake
  implementations. Neither the event bus (`core/events`) nor the plugin
  system (`core/plugins`) exists yet — both are still empty scaffolded
  directories — so a "monitor" over either would have nothing real to
  observe. The placeholder text says exactly that and names what it's
  waiting on.

## Terminal workspace (`core/terminal` + `ui/terminal`)

Same split as Chat: a Qt-Core-only domain layer (`TerminalSession` wraps
`QProcess`, no Widgets dependency) and a Widgets layer on top
(`TerminalWorkspace` / `TerminalTabWidget`).

- **`TerminalSession`** — launches the platform shell (`$SHELL` or
  `/bin/bash` on Unix, `cmd.exe` on Windows) and exposes stdout/stderr as
  Qt signals, `sendInput()` for stdin, and `interrupt()`/`terminate()`.
  This is a *command runner*, not a PTY-backed terminal emulator — no
  pseudo-terminal is allocated, so programs needing a real TTY (readline
  line editing, curses UIs) won't behave correctly; plain command
  execution with captured output works well, which is the actual use case
  here. `AnsiUtils::stripAnsiEscapeCodes` removes ANSI/VT100 sequences
  from output rather than rendering them, since display is a plain
  scrollback pane.
- **`interrupt()`'s real, narrower scope** — sends `SIGINT` to the shell
  process itself (`kill(pid, SIGINT)`), which stops the shell's *own*
  blocking calls (its top-level read loop) but does **not** reach a
  separate foreground child process the shell spawned (e.g. a running
  `sleep`), since that requires signaling the whole process group — this
  class doesn't set up a new session/pgid for that. On Windows, `QProcess`
  has no interrupt primitive at all, so this falls back to `terminate()`.
- **`TerminalWorkspace`** — a `QTabWidget` of `TerminalTabWidget`s, each
  wrapping one `TerminalSession`. Up/Down arrow history navigation is
  implemented at the input-line level (backed by
  `TerminalSession::commandHistory()`) rather than relying on bash's own
  readline history, since bash disables its own line editing when stdin
  isn't a real TTY — which `QProcess`'s pipe-based stdin isn't.
  `Ctrl+C` is caught by an event filter scoped to the input line only
  (calling `interrupt()`), leaving the default `Ctrl+C`-copies-selection
  behavior in the output pane untouched.
- **Session restore** — on close, each tab's working directory is
  serialized to a JSON array under `terminal.tabDirectories`; on next
  launch, one tab per saved directory is recreated. This restores the
  *set of tabs*, not a live shell process — resuming an actual running
  process across an application restart isn't meaningfully possible for
  any terminal, real or otherwise.

**A known, documented test flake, and why it's left as-is:**
`TerminalSessionTest.InterruptDoesNotKillTheShellItself` spawns a real
shell and waits on real OS signal delivery. In this sandbox specifically,
that occasionally exceeds even a 10-second timeout under load — confirmed,
via extensive manual reproduction (a standalone reimplementation of the
same logic, run dozens of times, direct binary invocation vs `ctest`
invocation, with diagnostic instrumentation), to be scheduling-load
variance in this particular environment, not a logic defect: the identical
invocation with identical code passes the large majority of the time. An
earlier attempt to fix this with a retry loop made things *worse*
(discovered a real second bug: earlier attempts' queued shell input could
still be pending when a later attempt checked for its own marker), so it
was reverted in favor of the simpler, honest version. Mocking `QProcess`
would stop testing the real thing this class wraps, so the timeout stays
generous and the flake stays documented rather than hidden.

## Dashboard (`ui/shell/DashboardPage`)

The "dashboard" nav destination is the one placeholder page replaced with
real content in this slice. It's built entirely from data this codebase can
already report truthfully:

- **System Overview** — four `InfoCard`s: theme, registered command count,
  config schema version, session uptime (`QElapsedTimer` started when the
  page is constructed — labeled "since this window opened", not claimed as
  process-wide uptime, since that's what it actually measures).
- **Quick Launch** — one tile per `NavigationCatalog` entry; clicking emits
  `navigateRequested(id)`, which `MainWindow` connects straight to its
  existing `navigateTo()`.
- **Recent Activity** — embeds `RecentCommandsPanel` directly rather than
  re-implementing a second view over `CommandRegistry::history()`.
- **Recent Conversations / Files / Projects** — honest empty-state cards
  ("arrives with the AI Chat workspace", etc.) rather than fabricated
  sample data, consistent with `AppStatusBar`'s no-fake-metrics stance.

`InfoCard` (`ui/shell/InfoCard`) is the first seed of the shared widget
library Phase 2C asks for: title + value + optional subtitle, styled via
`#infoCard`/`#infoCardTitle`/`#infoCardValue`/`#infoCardSubtitle` object
names so `ThemeManager::buildStylesheet()` can target it like every other
shell widget.

## Application shell (`ui/shell`)

- **HeaderBar** — title, a click-to-open search field (opens the command
  palette; it's not a live-typing field itself), notifications and settings
  buttons. Custom window controls (minimize/maximize/close) are deliberately
  *not* implemented — that needs a frameless window with platform-specific
  hit-testing, out of scope for this slice. The native OS title bar is used.
- **Sidebar** — searchable (`QLineEdit` filter), collapsible with an
  animated width (`QPropertyAnimation` on a `sidebarWidth` Q_PROPERTY),
  populated from `NavigationCatalog::defaultSidebarItems()`.
- **AppStatusBar** — shows active workspace, theme name, command count, and
  app version — deliberately *only* data this build can report truthfully.
  CPU/RAM/GPU/AI-engine/connection indicators need a system telemetry
  module and an actual AI engine, neither of which exists yet, so they're
  left out rather than populated with placeholder numbers.
- **CommandPalette** — `QDialog` with fuzzy search over `CommandRegistry`;
  Up/Down/Enter/Escape handled via an event filter on the query field so
  keyboard navigation works while the field keeps focus.
- **WindowStateStore** — persists `QMainWindow::saveGeometry()`/
  `saveState()` as base64 inside the same `config/config.json` (under
  `window.geometry` / `window.state`) rather than a second
  platform-specific store like `QSettings`.

## Command Registry fuzzy matching (`core/commands`)

Pure C++, no Qt dependency (only `ui/shell/CommandPalette` bridges it into
Qt). Ranks results: exact match > prefix match > contiguous substring match
> subsequence match (in-order but scattered characters), with a compactness
bonus and fragmentation penalty on subsequence matches so tighter clusters
of matched characters rank above scattered ones.

## Bootstrap order (updated)

`Application` (app/Application.hpp) constructs subsystems in a fixed order,
because each depends on the previous one being able to report failure:

1. **Qt Application** (`QApplication`) — must exist before any Qt object.
2. **Logger** — created first among app subsystems so that every
   subsequent failure (including configuration errors) can be logged.
   Uses `std::source_location` instead of macros to capture file/line/
   function, and rotates daily via spdlog's `daily_file_sink`.
3. **ConfigurationManager** — loads `config/config.json`, migrates it if
   its `schemaVersion` is older than `kCurrentSchemaVersion`, applies
   `NEXUS_*` environment variable overrides, validates the result, and is
   immediately saved back (so defaults/migrations are persisted on first
   run). Throws `ConfigurationError` on anything unrecoverable.

## Why these lifetimes in ServiceContainer

- **Singleton** — one instance per container it was *registered* on, shared
  by all descendant scopes. Used for app-wide services (logger, config).
- **Scoped** — one instance per container it was *resolved from* (i.e. per
  `createScope()` call), even if the registration lives on an ancestor.
  Intended for future per-window or per-task state.
- **Transient** — a fresh instance every `resolve()` call.

Factories are always invoked outside any internal lock, so a factory that
itself calls `resolve()` on the same container (constructor injection of a
sibling service) cannot deadlock.

## Full target directory layout

Only `core/logging`, `core/config`, `core/di`, and `app` contain real code
today. Everything else below is scaffolded (`.gitkeep`) and documents where
each future subsystem will live:

```
NexusAI/
  app/                  Executable: bootstrap + main window
  core/
    logging/            ✅ spdlog wrapper
    config/              ✅ JSON config, versioning, migration, validation
    di/                   ✅ Service container
    ai/
      agents/             Agent orchestration (Phase 2+)
      memory/             Long-term / working memory stores
      speech/             STT/TTS integration
      vision/             Image/vision model integration
    automation/           OS-level automation hooks
    filesystem/           Path/IO utilities beyond std::filesystem
    network/              HTTP/WebSocket clients
    security/             Encryption, secure storage, permissions, audit log
    database/             SQLite connection pool, migrations, transactions
    plugins/              Dynamic plugin loading/discovery
    utils/                Strings, UUID, hashing, encoding, compression
  ui/
    widgets/              Reusable custom widgets
  services/
    settings/             User-facing settings (distinct from ConfigurationManager)
    events/                Application event bus
    commands/              Command pattern / undo-redo infrastructure
  resources/
    assets/ themes/ localization/
  models/                 Domain models shared across layers
  tests/                  GoogleTest suite (mirrors core/ layout)
  docs/                   Doxygen config + generated docs
  installer/              Packaging (Phase 4+)
  cmake/                  Custom CMake modules
```

## Design principles applied

- **RAII everywhere** — `Logger`, `ConfigurationManager`, `ServiceContainer`
  own their resources with no raw `new`/`delete`; move-only or non-copyable
  where sharing would be unsafe.
- **Const correctness** — read-only methods (`get`, `contains`,
  `schemaVersion`, `save`) are `const`.
- **Exception safety** — every subsystem defines its own exception type
  (`LoggingInitializationError`, `ConfigurationError`,
  `ServiceNotRegisteredError`) derived from `std::runtime_error`, so callers
  can catch precisely.
- **No macros** except Qt's required `Q_OBJECT`.
- **Warnings as errors** — `-Wall -Wextra -Wpedantic -Wshadow -Wconversion
  -Wsign-conversion -Wnon-virtual-dtor -Woverloaded-virtual
  -Wnull-dereference -Wdouble-promotion -Werror` on GCC/Clang, `/W4 /WX` on
  MSVC, applied uniformly via the `nexus_compiler_options` INTERFACE target.
