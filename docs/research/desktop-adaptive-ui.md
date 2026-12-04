# IronLog: one UI for phone and desktop (adaptive layout research)

> **Date:** 2026-12-04 · **Scope:** what platform guidelines and real apps do when the same app runs in a phone-sized and a desktop-sized window: breakpoints, navigation, panes, content width, mouse and keyboard, window behaviour, and what Qt Quick offers for it (Windows, WebAssembly, Android tablets).
> **Builds on:** [`ui-research.md`](ui-research.md) (tabs, gym rules G1–G17, design system v1, QML notes), [`../ui-spec/README.md`](../ui-spec/README.md) (the "Wide screens" line: rail + two panes at ≥ 840 dp) and [ADR-011](../adr/ADR-011-phone-first.md). This note does not repeat them and does not design IronLog's screens; it collects evidence and numbers for the ADR and the ui-spec.
> **Read this first:**
> - *(guideline)* = stated by Google, Apple, Microsoft, W3C or Qt on the linked page. *(vendor)* = the company's own page about its product.
> - *(analysis)* = my own reasoning or suggestion, no source behind it. *(recollection)* = from memory, not checked in this round. *(unverified)* = I tried and could not confirm it.
> - Units: **dp** (Android), **pt** (Apple), **epx** (Windows) and Qt's device-independent pixels are all "about 1/160 inch at arm's length" units. I treat them as interchangeable for layout decisions *(analysis)*.
> - I did not run any of the apps. App behaviour comes from official pages and help centres, or is marked *(recollection)*.
> - Citations look like [[12]][u12]. Every one links to its source at the end.

---

## Summary

- **Every guideline says: decide by window size, not by device.** Android: size classes are "not intended for *isTablet*-type logic" [[1]][u1]. Apple: "Determine layout based on size classes, not device type or orientation" [[12]][u12]. Microsoft: design for "the app's window, not the physical screen size" [[23]][u23]. A desktop window dragged narrow must become the phone layout again.
- **The breakpoints agree closely.** Android/Material: **600 / 840 / 1200 / 1600 dp** wide, and **480 / 900 dp** tall [[1]][u1]. Windows: **641 / 1008 epx** [[23]][u23]. Web frameworks: 576–640, 768, 992–1024, 1200–1280 px [[35]][u35] [[36]][u36]. → Two breakpoints are enough for IronLog: **600** and **840** (maybe a third at **1200**).
- **Bottom bar on a wide window is a named "Don't".** Android: "Avoid using the same bottom navigation bar across sizes… Don't: use a bottom navigation bar on large screen sizes" [[4]][u4]. The default switch is: bar when width **or height** is compact, rail otherwise [[3]][u3]. IronLog's rail at ≥ 840 dp is later than the guideline default (600 dp).
- **A stretched phone column is a documented failure.** NN/g tested mobile-first pages on desktop (13 sessions): content becomes "overly large and stretched out", which raised scrolling, memory load and frustration [[34]][u34]. Android's quality checklist says bottom sheets, buttons and text fields must **not** be full width on large screens [[8]][u8].
- **Use the spare width in this order: panes, then a grid, then a centred column.** Three canonical layouts: list-detail, supporting pane (**70 % / 30 %** at expanded width, 50/50 at medium), feed grid [[2]][u2]. Apple: use the large display for "more content in fewer nested levels and with less need for modality" [[20]][u20].
- **Text lines have a ceiling: 80 characters** (WCAG 1.4.8) [[30]][u30]; 50–75 is the usual optimum [[33]][u33]. At 16 px body text that is roughly **560–640 dp** *(analysis)*: a text card should never be wider.
- **Desktop input is a checklist, not a taste question.** Android's desktop tiers list: hover states, a visible scrollbar while scrolling, Tab + arrow-key navigation, Esc closes, Enter submits, right-click menus, cursors that match the element [[8]][u8] [[9]][u9]. Pointer targets can be smaller than touch targets: **24 px** minimum for a pointer (WCAG 2.5.8) vs **48 dp** touch (Android) and **40 epx** (Windows) [[31]][u31] [[8]][u8] [[27]][u27].
- **Qt has the parts.** Qt Quick Layouts with width-based bindings or states, `LayoutItemProxy` (since 6.6, still a technology preview), `SplitView` with `saveState()`, `HoverHandler.cursorShape`, `Shortcut`, `ScrollBar`, `Settings` for window geometry, and the Material **Dense** variant "recommended… on desktop platforms" [[45]][u45] [[46]][u46] [[47]][u47] [[55]][u55].

---

## 1. Breakpoints and size classes

### Android / Material 3 *(guideline)*

| Width class | Range | What it represents [[1]][u1] | Navigation | Panes |
|---|---|---|---|---|
| Compact | < 600 dp | 99.96 % of phones in portrait | **Navigation bar** (bottom) [[3]][u3] | 1 |
| Medium | 600–839 dp | 93.73 % of tablets in portrait; unfolded foldables in portrait | **Rail** by default [[3]][u3]; "nav rail or horizontal navigation items" [[4]][u4] | 1, or 2 at 50/50 for a supporting pane [[2]][u2] |
| Expanded | 840–1199 dp | 97.22 % of tablets in landscape | **Rail**; a permanent drawer is an option for a single big feed pane [[3]][u3] | 2 (list-detail shows both) [[2]][u2] |
| Large | 1200–1599 dp | Large tablets | Rail that can expand into a full navigation panel [[8]][u8] | 2 |
| Extra-large | ≥ 1600 dp | Desktop displays | same | 2 (3 *(recollection)*) |

| Height class | Range | What it represents [[1]][u1] |
|---|---|---|
| Compact | < 480 dp | 99.78 % of phones in landscape |
| Medium | 480–899 dp | 96.56 % of tablets in landscape, 97.59 % of phones in portrait |
| Expanded | ≥ 900 dp | 94.25 % of tablets in portrait |

- Height matters once: a phone in landscape is medium **width** but compact **height**, "in which case two pane layouts are not practical" [[1]][u1]. The default navigation rule uses the bar "if the width or height is compact" [[3]][u3].
- Large and extra-large were added "to better target desktop and connected displays"; Material's own layout page maps only compact / medium / expanded [[1]][u1].
- The bar holds **3–5** destinations and "translates to the navigation rail for large screens" [[4]][u4]. IronLog's 4 tabs move across unchanged.
- Order of work: "first optimize your layout for the expanded width… Then decide what layout makes sense for the medium width" [[1]][u1].
- Compact margin is **16 dp**, and "margins should adapt to accommodate larger screens" [[5]][u5]. Material's per-class margin table (24 dp from medium up) is *(recollection)*; I could not open m3.material.io.

### Apple HIG *(guideline)*

- Two classes per axis, **compact** and **regular**; the system sets them from device, window and multitasking state. The page gives behaviour, not pixel thresholds [[12]][u12].
- "Don't change your app's functionality based on the space it occupies. However, you can change the amount of functionality that's visible… Consider taking advantage of larger spaces to switch from a tab bar to a sidebar" [[12]][u12].
- iPad: the tab bar sits **near the top** of the screen and can convert to a sidebar; "Prefer a tab bar for navigation"; a sidebar "requires a large amount of vertical and horizontal space" and should show at most **2 levels** [[15]][u15] [[13]][u13].
- Split view: use in a regular, not compact, width; iPad uses 2 or 3 panes; "account for narrow, compact, and intermediate window widths" because iPad windows resize freely; keep the current selection highlighted in each pane; give panes sensible minimum and maximum sizes [[14]][u14].
- macOS: "consider automatically hiding and revealing a sidebar when its container window resizes"; "avoid putting critical information or actions at the bottom of a sidebar" because the bottom edge is often off-screen [[13]][u13].

### Windows / Fluent *(guideline)*

| Class | Width | Typical device [[23]][u23] | `NavigationView` in Auto mode [[24]][u24] | List/details [[25]][u25] |
|---|---|---|---|---|
| Small | ≤ 640 epx | (small windows; TVs at distance) | **Minimal**: only a menu button | Stacked (320–640 epx) |
| Medium | 641–1007 epx | Tablets | **Compact**: icon-only left pane | Side by side (≥ 641 epx) |
| Large | ≥ 1008 epx | PCs, laptops (1024×640, 1366×768, 1920×1080) | **Expanded** left pane with labels | Side by side |

- Left navigation suits **5–10** equally important categories; top navigation suits **5 or fewer** [[24]][u24]. Content margins: **12 px** in Minimal mode, **24 px** otherwise [[24]][u24].
- Sizes, margins and positions in multiples of **4 epx** so they stay sharp at 125 %, 150 %, 175 % scaling [[23]][u23].
- Six named techniques for width changes: reposition, resize, reflow, show/hide, replace, re-architect [[26]][u26].

### Web norms

| Framework | Breakpoints (px) |
|---|---|
| Bootstrap 5.3 [[35]][u35] | 576 · 768 · 992 · 1200 · 1400 |
| Tailwind [[36]][u36] | 640 · 768 · 1024 · 1280 · 1536 |
| WCAG 1.4.10 Reflow [[32]][u32] | Content must work at **320 CSS px** wide (= a 1280 px window at 400 % zoom) |

**Reading across all four:** a "phone" layout below about **600–640**, a "two-pane capable" layout from about **840–1008**, and a "roomy desktop" layout from about **1200–1280** *(analysis)*.

---

## 2. Canonical layouts, and what happens to sheets, dialogs and full-screen pushes

| Layout | Fits when | On a small window | On a large window | Source |
|---|---|---|---|---|
| **List-detail** | Items in a list each have more information that makes sense on its own (messages, contacts, history) | One pane at a time; back returns to the list | Both panes; the list marks the selected item; with nothing selected, a placeholder detail | [[2]][u2] |
| **Supporting pane** | Secondary content only makes sense next to the main content (tools, related items, comments) | Below the main content or in a bottom sheet | Side by side: **70 / 30** at expanded, **50 / 50** at medium; "typically about two thirds" for the main area | [[2]][u2] |
| **Feed** | Many equivalent cards | One scrolling column | Grid; set a **minimum cell width** (example: 180 dp) and let the column count follow; headers span the full width | [[2]][u2] |

- State must survive the switch: widen while a detail is open → both panes show and the list highlights that item; narrow while both are open → the **detail** stays, the list hides [[2]][u2].
- Desktop extra: panes should be collapsible and resizable by dragging the divider [[9]][u9]; the divider stays visible at every size [[14]][u14].

| Phone pattern | On a large window | Source |
|---|---|---|
| Bottom sheet, full width | "Bottom sheets are not full width on large screens. (Apply a maximum width to avoid stretching.)" | [[8]][u8] |
| Bottom sheet that supports the screen behind it | Becomes the supporting pane, or a side sheet; trailing panels "open by default on desktop screen sizes; closed, on smaller screens" | [[2]][u2] [[8]][u8] |
| Modal sheet (short task) | iPad: page / form sheet, **centred** over a dimmed background. macOS: a card floating on the parent window; "avoid displaying a sheet that emerges from the bottom edge of a window"; don't cover most of the window | [[16]][u16] |
| Full-screen push | "Small edit menus or modals don't cover the entire screen and maintain context"; iPad: minimise "modal interfaces and full-screen transitions"; macOS: "fewer nested levels… less need for modality" | [[8]][u8] [[21]][u21] [[20]][u20] |
| Full-width primary button | "Buttons are not full width on large screens"; same for text fields | [[8]][u8] |
| Long-press menu | Context menu on right-click, shown "next to the item the user selected" | [[8]][u8] |
| FAB / one big action | Still one highest-importance action at a time [[4]][u4]. On Material rails the FAB sits at the top of the rail *(recollection)* | [[4]][u4] |

A full-screen flow is still right when the task wants no distraction: Apple suggests full-screen modal views for "multistep tasks" and immersive content [[16]][u16]. A running workout session is such a task *(analysis)*.

---

## 3. Content width and spare space

- **Line length.** WCAG 1.4.8 (AAA): "Width is no more than 80 characters or glyphs" [[30]][u30]. Baymard: optimum **50–75** characters; beyond that the eye loses the start of the next line; cap with about `70ch` / `34em` [[33]][u33]. Apple ships a *readable content guide* for exactly this: a width "that can easily be read without forcing users to move their head", used for a single column, or as the column width when there are several [[22]][u22].
- **In dp:** an average character is about half the font size, so 80 characters at 16 px ≈ **640 dp**, 65 characters ≈ **520 dp** *(analysis)*. IronLog's 390 dp phone column already holds about 45 characters per line.
- **Margins.** 16 dp at compact, growing with the window [[5]][u5]; Windows 12 px (small) / 24 px (larger) [[24]][u24].
- **Controls do not stretch.** Buttons, text fields and sheets get a maximum width [[8]][u8]. A stretched image must not be upscaled or cropped [[8]][u8].
- **Very wide windows:** "prefer to keep content horizontally centered at very large sizes" (Apple, written for visionOS windows) [[12]][u12]; set a maximum size for panes "to keep large layouts from becoming too unwieldy" [[12]][u12].

**Why a stretched phone column looks wrong** *(analysis, from the sources above)*

1. Lines pass 80 characters, or (worse for IronLog) a row's label sits at the far left and its value at the far right with 800+ px of nothing between them; the eye has to track across.
2. Full-width 56 dp buttons and sheets become 1,500 px bars; the checklist calls this out by name [[8]][u8].
3. Density collapses: one phone screen of content on a 24-inch display. NN/g observed more scrolling, more to remember between viewports, and an "illusion of completeness" (users thinking the page had ended) [[34]][u34].
4. The opposite failure is a phone-shaped column floating in an empty window: nothing is stretched, but the spare 70 % of the window does no work. NN/g's advice is to "keep critical, related content grouped together in the same viewport" [[34]][u34].

**What to do with spare width, in order** *(analysis, combining [[2]][u2] [[8]][u8] [[20]][u20])*: (1) show a second pane that removes a navigation step; (2) reflow equal cards into a 2–3 column grid; (3) only when neither applies (a form, a wizard step, a settings page), centre one column with a maximum width.

---

## 4. Desktop input and window behaviour

| Topic | What the guidelines say | Source |
|---|---|---|
| **Hover** | "Actionable UI elements have hover states… to indicate to mouse and trackpad users that the elements are interactive." Hover may also reveal tooltips and previews. Never the only way to reach something *(analysis: touch has no hover)* | [[8]][u8] [[9]][u9] [[29]][u29] |
| **Hover effects** | Custom elements that behave like standard ones should get the standard pointer effect, or "people might think they're broken"; no purely decorative effects | [[18]][u18] |
| **Cursor** | Hand over clickable things, I-beam over text, resize arrows on dividers | [[11]][u11] [[9]][u9] |
| **Scrolling** | Wheel and trackpad scroll every list; "App displays a scrollbar while content is being scrolled by a mouse or trackpad" | [[7]][u7] [[9]][u9] |
| **Tab / arrows** | Tab cycles "all interactive elements… in the logical reading order"; arrows move inside a group (a row, a grid, a slider changes value); focus is trapped inside a modal | [[10]][u10] [[28]][u28] |
| **Focus** | A visible, consistent focus indicator on every interactive element, custom-drawn ones included; set initial focus so the user "can start typing right away" | [[8]][u8] [[9]][u9] |
| **Esc / Enter** | Esc "closes modals, dialogs, pop-ups, and menus", clears search, cancels focus. Enter submits | [[8]][u8] |
| **Shortcuts** | Support the conventional ones (copy, paste, undo, redo); add custom ones for frequent actions, never repurpose a standard one | [[8]][u8] [[19]][u19] |
| **Right-click** | Opens a context menu on the item | [[8]][u8] [[29]][u29] |
| **Target size** | Touch: **48 dp** (Android), **40 × 40 epx ≈ 7.5 mm** (Windows), 44 pt (Apple, in ui-research). Pointer minimum: **24 × 24 CSS px** (WCAG 2.5.8, AA) or 24 px of clear space around it | [[8]][u8] [[27]][u27] [[31]][u31] |
| **Density** | Pointer hit area should "match visual target sizes" (no big invisible padding). iPad: "use viewing distance and input mode to… determine the size and density". Mac with touch: keep "control size and density the same… optimized for keyboard and pointing device" | [[9]][u9] [[21]][u21] [[20]][u20] |
| **Zoom / text size** | Ctrl + wheel zooms content; layouts must survive larger text | [[8]][u8] [[12]][u12] |

**What users expect of a desktop window**

- **Free resizing**, and a layout that follows it live; "don't use minimum and maximum sizes as a way to prevent resizing" [[12]][u12] [[17]][u17].
- **A minimum size** so elements never overlap [[17]][u17]. Windows lists 320 epx as the narrowest list/details width [[25]][u25]; WCAG's reflow floor is 320 px [[32]][u32].
- **A sensible first size.** Apple (visionOS): "choose an initial window size that minimizes empty areas within it" [[17]][u17]. Windows' reference window sizes for PCs start at **1024 × 640** and **1366 × 768** [[23]][u23]. IronLog's current 390 × 844 default is **taller than a 768-px-high laptop screen** *(analysis)*.
- **Size and position remembered.** iPadOS: "the system remembers window size and placement even when an app is closed" [[17]][u17]; Qt: "users normally expect an application to remember its settings (window sizes and positions…)" [[52]][u52].
- **Maximise and full screen work**, with content centred or paned rather than stretched [[20]][u20] [[12]][u12].

---

## 5. Real apps

| App | What it does across phone and desktop | Evidence |
|---|---|---|
| **Telegram Desktop** *(vendor)* | Two columns (chat list + chat). Since "compact mode", "you can resize the window so that only a single column remains" — list-detail collapsing to the phone layout | [[37]][u37] |
| **Spotify desktop** *(vendor)* | Three resizable regions: **Your Library** on the left, content in the middle, **Now Playing** on the right. The library collapses to icons only; both side panels "can… be resized". A supporting pane, not a stretched phone screen | [[38]][u38] |
| **Todoist** *(vendor)* | Same app on web, macOS, Windows, iOS, Android. Sidebar toggles with **M**; **Q** = quick add, **/** or **F** = search; shortcut tables per platform | [[40]][u40] |
| **Notion** *(vendor)* | Left sidebar opens and closes with a button or **Ctrl/Cmd + \\** | [[41]][u41] |
| **Things** *(vendor)* | iPad has a sidebar next to the to-do list; the iPhone has one column; hardware-keyboard shortcuts on mobile devices | [[44]][u44] |
| **Hevy** *(vendor)* | Phone app for logging. The web version is pitched as a second, bigger view: "a big screen view of your routines, exercise progress, and… your friend's workouts" — planning and review on desktop, logging on the phone | [[39]][u39] |
| **TrainingPeaks** *(vendor, from search summaries of its help centre)* | Web: a dashboard of 30+ charts added from a library panel and arranged by the user, plus a calendar. Phone: a simpler chart list with add / remove / reorder. Some editing is web-only | [[42]][u42] |
| **Garmin Connect** *(vendor, search summary)* | Custom performance dashboards are built on the desktop site and viewed on the phone | [[43]][u43] |
| Strava web, Google Calendar, Google Keep *(recollection)* | Strava web: three columns (profile and stats, feed, challenges). Calendar: left mini-month + calendar list, main grid, optional right side panel. Keep: card grid whose column count follows the width | — |
| Strong, Fitbod | I found no confirmed web or desktop version of either | — |

**Patterns that repeat** *(analysis)*

1. **Navigation moves to the left edge** and can collapse to icons (Spotify, Todoist, Notion, Windows `NavigationView`).
2. **The middle is the phone screen; the extra panes are what the phone hides behind a tap** (Telegram's chat, Spotify's Now Playing).
3. **Narrow the window and you get the phone app back** (Telegram compact mode).
4. **Fitness apps split the jobs**: log on the phone, plan and analyse on the big screen (Hevy, TrainingPeaks, Garmin). Desktop IronLog use is likely Progress, Log history and planning, not set logging *(analysis)*.
5. **Keyboard shortcuts for the top 3–5 actions** (Todoist: add, search, toggle sidebar).

**Common failures**

| Failure | Why it is a failure |
|---|---|
| Phone UI stretched to the window | Full-width sheets, buttons, fields; lines > 80 characters [[8]][u8] [[30]][u30]; low density, more scrolling [[34]][u34] |
| Phone-shaped column in an empty window | Android's lowest tier already requires the app to fill the window and not be letterboxed [[6]][u6] [[7]][u7]; the space could remove navigation steps [[20]][u20] |
| Bottom tab bar on a 1,900 px window | Named "Don't" [[4]][u4]; targets end up far apart and far from the content |
| Touch-sized everything with a mouse | Qt and Material both ship a dense variant for desktop [[55]][u55]; Apple keeps Mac density for pointer input [[20]][u20] |
| No hover, no focus ring, Esc does nothing | Fails Android tier 2 [[8]][u8] |
| Fixed-size or non-resizable window | Against Apple window guidance [[12]][u12] [[17]][u17] |
| Layout chosen by "is this a desktop build?" | All three platforms say to use the window size [[1]][u1] [[12]][u12] [[23]][u23] |

---

## 6. Qt Quick specifics

Docs checked on doc.qt.io/qt-6 (shows 6.12.1); IronLog builds with 6.11 — recheck anything marked *since 6.12*.

| Need | Qt part | Notes | Source |
|---|---|---|---|
| Switch layout by width | Bindings on layout properties (`columns: width < 300 ? 1 : 2`), or `states` with `when: width < …` | Qt's own first two techniques; enough when the item hierarchy stays the same | [[45]][u45] |
| Same items in two different hierarchies | `LayoutItemProxy { target: item }` | Since Qt **6.6**. Lets one item appear in a phone layout and a desktop layout; only the visible layout's proxy controls it. **"Technology preview… might be subject to change or removal"** | [[45]][u45] [[46]][u46] |
| Bigger restructuring | Separate components + `Loader`; "the contents of an entire page in a smaller device could form a component element of a layout in a larger device" (the email list + viewer example) | Qt's scalability guide; this is list-detail | [[60]][u60] |
| Max content width | `Layout.maximumWidth` + `Layout.alignment: Qt.AlignHCenter` | Standard Layout attached properties | [[61]][u61] |
| Resizable panes | `SplitView` with `SplitView.minimumWidth` / `preferredWidth` / `fillWidth`; `saveState()` / `restoreState()` so "the user's preferred sizes [are] remembered across sessions" | | [[47]][u47] |
| Side panel instead of bottom sheet | `Drawer` on `Qt.RightEdge`; "a non-closable persistent side panel by making the Drawer non-modal and non-interactive" | Same content component, different container | [[59]][u59] |
| Hover + cursor | `HoverHandler { cursorShape: Qt.PointingHandCursor }`; controls have `hovered` and `hoverEnabled`, default `Application.styleHints.useHoverEffects` (true on desktop with a mouse) | Custom chips and cards need their own hover look | [[48]][u48] [[58]][u58] [[56]][u56] |
| Shortcuts | `Shortcut { sequences: [StandardKey.…] }`, with a `context` | Use `StandardKey` so Ctrl/Cmd follow the platform | [[49]][u49] |
| Tab and arrow keys | `activeFocusOnTab` (default **false** on plain Items), `KeyNavigation.tab/left/right…` | Custom items are skipped by Tab unless set. `styleHints.tabFocusBehavior` exists but "do not bind this value in QML" | [[62]][u62] [[63]][u63] [[56]][u56] |
| Scrollbars | `ScrollBar.vertical: ScrollBar {}` on any `Flickable`; `policy` AsNeeded / AlwaysOn; styles may make them transient | Arrow-key scrolling is not automatic: "ScrollBar does not filter key events" | [[50]][u50] |
| Min size, maximise | `Window.minimumWidth` / `minimumHeight`, `visibility`, `showMaximized()` | | [[57]][u57] |
| Remember geometry | `Settings { property alias x: window.x; … width; height }` (QtCore `Settings`, since 6.5) | The doc's own example. Maximised state and off-screen positions need extra care *(analysis)* | [[52]][u52] |
| Density | Material **Dense** variant: "recommended… on desktop platforms"; smaller control heights and fonts | Set by env var or `qtquickcontrols2.conf` (`Variant=Dense`), so it is a start-up choice per platform, not a live switch *(analysis)* | [[55]][u55] |
| High DPI | Qt works in device-independent pixels; scale factor per screen; fractional factors (125 %, 150 %) are common on Windows, a rounding policy exists | Keep sizes on a 4-px grid [[23]][u23] to stay crisp | [[51]][u51] |

**WebAssembly**

- The page's container element is the app's **screen**; "non-fullscreen windows get window decorations" drawn by Qt inside the page [[54]][u54]. So the window should be shown full-screen/maximised in the container, and its size is the browser viewport — the user resizes the browser, not an app window *(analysis)*.
- The same build runs in desktop browsers and "mobile browsers such as mobile Safari and Android Chrome" [[54]][u54]. Only the viewport width and the input events tell them apart; whether `useHoverEffects` is right on a phone browser is *(unverified)*.
- Window geometry is not worth saving on the web. Other settings can persist through `QSettings` (`WebLocalStorageFormat`, up to 5 MiB) [[53]][u53].
- Browser shortcuts (Ctrl+W, Ctrl+T, F5…) belong to the browser; pick app shortcuts that do not collide *(analysis)*.

**Android tablets, foldables, landscape**

- The window can change class at any time: rotation, split-screen, folding, desktop windowing [[1]][u1]. Scroll position, typed text and the selected item must survive it [[7]][u7].
- Phone landscape = compact height: keep the bottom bar or a rail, no two panes [[1]][u1] [[3]][u3].
- Test sizes Google names: 802 × 802 dp (foldable), 1024 × 768, 1024 × 640 (8-inch tablet), 1280 × 800, 1600 × 900 [[6]][u6].
- A tablet with a keyboard and mouse attached is judged by the same hover / Tab / Esc checklist [[8]][u8].

---

## 7. What belongs side by side on a wide screen

| Pairing | Canonical layout | Why the guidance supports it | Source |
|---|---|---|---|
| **History list + the selected day or session** | List-detail | The detail "is meaningful even without the primary content"; removes one push per item; "one-click access" | [[2]][u2] |
| **Settings list + the selected settings page** | List-detail | Same; Apple's and Windows' own settings apps use it *(recollection)* | [[14]][u14] [[25]][u25] |
| **Main task + its helper** (plan + "Why?" or swap choices; a chart + its exercise picker; exercise + how-to) | Supporting pane, 70 / 30 | Secondary content "is meaningful only in relation to the primary content"; on a phone it is a bottom sheet | [[2]][u2] |
| **Several charts or stat cards** | Feed grid | "Equivalent content elements in a configurable grid"; related numbers in one viewport cut scrolling and memory load | [[2]][u2] [[34]][u34] |
| **Dashboard of today + week + progress** | Feed grid with spans | "Attention is drawn to elements by making them larger than nearby elements"; TrainingPeaks and Garmin build desktop dashboards this way | [[2]][u2] [[42]][u42] [[43]][u43] |

- Keep what must be **compared** in one viewport (two trends, this week vs last) [[34]][u34]. The existing rule "two small charts, never one chart with two y-axes" ([`ui-research.md`](ui-research.md)) fits a 2-column grid directly *(analysis)*.
- Do **not** put two unrelated primary tasks side by side: each pane pair has one primary and one dependent [[2]][u2].
- A minimum card width (Google's example: 180 dp per cell [[2]][u2]) plus a maximum (about 640 dp for text, section 3) gives the column count without device checks *(analysis)*.

---

## What this means for IronLog

Kind: **G** = a guideline states it · **S** = my own design suggestion built on the evidence.

| | Recommendation | Kind | Evidence |
|---|---|---|---|
| **Do** | Pick the layout from the **window's width and height**, live, on every platform. No "desktop build" layout | G | [[1]][u1] [[12]][u12] [[23]][u23] |
| **Do** | Three width classes: **< 600** phone (bottom bar, sheets, one column) · **600–839** rail + one wider column or a 2-column grid · **≥ 840** rail + two panes. Treat height **< 480** as phone layout | G (numbers), S (mapping) | [[1]][u1] [[3]][u3] |
| **Do** | Move the rail threshold from 840 to **600 dp** (keeping the bar when height < 480). Reconcile the two existing figures ("≥ 840" in the ui-spec, "> ~600" in ui-research) | G | [[3]][u3] [[4]][u4] |
| **Do** | Cap every single column: text and card columns **≤ 640 dp**, forms and wizard steps about **480–560 dp**, centred | G (80 characters), S (dp values) | [[30]][u30] [[33]][u33] [[22]][u22] |
| **Do** | Cap sheets, primary buttons and text fields; from 840 dp show short-task sheets as a **side panel** or a **centred dialog** | G | [[8]][u8] [[16]][u16] |
| **Do** | Use list-detail for Log and Settings, a supporting pane for Why? / Swap / how-to, a card grid for Progress and Today | G (patterns), S (which screen) | [[2]][u2] |
| **Do** | Desktop input pass: hover state + hand cursor on everything clickable, visible focus ring, Tab order, Esc closes sheets and overlays, Enter confirms, wheel scrolling with a visible scrollbar | G | [[8]][u8] [[9]][u9] [[10]][u10] |
| **Do** | Windows window: default about **1100 × 760**, minimum about **360 × 560**, resizable, geometry saved with `Settings` | G (remember, resize, min size), S (numbers) | [[17]][u17] [[23]][u23] [[52]][u52] |
| **Do** | Keep state across class changes (selected item, scroll, typed text) | G | [[2]][u2] [[7]][u7] |
| **Don't** | Stretch the phone column, or leave a 390 dp column alone in a wide window | G | [[8]][u8] [[34]][u34] [[6]][u6] |
| **Don't** | Keep the bottom tab bar at ≥ 840 dp | G | [[4]][u4] |
| **Don't** | Shrink touch targets on Android or the phone web app: 48 dp stays. Only pointer-only layouts may go denser, never below 24 px | G | [[8]][u8] [[31]][u31] |
| **Don't** | Make hover or right-click the only way to reach an action | S | touch has neither; G7 in ui-research |
| **Don't** | Build the layout on `LayoutItemProxy` alone without a fallback plan: it is still a technology preview | G (Qt's own warning) | [[45]][u45] |
| **Maybe** | A third class at **≥ 1200 dp**: rail expands to labelled navigation, Progress grid goes to 3 columns | G (optional) | [[1]][u1] [[8]][u8] |
| **Maybe** | Material **Dense** variant for the Windows build only. It is a start-up setting and the same window can be touched on a 2-in-1, so test before adopting | G (Qt recommends), S (caution) | [[55]][u55] [[20]][u20] |
| **Maybe** | Keep the guided session as a centred, capped full-window view on desktop instead of paning it; desktop is for planning and review | S | [[16]][u16] [[39]][u39] |
| **Maybe** | 3–5 shortcuts shown in tooltips (new entry, search, switch tab 1–4, the existing Ctrl+Enter) | S | [[40]][u40] [[19]][u19] |
| **Maybe** | Draggable `SplitView` divider between list and detail, saved with `saveState()` | G (desktop tier 1), S (priority: low) | [[9]][u9] [[47]][u47] |

---

## What I could not verify

- **m3.material.io would not open** (the site needs scripts; plain requests returned 404 or an empty shell). So Material's own per-class tables — margins and gutters (16 dp compact, 24 dp above), recommended pane counts, the rail's width, the bottom sheet's maximum width, side-sheet rules, FAB placement on a rail — are *(recollection)* or missing. The breakpoints and navigation rules above come from developer.android.com, which states they map to Material's guidance [[1]][u1].
- **Apple gives no numeric breakpoints** for compact vs regular on the HIG Layout page; I did not check the per-device tables. The HIG pages were read through Apple's JSON data feed for the same URLs, not the rendered pages.
- **Windows:** I could not find the current page for standard vs compact control density (40 vs 32 epx is *(recollection)*), nor an official minimum window size.
- **Apps:** nothing was run. Strava web, Google Calendar and Google Keep rows are *(recollection)*. TrainingPeaks [[42]][u42] and Garmin [[43]][u43] details come from search-result summaries of those pages, not from reading the pages in full. Apple Fitness / Health on iPad: no official description of the layout found. Strong and Fitbod: no web or desktop version confirmed. Hevy's web app: only the vendor's one-line description; whether a workout can be logged live in the browser is unconfirmed.
- **Qt on WebAssembly:** that the default generated `app.html` makes the container fill the whole tab, and how `useHoverEffects`, hover and right-click behave in mobile Safari, need a test on the real build. The Qt pages read were the 6.12.1 versions.
- **The dp values for column width** (640, 520, 480–560) and the default / minimum window sizes are my arithmetic and suggestions, not guideline numbers.
- NN/g's content-dispersion study is 13 qualitative sessions on **web pages**, not apps; treat it as direction, not measurement.

---

## Sources

**Android / Material**

1. [Android Developers — Use window size classes](https://developer.android.com/develop/ui/compose/layouts/adaptive/use-window-size-classes)
2. [Android Developers — Canonical layouts](https://developer.android.com/develop/ui/compose/layouts/adaptive/canonical-layouts)
3. [Android Developers — Build adaptive navigation](https://developer.android.com/develop/ui/compose/layouts/adaptive/build-adaptive-navigation)
4. [Android Developers — Layouts and navigation patterns](https://developer.android.com/design/ui/mobile/guides/layout-and-content/layout-and-nav-patterns)
5. [Android Developers — Content structure (margins, columns)](https://developer.android.com/design/ui/mobile/guides/layout-and-content/content-structure)
6. [Android Developers — Adaptive app quality guidelines](https://developer.android.com/docs/quality-guidelines/large-screen-app-quality)
7. [Android Developers — Tier 3, Adaptive ready](https://developer.android.com/docs/quality-guidelines/adaptive-app-quality/tier-3)
8. [Android Developers — Tier 2, Adaptive optimized](https://developer.android.com/docs/quality-guidelines/adaptive-app-quality/tier-2)
9. [Android Developers — Tier 1, Desktop experience](https://developer.android.com/docs/quality-guidelines/adaptive-app-quality/experiences/desktop)
10. [Android Developers — Desktop: keyboard interaction](https://developer.android.com/design/ui/desktop/guides/interaction/keyboard)
11. [Android Developers — Desktop: cursors](https://developer.android.com/design/ui/desktop/guides/interaction/cursors)

**Apple**

12. [Apple HIG — Layout](https://developer.apple.com/design/human-interface-guidelines/layout)
13. [Apple HIG — Sidebars](https://developer.apple.com/design/human-interface-guidelines/sidebars)
14. [Apple HIG — Split views](https://developer.apple.com/design/human-interface-guidelines/split-views)
15. [Apple HIG — Tab bars](https://developer.apple.com/design/human-interface-guidelines/tab-bars)
16. [Apple HIG — Sheets](https://developer.apple.com/design/human-interface-guidelines/sheets)
17. [Apple HIG — Windows](https://developer.apple.com/design/human-interface-guidelines/windows)
18. [Apple HIG — Pointing devices](https://developer.apple.com/design/human-interface-guidelines/pointing-devices)
19. [Apple HIG — Keyboards](https://developer.apple.com/design/human-interface-guidelines/keyboards)
20. [Apple HIG — Designing for macOS](https://developer.apple.com/design/human-interface-guidelines/designing-for-macos)
21. [Apple HIG — Designing for iPadOS](https://developer.apple.com/design/human-interface-guidelines/designing-for-ipados)
22. [Apple Developer — UIView.readableContentGuide](https://developer.apple.com/documentation/uikit/uiview/readablecontentguide)

**Microsoft**

23. [Microsoft Learn — Screen sizes and breakpoints](https://learn.microsoft.com/en-us/windows/apps/design/layout/screen-sizes-and-breakpoints-for-responsive-design)
24. [Microsoft Learn — NavigationView](https://learn.microsoft.com/en-us/windows/apps/design/controls/navigationview)
25. [Microsoft Learn — List/details pattern](https://learn.microsoft.com/en-us/windows/apps/design/controls/list-details)
26. [Microsoft Learn — Responsive design techniques](https://learn.microsoft.com/en-us/windows/apps/design/layout/responsive-design)
27. [Microsoft Learn — Targeting (touch target size)](https://learn.microsoft.com/en-us/windows/apps/design/input/guidelines-for-targeting)
28. [Microsoft Learn — Keyboard interactions](https://learn.microsoft.com/en-us/windows/apps/design/input/keyboard-interactions)
29. [Microsoft Learn — Mouse interactions](https://learn.microsoft.com/en-us/windows/apps/design/input/mouse-interactions)

**Web, accessibility, usability**

30. [W3C — Understanding SC 1.4.8 Visual Presentation](https://www.w3.org/WAI/WCAG22/Understanding/visual-presentation.html)
31. [W3C — Understanding SC 2.5.8 Target Size (Minimum)](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html)
32. [W3C — Understanding SC 1.4.10 Reflow](https://www.w3.org/WAI/WCAG22/Understanding/reflow.html)
33. [Baymard Institute — Line length and readability](https://baymard.com/blog/line-length-readability)
34. [NN/g — Content dispersion: mobile-first designs on desktop](https://www.nngroup.com/articles/content-dispersion/)
35. [Bootstrap 5.3 — Breakpoints](https://getbootstrap.com/docs/5.3/layout/breakpoints/)
36. [Tailwind CSS — Responsive design](https://tailwindcss.com/docs/responsive-design)

**Apps**

37. [Telegram — Telegram Desktop adds compact mode](https://telegram.org/blog/desktop-compact) *(vendor)*
38. [Spotify Newsroom — Desktop redesign: Your Library and Now Playing](https://newsroom.spotify.com/2023-06-20/spotify-desktop-experience-redesign-your-library-now-playing-views-customize/) *(vendor)*
39. [Hevy — home page ("Also on desktop")](https://www.hevyapp.com/) *(vendor)*
40. [Todoist — Use keyboard shortcuts](https://www.todoist.com/help/articles/use-keyboard-shortcuts-in-todoist-Wyovn2) *(vendor)*
41. [Notion — Navigate with the sidebar](https://www.notion.com/help/navigate-with-the-sidebar) *(vendor)*
42. [TrainingPeaks Help — Adding a chart to your dashboard](https://help.trainingpeaks.com/hc/en-us/articles/115004963667-Adding-a-Chart-to-Your-Dashboard) *(vendor; read as a search summary)*
43. [Garmin — What is the Garmin Connect+ performance dashboard?](https://www.garmin.com/en-AU/blog/?p=3625) *(vendor; read as a search summary)*
44. [Things Support — Headings (sidebar on iPad, hardware keyboard)](https://culturedcode.com/things/support/articles/2803577/) *(vendor)*

**Qt**

45. [Qt docs — Qt Quick Responsive Layouts](https://doc.qt.io/qt-6/qtquicklayouts-responsive.html)
46. [Qt docs — LayoutItemProxy](https://doc.qt.io/qt-6/qml-qtquick-layouts-layoutitemproxy.html)
47. [Qt docs — SplitView](https://doc.qt.io/qt-6/qml-qtquick-controls-splitview.html)
48. [Qt docs — HoverHandler](https://doc.qt.io/qt-6/qml-qtquick-hoverhandler.html)
49. [Qt docs — Shortcut](https://doc.qt.io/qt-6/qml-qtquick-shortcut.html)
50. [Qt docs — ScrollBar](https://doc.qt.io/qt-6/qml-qtquick-controls-scrollbar.html)
51. [Qt docs — High DPI](https://doc.qt.io/qt-6/highdpi.html)
52. [Qt docs — Settings QML type](https://doc.qt.io/qt-6/qml-qtcore-settings.html)
53. [Qt docs — QSettings (WebAssembly formats)](https://doc.qt.io/qt-6/qsettings.html)
54. [Qt docs — Qt for WebAssembly](https://doc.qt.io/qt-6/wasm.html)
55. [Qt docs — Material style (Dense variant)](https://doc.qt.io/qt-6/qtquickcontrols-material.html)
56. [Qt docs — QStyleHints](https://doc.qt.io/qt-6/qstylehints.html)
57. [Qt docs — Window QML type](https://doc.qt.io/qt-6/qml-qtquick-window.html)
58. [Qt docs — Control (hoverEnabled)](https://doc.qt.io/qt-6/qml-qtquick-controls-control.html)
59. [Qt docs — Drawer](https://doc.qt.io/qt-6/qml-qtquick-controls-drawer.html)
60. [Qt docs — Scalability](https://doc.qt.io/qt-6/scalability.html)
61. [Qt docs — Layout attached properties](https://doc.qt.io/qt-6/qml-qtquick-layouts-layout.html)
62. [Qt docs — Item (activeFocusOnTab)](https://doc.qt.io/qt-6/qml-qtquick-item.html)
63. [Qt docs — KeyNavigation](https://doc.qt.io/qt-6/qml-qtquick-keynavigation.html)

[u1]: https://developer.android.com/develop/ui/compose/layouts/adaptive/use-window-size-classes
[u2]: https://developer.android.com/develop/ui/compose/layouts/adaptive/canonical-layouts
[u3]: https://developer.android.com/develop/ui/compose/layouts/adaptive/build-adaptive-navigation
[u4]: https://developer.android.com/design/ui/mobile/guides/layout-and-content/layout-and-nav-patterns
[u5]: https://developer.android.com/design/ui/mobile/guides/layout-and-content/content-structure
[u6]: https://developer.android.com/docs/quality-guidelines/large-screen-app-quality
[u7]: https://developer.android.com/docs/quality-guidelines/adaptive-app-quality/tier-3
[u8]: https://developer.android.com/docs/quality-guidelines/adaptive-app-quality/tier-2
[u9]: https://developer.android.com/docs/quality-guidelines/adaptive-app-quality/experiences/desktop
[u10]: https://developer.android.com/design/ui/desktop/guides/interaction/keyboard
[u11]: https://developer.android.com/design/ui/desktop/guides/interaction/cursors
[u12]: https://developer.apple.com/design/human-interface-guidelines/layout
[u13]: https://developer.apple.com/design/human-interface-guidelines/sidebars
[u14]: https://developer.apple.com/design/human-interface-guidelines/split-views
[u15]: https://developer.apple.com/design/human-interface-guidelines/tab-bars
[u16]: https://developer.apple.com/design/human-interface-guidelines/sheets
[u17]: https://developer.apple.com/design/human-interface-guidelines/windows
[u18]: https://developer.apple.com/design/human-interface-guidelines/pointing-devices
[u19]: https://developer.apple.com/design/human-interface-guidelines/keyboards
[u20]: https://developer.apple.com/design/human-interface-guidelines/designing-for-macos
[u21]: https://developer.apple.com/design/human-interface-guidelines/designing-for-ipados
[u22]: https://developer.apple.com/documentation/uikit/uiview/readablecontentguide
[u23]: https://learn.microsoft.com/en-us/windows/apps/design/layout/screen-sizes-and-breakpoints-for-responsive-design
[u24]: https://learn.microsoft.com/en-us/windows/apps/design/controls/navigationview
[u25]: https://learn.microsoft.com/en-us/windows/apps/design/controls/list-details
[u26]: https://learn.microsoft.com/en-us/windows/apps/design/layout/responsive-design
[u27]: https://learn.microsoft.com/en-us/windows/apps/design/input/guidelines-for-targeting
[u28]: https://learn.microsoft.com/en-us/windows/apps/design/input/keyboard-interactions
[u29]: https://learn.microsoft.com/en-us/windows/apps/design/input/mouse-interactions
[u30]: https://www.w3.org/WAI/WCAG22/Understanding/visual-presentation.html
[u31]: https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html
[u32]: https://www.w3.org/WAI/WCAG22/Understanding/reflow.html
[u33]: https://baymard.com/blog/line-length-readability
[u34]: https://www.nngroup.com/articles/content-dispersion/
[u35]: https://getbootstrap.com/docs/5.3/layout/breakpoints/
[u36]: https://tailwindcss.com/docs/responsive-design
[u37]: https://telegram.org/blog/desktop-compact
[u38]: https://newsroom.spotify.com/2023-06-20/spotify-desktop-experience-redesign-your-library-now-playing-views-customize/
[u39]: https://www.hevyapp.com/
[u40]: https://www.todoist.com/help/articles/use-keyboard-shortcuts-in-todoist-Wyovn2
[u41]: https://www.notion.com/help/navigate-with-the-sidebar
[u42]: https://help.trainingpeaks.com/hc/en-us/articles/115004963667-Adding-a-Chart-to-Your-Dashboard
[u43]: https://www.garmin.com/en-AU/blog/?p=3625
[u44]: https://culturedcode.com/things/support/articles/2803577/
[u45]: https://doc.qt.io/qt-6/qtquicklayouts-responsive.html
[u46]: https://doc.qt.io/qt-6/qml-qtquick-layouts-layoutitemproxy.html
[u47]: https://doc.qt.io/qt-6/qml-qtquick-controls-splitview.html
[u48]: https://doc.qt.io/qt-6/qml-qtquick-hoverhandler.html
[u49]: https://doc.qt.io/qt-6/qml-qtquick-shortcut.html
[u50]: https://doc.qt.io/qt-6/qml-qtquick-controls-scrollbar.html
[u51]: https://doc.qt.io/qt-6/highdpi.html
[u52]: https://doc.qt.io/qt-6/qml-qtcore-settings.html
[u53]: https://doc.qt.io/qt-6/qsettings.html
[u54]: https://doc.qt.io/qt-6/wasm.html
[u55]: https://doc.qt.io/qt-6/qtquickcontrols-material.html
[u56]: https://doc.qt.io/qt-6/qstylehints.html
[u57]: https://doc.qt.io/qt-6/qml-qtquick-window.html
[u58]: https://doc.qt.io/qt-6/qml-qtquick-controls-control.html
[u59]: https://doc.qt.io/qt-6/qml-qtquick-controls-drawer.html
[u60]: https://doc.qt.io/qt-6/scalability.html
[u61]: https://doc.qt.io/qt-6/qml-qtquick-layouts-layout.html
[u62]: https://doc.qt.io/qt-6/qml-qtquick-item.html
[u63]: https://doc.qt.io/qt-6/qml-qtquick-keynavigation.html
