# Changelog

User-facing changes. Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); semver.
Each version's section is its GitHub release text, cut by `ci/release-notes.sh` (`.github/workflows/rpm.yml`; docs/RELEASING.md).

## [Unreleased]

### Added
- "Clear browsing data" can delete saved passwords. The switch is off at first (#145)

### Changed
- Site icons are fetched while you visit the site, about once a week, and kept on the phone. Opening the start page, History or bookmarks no longer contacts those sites, and icons show without a connection too. Icons of sites you visited before this update come back on your next visit (#96)
- Search engines under "Found while browsing" are ready to add at once, without a connection too. Sites whose search Salama can't use are no longer listed. Those found before this update come back on your next visit to their site (#160)
- Pictures and links saved from the long-press sheet show their size and the right icon in Downloads (#114)
- Files a page makes itself, such as bank statements or tickets, show the site they came from instead of a technical address. "Download again" is only offered where it can work (#115)
- The cover writes the download percentage the way your language does (#33)
- The download is about a sixth of its size: it no longer carries the store's screenshots (#123)
- The History list goes on past the newest 500 pages, to the oldest one kept (#112)

### Fixed
- A link opened in a new tab could make the address bar show another site's address, by posing as reader view (#156)
- "Download again" and "Retry" no longer overwrite or delete a file that has taken the old name since. The new download gets a free name (#87)
- "Save image", "Save link" and "Download again" say that the download failed when the site sent an error page instead of a picture, video, PDF or archive. They no longer keep that page as the file (#88)
- The address bar no longer suggests downloads whose file was deleted (#107), and says "Paused" or "Stopped" instead of "Cancelled" (#116)
- Downloads whose size the site doesn't tell no longer sit at "0%" until they finish. They say "Downloading", without a percentage (#147)
- Removing a download that hasn't finished deletes the part that already arrived, instead of leaving it in the Downloads folder under an odd name (#148)
- Files on a memory card can be uploaded to websites. Salama needs one more permission for it, so Sailfish OS asks you to accept its permissions again after the update (#153)
- A website can no longer make the phone load a picture past DNS over HTTPS and HTTPS-Only Mode by putting HTML in its page title or in a message it pops up. Site details, those messages, search engine names and the History search show such text as written (#164)
- DNS over HTTPS and HTTPS-Only Mode cover site icons too. Before, the phone's DNS server learned the names of your top sites and bookmarks from them (#96)
- DNS over HTTPS and HTTPS-Only Mode cover the picture you hold, the cover art of playing media and search engines you add. Before, the phone's DNS server learned the names of their sites (#160)
- Clearing browsing data for the last hours or today also takes the recently closed tabs of that time (#94)
- Clearing the history, now or when Salama closes, also empties "Found while browsing" under Settings > Search. With "Remember browsing history" off, sites are no longer listed there (#95)
- Sites with a valid certificate that names no owner are no longer marked as not secure (#100)
- Site details opened from reader view no longer warn about the connection of a site that is fine (#101)
- A search engine you already added is no longer offered again (#118)
- Turning tracking protection off for a site without https works (#119)
- The menu and site details no longer call a connection secure when nothing is known about it, as after a cancelled load or in reader view (#101)
- The page warning about a bad certificate no longer calls every certificate expired in its site details (#146)
- Deleting a tab group that holds all open tabs no longer leaves new tabs in a group that is gone, where nothing leads to them (#91)
- "Desktop version" stays on for a tab when you come back to it after using many others (#106)
- A link opened from another app no longer loads another page of the first tab group next to it (#108)
- Closing a tab no longer loads an older tab again in the background (#109)
- Pages opened as "Background tab" and first read after a restart of Salama are in the history (#110)
- Tabs of an ungrouped tab group get their lasting place in the grid right away, and don't jump later (#111)
- Sites allowed to send notifications keep running in the background after a restart of Salama too, once their page is open (#136)
- Sites allowed to send notifications stay loaded after you use five other tabs, for the three most recent of their tabs (#137)
- A page that fails to load, such as without a connection, keeps its name and icon in the history and bookmarks (#138)
- Places inside a page, such as a chapter or a post in a forum topic, are in the history with the page's name and icon (#140)
- A link to a file opened in a new tab or from another app leaves no empty tab, and the file isn't downloaded again at the next start. Holding a link to a file no longer downloads it for the preview (#152)
- Long words and web addresses wrap in reader view instead of running off the side of the screen (#103)
- One tap on the reader button leaves reader view again, also after you tapped a footnote (#117)
- Links from other apps open even if their address holds a space or another unusual character. They were dropped without a word (#149)
- Czech and Latvian no longer promise that DNS over HTTPS hides which site you open, Finnish certificate details say "Valid until" again, and stray formal wording is gone from nine languages (#124)
- Salama no longer contacts the sites of open and recently closed tabs at every start to load icons for lists nobody sees (#97)
- A long site name in the address bar uses all the room between the buttons, and is cut at its start, not its end, so the part that says whose site it is stays visible (#98)
- Long names under start page tiles end in "…" instead of losing both ends (#83)
- Page titles with an HTML tag in them show as written in tab lists, bookmarks and on the start page (#99)
- Opening the tab grid closes the keyboard, and scrolling the tab search results does too. The grid no longer jumps when pulled down with the keyboard up (#102)
- Taps and scrolls just above the address bar work on the start page (#105)
- The cover follows the song when a web radio names the next one without a pause in the sound (#165)
- The cover's Downloads, History and Bookmarks buttons open their page also when Salama was left on another page, such as Settings (#144)
- The "Opened in a new tab" banner no longer comes back shifted and faded after a swipe that was cut short (#121)
- The last pages under "Recently visited" no longer show through the tab grid, where they looked like search results (#161)
- With every section switched off, the start page stays empty instead of saying "Nothing here yet" (#122)
- Removing a bookmark from the Bookmarks page works again. The bookmark used to come back (#154)
- Editing a bookmark right after removing another one no longer overwrites the wrong bookmark (#89)
- A bookmark address typed without https://, such as example.com, now opens the site instead of a missing file. Text that is no address can't be saved (#90)
- Searching History finds words in any script regardless of upper or lower case, and several words in any order, like the address bar (#92)
- Typing a number such as 1984 or 3.14, or an e-mail address, now searches instead of opening a strange address (#93)
- Home network names with a port, such as nas:5000, IPv6 addresses in brackets, and addresses with ? or # right after the name now open instead of going to the search engine (#113)
- A site without HTTPS, such as a router's page, can be opened by typing its name. HTTPS is still tried first, and HTTPS-Only Mode asks before going on without it (#139)
- A site's front page is no longer listed twice in History, with and without the final slash (#84)
- Salama no longer crashes when a site you allowed sends a notification while its page is still loading, for example right after Salama starts, or sends one from the background (#155)
- Reader view, the mute button, web notifications, site icons and page colours work on sites with a strict security policy, such as GitHub and the Sailfish OS forum (#134)
- Links that ask for a new tab open in one, and so do pages a site opens when you tap a button. Before, nothing happened (#135)
- The display stays on while a video with sound plays, and during video calls (#142)
- Full-screen video fills the screen: the address bar and the band beside the camera cutout go away. Tap for a button that leaves full screen (#143)
- The address bar no longer covers a field at the bottom of a page, such as a chat box, while you type in it: the keyboard now covers the bar (#150)
- "Paste" buttons on websites work. Salama asks first whether the site may read the clipboard (#151)
- The band beside the camera cutout takes the page's dark colour when the page is dark (#120)

## [0.10.0] - 2026-12-10

### Added
- Salama can open web links from other apps. When you tap a link, Sailfish OS asks whether to open it in Salama or the Web Browser. Sailfish OS has no default browser setting, so it asks each time (#78)

### Changed
- New app icon: yellow bolt on an indigo drop, flat. The cover's dotted bolt and the tutorial's first card follow it. New tagline: "A better web browser for Sailfish OS" (#71)
- Quick action icons on the cover match the stock apps: search and star are the system's own, the rest are redrawn in the same bold, filled style instead of thin outlines. In cover settings, the icons for "Open a bookmark" now sit right under it (#80)

### Fixed
- Taps no longer turn slow after Salama has run a long time with a self-refreshing page open, such as a dashboard. Pages no longer reload themselves while Salama is in the background; they catch up when you come back (#75, #77)

## [0.9.0] - 2026-11-05

### Features
- Privacy on by default: HTTPS-Only Mode, DNS over HTTPS (Quad9 by default, or Cloudflare, NextDNS, your own) and Global Privacy Control, which replaces Do not track. Per-site permissions, a JavaScript switch, and site details with the certificate authority named (#26, #36, #65, #67, #68)
- Settings reworked into seven pages, with privacy and security on one of them (#20, #66)
- Long-press sheet for links and pictures, with link preview and pinch zoom (#35). Holding the back button lists tab history (#57)
- Downloads: pause, resume and retry, progress notices, search, grouped by date (#25, #51). History is grouped by date, shows icons and highlights matches (#51)
- New cover showing site, download progress and what's playing. The lightning cover is gone (#21)
- Menu sheet, tab groups and tutorial overhauled (#20, #52). Start page can show one or two rows of tiles (#47). Share-sheet target for links, and site-offered search engines (#26)
- Swedish, then all 39 Sailfish OS languages (#30, #32)

### Fixes
- Menu sheet handle and scrolling (#42), keyboard focus in the History and bookmark picker search fields (#50)
- App could hang on close and then fail to start again (#58)
- Duplicate history rows, and English plurals reading "3 page(s)"

### Performance
- Grid drag no longer stutters (#34). Smoother bar taps, lists, typing and tab grid (#64). Less background work: lighter saves, smaller page pictures

### Build
- Reproducible release RPMs: anyone can rebuild a release from its tag and get the same file (#56, docs/VERIFYING.md)

## [0.8.0] - 2026-09-26

### Fixed
- English and untranslated languages read "1 page", "3 pages", not "3 page(s)": English catalog never loaded.
- Upload picker lists phone's images, videos, music, documents, not empty pages. App now holds Sailjail's `MediaIndexing` permission (picker search), plus `Videos` and `Music` (their folders).
- Player controls just above navigation bar work: tap or sideways/down drag (seek bar) goes to page; upward drag still opens grid.
- Pages play sound: app now holds Sailjail's `Audio` permission.
- Grid pulls back to page from anywhere again, preview and head row included; long grid scrolls from drag on preview. Held preview released on vertical move, like list item.

### Changed
- Long tab group: drag down grid's head row ("Search tabs") returns page from any scroll position; grid keeps position. Tap still opens search.
- Cover's search opens empty address bar for new tab listing bookmarks, not home page; no tab until choice made.
- Settings: main page linking start page, search, reader view, cover, privacy, history; cutout switch under Appearance. Request desktop sites and Pages kept loaded removed: menu's Desktop version per page; five pages loaded, like Jolla's browser. Four clear buttons (history, cookies and site data, cache, open tabs) now one Clear browsing data dialog on history page: per-kind switches, time range, one remorse.
- Menu sheet: two rows, This page and Browser; New tab removed (grid's plus or cover's search).
- Grid's "Search tabs" matches every typed word in title or address, not whole string.
- Quieter tab grid: no favicon or title under previews; active preview faint wash only, no border; close button dark/light disc per ambience, opaque cross; opaque head and foot rows.
- New app icon: pale pink lightning bolt on plum-to-navy disc, mauve frame.
- Grid preview pickup after 1 s hold, not 1.5 s.
- Private tabs and private group removed: platform gives Harbour apps no device-lock or fingerprint gate. Existing private tabs dropped on first start.
- App renamed salama (was tuuli): package `harbour-salama`, Sailjail application name `salama`. New data directory; tuuli tabs, bookmarks, history, settings don't carry over.

### Added
- Short tutorial, like Sailfish's Tutorial: tap address bar, open/close menu, drag bar up to tabs, close/move tab and move to other group, pull grid down. Silica animated hints, waits for each gesture; no real tabs touched. First start: card with icon and name, start or skip. Settings > Help > Tutorial replays.
- Web notifications, like Firefox: after page tap, "Allow *site* to send notifications?" -- Allow, Always block, Not now. Shown in phone's notifications with site name and icon; tap opens tab; gone with page or tab. Allowed site keeps running out of sight. Settings > Notifications lists allowed/blocked sites, blocks new requests.
- Start page, like Firefox's home, replaces home page: every new tab and first start. Tiles for top sites and first bookmarks, rows for recent pages; no searches. Back from opened page returns to it. Settings > Start page toggles sections or blank; home page address settings gone.
- Address bar suggestions from open tabs (all groups), bookmarks, history, downloads; rows above bar to go to address or search web. Short, bottom-up, Firefox ranking: one row per page; past picks first, then site-name prefix, then frequency and recency; files last. Site icon or initial, typed words bold. Open tab: "Switch to tab" in ambience colour, fronts it in its group; finished download opens. Hide keyboard or drag list for more; tap bare glass ends edit. Settings > Search picks sources.
- Settings > History: remember visits; clear history, downloads list, recently closed tabs on close; Clear browsing data range: last hour, two, four, today, everything.
- Settings > Reader view: live article preview per choice.
- Cover quick action in Settings > Cover: none, search, bookmarks, one bookmark, downloads, history. Explains single slot (other is media control); previews idle and playing cover. Bookmark from searchable list, one of eight glyphs; fronts its tab, any group, else new tab. Survives rename or re-add; if gone, opens bookmarks.
- Sound-playing tab shows mute: grid preview foot; navigation bar left of host, ambience colour; cover beside quick action for front tab. Speaker struck through when muted, paused or behind front. Mute pauses page; unmute resumes; unmuting background tab fronts it. Mute persists across pages until unmuted or closed. Only for media page's own scripts reach, not cross-site embeds.
- Only front tab plays: leaving pauses, returning resumes, YouTube mobile included. Engine silences background tabs. Front tab starting playback pauses others.
- Out of sight, playing page keeps sound, videos hidden; no decoding unseen frames.
- Firefox's tracking protection, Settings > Privacy. Standard (default): per-site cookies; Strict: more anti-fingerprinting, trimmed referrer. With ESR 153 engine (fetches lists): Standard blocks known fingerprinters, cryptominers; Strict blocks all known trackers, strips tracking parameters, clears bounce trackers' data. Off: engine default.
- Reader view, like Firefox, from menu's *This page* row: articles as title, byline, text, read-time estimate, Firefox's reader styles. Dimmed on non-articles, lit when on; tap again or back exits. Address, history, bookmarks keep article URL. Settings > Reader view: colours (ambience's, light, sepia, dark), typeface, size; applied live.
- Multi-tab browsing, grid of previews, active in square wash; all survive restart. Grid head and foot: opaque ambience glass, keyboard pattern.
- Drag navigation bar up for tab grid; drag grid down past top, from anywhere, or tap preview to return. Handle on bar, line atop grid mark grab spots.
- Navigation bar shows host; tap edits full url in place; addresses or search with configurable engine. Scroll down slims bar; scroll up or tap restores; tap whole bar edits.
- Red address warning on broken TLS connection; page ends above navigation bar, foot always reachable. Scroll down slims bar; up restores controls.
- Phone-sized page zoom, not engine's smaller default.
- Tabs reorderable in grid; order kept across restarts.
- Tab groups, like Safari: grid shows one group; foot strip names them, current underlined and centred, edges fade when more. Edit button, foot's right corner: rename, delete, new-group row. "Search tabs" field atop grid matches every typed word, title or address, across groups. Groups survive restart.
- Preview dropped on group name in strip moves tab there; name lights on hover. Moving front tab takes grid along.
- Default group, first in strip: no rename or delete.
- Grid preview: 1 s hold to carry, slide left to close. Corner close button: faint dark/light disc per ambience, opaque under finger.
- New-tab button, grid foot's left corner; hold for recently closed tabs; list survives restart.
- Five most recent pages stay loaded; rest reload on return. Settings: 3, 5, 10 or all. After ten minutes backgrounded, engine trims memory.
- One second after app put away, pages sleep -- scripts, timers, workers stop. Sound-playing or in-call page stays awake, sleeps five seconds after stopping. Page wakes when shown.
- Back, reload, stop on navigation bar; address field replaces them while editing.
- Menu: icon sheet rising from navigation bar, two rows: search on page, bookmark, share, desktop version; bookmarks, history, downloads, settings. Tap outside or pull down dismisses.
- Search on page: field over navigation bar; highlights and scrolls to match, previous/next arrows, error colour on no match.
- Per-page desktop version from menu; Settings governs rest.
- History with search; bookmarks with edit and remove.
- Downloads to Downloads/Salama without prompt, listed from menu: newest first, progress, outcome; tap opens finished. List survives restart; clearing keeps files.
- Settings: start page content, search engine (Qwant, Ecosia, Startpage), desktop site mode, avoid display's camera cutout (on by default), cover content and quick action, clear history, cookies and site data, cache, open tabs.
- Slim navigation bar opaque while scrolling, readable over light pages; page ends above it.
- Cover: lightning bolt in ambience colour, sheet-lightning flash on each view; quick action (search unless set otherwise) opens address bar for new tab. Option: open-tab count over grey picture of last front tab, refreshed on app put away.
- Finnish translation.
