# What's new

Newest first. Download: [the release page](../../releases/latest).

## Unreleased

- Keep chat hidden until T is pressed, draw black text on a transparent background,
  and hide it after 15 seconds of inactivity. Incoming messages do not open it.

- Add the CrossCrease T-key text-chat overlay for all NHL 27 online match modes,
  with a CHEL-party fallback and left-side message feed. Two-way delivery is verified
  in the native CHEL party and during Online Versus gameplay.

- 🌐 **Online Versus (test).** Double-click `Play-NHL27-Online.cmd` to play Online Versus against other players
  through the [CrossCrease](https://github.com/CrossCrease) server. The first start asks for your online ID. Same
  build, settings and saves as offline play; offline play is unchanged. Needs NHL 27 update 01.003.001. See
  [docs/online.md](docs/online.md).

## v0.40.0

- 🛠️ **The full-match GPU hang is fixed.** The emulator dropped some GPU work as a "depth metadata clear" when the
  game reused that memory for other data, for example the light data. That gave the dark "lights off" picture and,
  later, the GPU hang. Now it drops only a proven clear. On the test PC, 9 of 9 full matches played to the end
  (before the fix, 6 of 9 stopped).
- ✨ **DLSS 5 (experimental, off by default).** Graphics tab → **DLSS 5** → On: NVIDIA's neural rendering on the
  finished picture, with a strength slider. It runs on any NVIDIA GeForce RTX card. Faceoff downloads NVIDIA's
  DLSS 5 file (276 MB) the first time you turn it on; it is not in the zip. On an RTX 5080 at 1440p it costs about
  3 ms a frame and about 1.3 GB more RAM.
- 🎞️ **Frame generation 2x, 3x or 4x.** A new **Generated frames** row under Frame generation: 2x adds one
  generated frame per game frame, 4x adds three. 3x and 4x need an RTX 50 series card; RTX 40 cards get 2x. More
  generated frames add a little input lag. DLSS 5 and frame generation can now be on together.
- ⚡ **Fewer long stalls.** The emulator stops waiting for a GPU read that does not come back, a guard catches bad
  GPU work counts, and the game no longer resets your resolution scale at scene cuts, so DLSS does not rebuild
  there.
- 🧠 **Less memory.** About 5 GB less committed memory in a match. Graphics memory can now go to system RAM when
  the card is full, so a card with less video memory runs slower instead of failing (not tested on a real 6 or
  8 GB card).
- 🧊 **Freeze reports.** If the game freezes, the emulator writes a small report (`freeze_*.dmp`, a few MB) next
  to the play log. Leave a frozen game for about a minute before you close it, then send both files on Discord.
  The log also says when Windows ran out of memory.
- **Other fixes:** minimizing the game window no longer risks a crash (the picture pauses until you restore it)
  and a depth-image fix (both from upstream KytyPS5); Windows does not power-throttle the emulator; Intel CPUs: an
  AMD-only instruction (INSERTQ) the game uses is now emulated (tested on an AMD PC with the Intel path forced
  on); a new speed profile (PGO).
- **Faceoff 0.40.0:** a memory check (a **This PC** card, and a note on Play when Windows has too little memory
  room for a match; it does not block Play); the **Last run** line says what really ran, for example "frame
  generation on (4x)"; updater fixes.
- **What you need:** 16 GB of RAM is the minimum (tight, not tested here); 32 GB is recommended. About 8-9 GB of
  video memory at 1440p. Keep the paging file "System managed": a match needs about 28 GB of commit room (RAM
  plus paging file).
- **First start:** the new build compiles its shaders again once, so the first arena load stutters for 30 s or
  longer. Saves and the shader cache stay.
- **Known:**
  - Short heavy moments at a few fixed points of a match: 1-3 s of slower frames (about 20 fps).
  - A short hitch every 5 minutes when the emulator saves the GPU driver cache (as in v0.30.0; the fix comes in
    v0.41).
  - 3x and 4x frame generation, and DLSS 5 together with frame generation, are new and had little testing. If one
    misbehaves, turn it off and send the play log.
  - Now and then a broken intro picture (old).
  - Faceoff can open to a blank dark window while RivaTuner Statistics Server runs (old). Close it and start it
    again.
- **Updating:** Faceoff 0.30.0 and 0.20.2 update themselves to 0.40.0 and select v0.40.0. On v0.20.1 or older,
  click **Update** once.

## v0.30.0

- 🎞️ **DLSS frame generation (experimental).** On an NVIDIA GeForce RTX 40 or 50 series card, pick DLSS on the
  Graphics tab and turn on **Frame generation**. NVIDIA DLSS Frame Generation adds a generated frame between each
  two the game draws, so about twice as many frames reach the screen. It is off by default.
  - Input lag goes up a little and the HUD can smear in fast moves.
  - VSync can't be used while it is on (a Vulkan limit): the emulator presents in mailbox mode, or immediate.
  - It needs Hardware-accelerated GPU scheduling on in Windows (Settings → Display → Graphics) and a current
    NVIDIA driver.
  - To place the generated frames, the emulator reads the game's camera from its shader data. That costs a little
    CPU and runs only while frame generation is on.
  - If the files are missing or your card or driver can't run it, the game runs without it and the play log says
    why (`NHL27FG` lines). If the game won't start with it on, turn it off.
  - The NVIDIA Streamline files it needs ship in the build folder (`sl.*.dll`, `nvngx_dlssg.dll`).
- ⚡ **Less stutter while shaders compile** (the first start, or after a driver update).
  - A shader the frame on screen is waiting for is compiled before the backlog of stored ones.
  - Compute pipelines are built on the compile threads instead of in the middle of a frame.
  - Graphics pipelines the start-up prebuild had no time for are built in the background, and a draw takes the
    finished one.
  - CPUs with more than 8 cores use more compile threads (cores minus 2, up to 10). On 8 cores or fewer it stays 6.
- 🧵 **Thread pinning follows your CPU.** The GPU threads go on real cores that Windows reports, and E-cores are
  skipped. On an 8-core / 16-thread CPU nothing changes; 6-core CPUs, Intel hybrid (P+E) CPUs and CPUs without
  SMT get a better layout.
- 🔽 **The build picker is a dropdown.** It lists the newest build and the builds on your PC, newest first. A
  build you don't have shows a **Download** button. Every Faceoff update selects the new build; the old build
  folders stay, so you can switch back.
- 💛 **Buy me a coffee and Discord** now sit under the tabs, on every tab.
- **First start:** a new build compiles its shaders again once, so the first arena load stutters for 30 s or
  longer. Saves and the shader cache stay.
- **Known:**
  - This build was not given a fresh speed profile (PGO), so some frames may run a little slower than v0.20.1.
    If play feels slower after the update, pick v0.20.1 in the dropdown (it stays there when you updated from
    v0.20.x) and tell us on Discord.
  - Frame generation is new. If it misbehaves, turn it off and send the play log.
- **Updating:** Faceoff 0.20.2 updates itself to 0.30.0 and selects v0.30.0. On v0.20.1 or older, click
  **Update** once.

## v0.20.2

- 🔄 **Faceoff updates itself.** When a new release is on GitHub, Faceoff downloads it, installs the new emulator
  build, selects it and restarts, with no click. It checks at every start and every 30 minutes while it's open.
  - While the game is running it waits, and finishes after you close the game.
  - If Faceoff is in the background, it restarts when you click back into it, so no window pops up over something
    else.
  - A release that only changes Faceoff downloads just Faceoff.exe (about 20 MB), not the whole zip.
  - **Later** puts the update off until the next start. If an update fails 3 times, Faceoff stops trying on its own
    and shows the error with an **Update** button.
  - Saves and the shader cache are kept. Click the version number at the bottom right to check now.
- **Coming from v0.20.1 or older:** the old Faceoff shows this update when you start it (it asks GitHub at most
  every 6 hours, so restart it later if it doesn't show yet). Click **Update** once. Every update after this one is
  automatic.
- The emulator build is the same as v0.20.1.

## v0.20.1

- 🛠️ **DLSS no longer closes the game at start on some RTX cards.** Before the game reserved its memory, the DLSS
  start-up step let the NVIDIA driver place its own memory over an address the game needs, and the game closed right
  after the splash screen. The emulator now reserves the game's low memory first, so the driver goes elsewhere. If
  DLSS still closes the game on your card, please send the play log.
- 🖥️ **Ultrawide and 4:3 screens: no more stretching.** The game's 16:9 picture is now centred with black bars on a
  screen of another shape (21:9, 32:9, 4:3, 16:10). A window within about 9 % of 16:9 (a 1440p window that lost its
  title bar and taskbar height) is still filled edge to edge. Faceoff → Graphics → **Aspect ratio**: Keep 16:9 (the
  new default) or Stretch (the old look). Mouse and touch-pad positions follow the picture. This applies in windowed
  mode too: the window opens maximized, so on a 21:9 monitor it is 21:9 as well. Works with sharpening and with
  DLSS. `KYTY_PRESENT_STRETCH=1` brings the stretch back without Faceoff.
- 🎚️ **Resolution now changes what the game renders.**
  - Quality presets are a share of the resolution you pick. 1440p is unchanged. 1080p Quality now renders 1280×720
    (before, it rendered the same as 1440p), so lower resolutions really run lighter.
  - **4K Quality is now a real 4K Quality:** it renders 2560×1440 and the game upscales to 3840×2160. That's heavier
    than before (it rendered 1708×960), so expect lower fps and more video memory at 4K. In our test on an RTX 5080
    the GPU ran near its limit, play held about 59 fps, and the card's memory use peaked at about 11.4 GB (desktop
    included; measured in a 1440p window). If your card struggles, pick Balanced or Performance.
  - **Off** means "render at your resolution". The most the game renders is 2560×1440, and the caption says so.
  - The render-scale slider (Advanced) is now "% of your resolution". A custom scale you saved before converts once
    to the same render size.
  - The caption under Quality shows the real chain, e.g. "Renders 1280×720 · game upscales to 1920×1080 · shown at
    1920×1080".
- **Known:**
  - Some players see RC3 run faster than v0.20.0 with the same settings (about 60 against 48 fps at faceoffs). On
    our test PC the gap is under 1 fps at the default settings and up to 3 fps with the GPU at its limit, so the
    cause isn't found yet and v0.20.1 doesn't claim to fix it. If you see it, please send a play log from RC3 and one from v0.20.1 (Faceoff →
    Log), plus the Last session line.
  - Sharpening above 0 % costs more on v0.20.x than on RC3-RC7: below a 4K window the newer builds downscale the
    game's 4K picture and then sharpen it, where the older ones skipped sharpening. On a GPU that is already at its
    limit, set sharpening to 0 % to compare.
  - Rarely, play drops to a few fps for 10-30 s and then recovers. It is not new (v0.20.0 has it too). If you hit
    it, the play log helps.
- **Updating:** Faceoff updates itself to 0.20.1 and offers the new build (v0.20.1). Saves and the shader cache stay.

## v0.20.0

- ⚡ **Faster draw path.** The emulator's speed profile (PGO) had gone stale: v0.10.x threw it away on 41 of its
  hottest functions, which is most of why RC5 felt quicker. v0.20.0 is built with a fresh profile from a match and
  an Edit Player session.
- ⚡ **Lazy shared writes are back, at every frame rate** (`KYTY_LAZY_SHARED_WRITES=1`,
  `KYTY_LAZY_SHARED_WRITES_RATES=all` in `builds/rc8/cfgGlobal.json`). v0.10.1 turned them off for the Edit Player
  crash. The crash path is fixed now: a page the merge can't back is skipped instead of closing the emulator, and a
  GPU-written page goes to the CPU in one step. Tested for 18 minutes in Edit Player's equipment grid with no crash.
  In menus and editors it keeps about two CPU threads busy. If your PC struggles there, set
  `"KYTY_LAZY_SHARED_WRITES_RATES": "60"` (play only) or `"KYTY_LAZY_SHARED_WRITES": "0"` (the v0.10.1 behaviour).
- 🎬 **Fewer hitches after the puck drops.** The emulator now remembers which pipelines a session built and builds
  them at start-up next time. In our test matches this cut pipeline work after play start from 0.9-2.2 s to under
  0.1 s. The first session after updating builds the list, so it stutters as before; later sessions don't.
- 🖼️ **Graphics tab in Faceoff:** upscaler (Off, FSR 2, XeSS, DLSS), quality presets, a sharpening slider and an
  Advanced section.
  - **DLSS** (`nvngx_dlss.dll` is included) needs a GeForce RTX card and a recent driver. It upscales from the same
    render size as FSR 2 at the same preset, so expect a cleaner picture rather than more fps: in a 20-minute test
    match it ran every frame with no failures at about the same fps as FSR 2. With DLSS picked, start-up takes about
    0.2 s longer. If DLSS can't start, the game keeps its own FSR 2 and Faceoff's status line says so.
  - **XeSS** (`libxess.dll` is included) runs on most DX12 GPUs. Its quality label can read one step higher in the
    log than in Faceoff ("UltraQuality" for "Quality"), because the game's output target is smaller than the
    window. The image is right.
  - Sharpening below a 4K window now downscales first, then sharpens (RCAS).
- 📊 **Last session card in Faceoff** (Log view): average fps, 1% low, frames over 50 ms and play time from your last
  session, with a Copy button for Discord.
- 🎮 **Controls tab in Faceoff:** rebind the keyboard and the controller. Click a box, then press the key or the
  button; Escape cancels and × clears it. A key that is already taken swaps places, and the keys the emulator keeps
  for itself (Escape, F1, F2, F7, F8, F11) are refused. Reset puts the built-in layout back. Until you change
  something, Faceoff starts the game exactly as before.
- 🧭 **Faceoff's Play tab redone:** builds as tiles, larger settings, and the window scales up on big screens.
- **Fixes from KytyPS5**, each with its original author:
  - Read-only binds over CPU-clean pages skip the region lock (nmzik).
  - The detile scratch buffer is no longer zero-filled (nmzik).
  - `V_PERM_B32` is translated (nmzik).
  - Null textures reuse their lookups, image barriers stay inline, back-to-back barrier operations are dropped, and
    page protection changes run outside the tracking locks (petrmolek).
  - Upstream PRs 2193, 2224 and 2225 plus 22c02672 and 4f9d51dd: formatted reads cover the whole GPU-written image,
    shader buffers bind after the draw inputs that can join them, CP copies reach every image they overlap, the
    render area is bounded to the real image, and pages without images skip texture invalidation.
- **Stability:** an overlap the texture cache can't resolve now recreates the image instead of closing the emulator
  (the nhl24pc pattern).
- **Logs:** the `NHL27ENV` start-up line lists every switch in effect, so a log shows exactly what ran. Slow frames
  print `NHL27HITCHWHY`, which says where the time went.
- **Measured** (CPU vs CPU, first period of a match, same PC and same day, one run of v0.10.1 against two of v0.20.0): play 1% low 40.6 →
  48-50 fps, frames over 50 ms 2 → 7-9. Smoother on average, with a few more single long frames. Our test PC got
  slower after a restart halfway through testing; before it, v0.20 held a 1% low of 56 over 20-minute matches with
  0-2 frames over 50 ms.
- **Known:**
  - A few of our long test runs froze for good at a cutscene cut (a wait that never finished), on older v0.20 test
    builds as well. If it happens to you, send `play_log.txt`.
  - GPU hangs and stalls in our last test session. Of its nine test matches, three closed with a GPU hang
    (`masterSemaphore.cpp:159`): two with FSR 2, 20 s and 105 s into play, and one with DLSS, 55 s into play. Two
    more FSR 2 matches froze for 25-30 s and then carried on. The matches before that session were clean with
    FSR 2, DLSS and XeSS. The cause is not found. Our test PC was at its memory limit during these runs, which may
    be related: the emulator commits about 14 GB at start-up and 10-15 GB more in a match (RAM plus pagefile), so
    close other large apps before you play. If it happens to you, send `play_log.txt`.
  - Some GPU-written data can still reach the CPU late; it shows as rare wrong materials in a few scenes.
  - Faceoff can open with an empty window. On our test PC, RivaTuner Statistics Server (the overlay that comes
    with MSI Afterburner) crashed the window's browser part (WebView2) at start-up, about one start in six. Close
    Faceoff and start it again. Earlier Faceoff versions do the same.
- **Updating:**
  - From v0.10.x, Faceoff updates itself and the build.
  - From RC5, take `Faceoff.exe` out of the release zip once and put it over the old one.
  - Saves stay. The shader cache rebuilds once (the shader translation changed).

## v0.10.1

- 🩹 **Edit / Create Player no longer crashes** when you scroll through equipment. Thanks to the player who found it.
  The cause was `KYTY_LAZY_SHARED_WRITES`, a speed-up from duy64's tree that every build since RC3 had on: a CPU write
  next to memory the GPU had just written didn't wait for the GPU. It is now `"0"` in `builds/rc7/cfgGlobal.json`.
  (Removing the line is not enough: the emulator turns it on when the line is missing.)
- Same emulator as v0.10.0 otherwise. Faceoff 0.10.1 picks the new build and now checks the renamed repository
  for updates.
- **From v0.10.0:** Faceoff updates itself and the build. **From RC5:** Faceoff offers the new build; take
  `Faceoff.exe` from the release once by hand. Saves and shader cache stay.
- On an older build, set `"KYTY_LAZY_SHARED_WRITES": "0"` in that build's `cfgGlobal.json` to get the same fix.

## v0.10.0

The project is now called **Faceoff**, and releases are numbered from v0.10.0 (this one is the former RC6).

- **Smoother play.** Memory faults are handled in larger batches, unmapped GPU-written memory is dropped instead of
  copied back, and the page-tracking locks give up the CPU instead of spinning. Played with a controller before
  release; not yet measured against RC5 on the same match.
- **Fixes from KytyPS5**, each with its original author: texture views past the last mip end cleanly instead of
  closing the emulator, a depth image keeps its own stencil record, and freed memory is unmapped from the GPU one run
  at a time (nmzik); a depth target keeps its HTile clear state (TheCruZ).
- **Settings on by default** (in `builds/rc6/cfgGlobal.json`, remove a line to turn one off): `KYTY_FAULT_COALESCE_PAGES`,
  `KYTY_UNMAP_DISCARD`, `KYTY_STENCIL_OWN_PLANE`, `KYTY_HTILE_OWNER`, `KYTY_SPIN_YIELD`.
- **Diagnostics**, only with `KYTY_PERF_STATS=1`: draw-preparation timing (`NHL27DRAWPROF`, duy64), read-fault
  breakdown (`NHL27RDSPLIT`).
- **New Faceoff look**, shared with the other Puck Peak apps: app dock at the top left, Play at the top right, check
  marks for game, emulator and shader cache, and a status bar with download progress.
- **Updating from RC5:** the auto-update installs the new emulator build and keeps your saves and shader cache. The
  launcher itself is now numbered 0.10.0, which RC5's launcher reads as older, so take `Faceoff.exe` from the zip once
  by hand.

Known: shadows can look blocky in places (seen in earlier builds too), and a cut from one cutscene to the next can
stutter.

## RC5

- **Built on RC3 again.** Testers found RC4 slower than RC3, with the overlay's texture transfers far higher. Two of
  RC4's on-ice fixes re-upload whole textures much more often than needed. RC5 starts from RC3 and leaves them out.
  RC4 stays available in Faceoff for anyone who prefers its glitch fixes.
- **Newer fixes from KytyPS5 and duy64**, each with its original author:
  - four texture fixes by nmzik (cube textures, views past the last mip, storage-texture LOD, depth textures with
    metadata);
  - a faster internal lock (Artyom Zabroda) and fewer repeated GPU interrupts (superkeka);
  - a shader math fix by duy64 (clamped reciprocal), for stability.
- **Long-session crash fix.** When the GPU runs out of dedicated buffer allocations the game keeps running and the log
  says `Buffer: dedicated allocations exhausted`.
- **Better crash reports.** `play_log.txt` now names your GPU and driver, the shader being compiled, and the window
  setup steps.
- **Faceoff 1.2.0:**
  - **Pick your build:** RC3, RC4 or RC5 on the Play tab. A build you don't have is downloaded from GitHub when you
    pick it, and checked against its known SHA-256.
  - **Auto-update:** Faceoff looks for a new release when it starts and offers to update. Saves, shader cache and
    settings stay where they are.
  - All builds share one set of saves (`_SaveData`, `_DownloadData`, `_Trophies`) and one shader cache folder.
  - The trophy pop-up setting now works.
  - After the game closes or crashes, **Open log folder** shows `play_log.txt` in Explorer for your bug report.
  - 1440p is the default resolution.
- The RC5 speed-ups were played at 1440p before release; the multi-draw change and the out-of-video-memory recovery
  have only passed build checks: see `TESTING.md`.

## RC3

- **Be a Pro crash fixed.** Opening Weekly Growth or Traits crashed the game (`DEVICE_LOST`). 5 of 5 opens crashed
  before the fix, 0 of 13 after it. Cause: a depth target reused at the same address with a wider width kept the
  old, narrower image. It was not an NVIDIA driver bug.
- **Be a Pro images fixed.** The hub headline picture and the player, agent, coach and GM portraits came out as
  coloured noise. The game reads those pictures from memory right after the GPU draws them, and the emulator now
  copies them back in time.


## RC2: changes since duy64 a917829

- Pacing: the game's own flip rate at a 60 Hz vblank is the default, so menus and cut-scenes run at 30 fps and play at
  60 fps. `KYTY_FORCE_FLIP_RATE=0` with `KYTY_MENU_VBLANK_HZ=240` / `KYTY_PLAY_VBLANK_HZ=240` brings back the old
  behaviour.
- At the 30 Hz flip rate, a frame that misses its vblank shows on the next vblank (50 ms) instead of the next even one
  (66 ms). `KYTY_LATE_FLIP=0` restores the old behaviour.
- Built with PGO and AVX2 (clang-cl 19.1.5 from VS 2022 Build Tools). Build line: `tools/pgo/README.md`.
- Frame-pacing log lines: `NHL27FRAMETIME` every 5 s, `NHL27HITCH` for each frame from 40 ms.
- `cfgGlobal.json`: `KYTY_PERF_STATS` is `0`. `KYTY_READBACK_STILLS=0` turns the Be a Pro image fix off.
- Text and overlay keys in the scripted input file, used for automated tests.
- `tools/nhl27`: the start script and settings shipped in this folder.

### Measured on RC2

Ryzen 7 9800X3D, RTX 5080, scripted 15-minute CPU vs CPU Play Now match.

| | a917829 defaults (1 run) | pacing fix (2 runs) | pacing fix + PGO/AVX2 (3 runs) |
|---|---|---|---|
| Play fps (median / p10) | 67 / 54 (uncapped) | 60 / 59-60 | 60 / 60 |
| Play mean 1% low (fps) | - | 44.9-46.9 | 48.7-49.8 |
| Play 5 s windows with no missed frame | - | 58-71% | 75-87% |
| Play frames over 50 ms (15 min) | - | 28-31 | 9-23 |
| Menus / 30 Hz scenes fps (median / p10) | 40 / - (uncapped) | 30 / 29 | 30 / 28 |

These numbers are from RC2. The RC3 fixes were not measured separately. On the RC3 code, a 55-minute Be a Pro run (two
games) had no crash, with play at a median of 60 fps and a 1% low of 52.

