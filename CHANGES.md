# Changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 3.9
- Fix: when a DAW resets all controllers (CC 121) the sustain pedal is up again, no note stays held. <!-- no-announce -->

## 3.8
- The filter envelope's AL now reaches 10 octaves (was 5): from LPF at 0 it opens the filter all the way. Patches and saved projects sound as before.

## 3.7
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 3.6
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 3.5
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 3.4
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 3.3
- Fix: the SQUARE and SAW switches now turn on with the lever up towards ON, like the effect switches.

## 3.2
- The window opens smaller the first time, so it fits into small screens and FL Studio's frame. <!-- no-announce -->

## 3.1
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 3.0
- Fix: the VCA's LEVEL at 0 is silent now (it used to keep 12 % of the level). Patches, your own patches and saved projects sound exactly as before.

## 2.9
- The panel picture no longer shows the first-start welcome card. <!-- no-announce -->

## 2.8
- STUDIO VIEW has its own VOLUME knob now (bottom of PERFORMANCE), the same as the panel's VOLUME: no switching views to set the synth's level. The VCA's LEVEL stays the level of the layer.

## 2.7
- INIT PATCH: one sawtooth on layer I only (layer II's sawtooth was on too)
- Studio view: the ? and the Ko-fi cup sit beside the DR34MLESS logo, no longer over the layer text

## 2.6
- New: the preset menu opens your patch folder (Explorer, Finder or file manager) and imports patchs: .dd34 files or a .zip of them. <!-- no-announce -->

## 2.5
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 2.4
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 2.3
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 2.2.18
- Fix: the CHORUS, TREMOLO and SPACE switches on the panel now show ON with the lever up, as printed (they were the wrong way round).

## 2.2.17
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 2.2.16
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 2.2.15
- PW reaches further: the top of the slider narrows the pulse on to 97 % (was 90 %) for a thin, nasal tone; with PWM the wave now sweeps from 3 % to 97 %. Patches sound as before.

- PWM SPEED now goes all the way down to a standstill too: the last bit of the slider slows it from 0.33 Hz to 0 Hz (above that, unchanged).

## 2.2.14
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 2.2.13
- SUB OSC SPEED now goes all the way down to a standstill: the last bit of the slider slows the LFO from 0.84 Hz to 0 Hz (above that, unchanged).
- Fix: In STUDIO VIEW the patch list opens right under the preset window again, not at the bottom of the window.

## 2.2.12
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 2.2.11
- Sound: more analogue - the oscillators drift slowly like real VCOs (a gentle wander every few seconds instead of a fast wobble), and a new output stage keeps big chords clean: a limiter rides the level instead of clipping, a little low-end weight, shrill highs tamed. Your patches keep their own character. <!-- no-announce -->

## 2.2.10
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 2.2.9
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 2.2.8
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 2.2.7
- Studio view: the "?" menu stays under the preset window, also when the host loads a project after the window opened (it could slip back down to LOW SPLIT).

## 2.2.6
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 2.2.5
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 2.2.4
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 2.2.3
- The power switch works now: off, the synth goes silent with a short fade, the panel goes dark and it stops using CPU; saved with the project <!-- no-announce -->

## 2.2.2
- Studio view: the "?" (manual, tooltips) now sits right under the preset window, like in the other synths, instead of on its own at the bottom

## 2.2.1
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 2.2.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - MIDNIGHT OATH (pad), CHROME RAIN (poly) and VELVET ENGINE (bass). DR34MLESS is an instrument to learn, not a preset dispenser
- Already had DR34MLESS? Your own patches stay right where they are, and the old factory patches (and the seven other SIGNATURE sounds) are kept for you in Presets/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 2.1.1
- Fix: knobs and caps are fully solid - nothing shows through them anymore.

## 2.1.0
- New: DR34MLESS for the MPC - the same engine on 11 touch pages of sliders (both layers, master, touch, sub oscillator, effects, SPACE, voices and the menu), all 44 factory sounds as MPC programs, the Q-Links on every page

## 2.0.3
- MPE: slide (CC 74 on a note's own channel) now brightens that note alone, like its own bend and pressure

## 2.0.2
- New: LFO SYNC (menu: TIME) - the sub oscillator on your DAW's tempo: 1/1 to 1/16, triplets and dotted; when the transport starts it sits where the bar puts it. (Thanks Non Person!)

## 2.0.1
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 2.0.0
- New: VCM (Voice Component Modeling) - every voice its own small, fixed character: a few cents of tuning, the filters a little brighter or darker, the envelopes a shade quicker or slower, its level. One control for the amount (MENU > VOICE > VCM, and on the phone remote), 0 = off, saved with the patch. Old patches and projects sound exactly as before. (Thanks maxhult830 for the idea!)
- New: SIGNATURE - 10 new patches right at the front, made to start a track: MIDNIGHT OATH, CHROME RAIN, VELVET ENGINE, SODIUM HAZE, LAST TRAIN NORTH, PAPER LANTERNS, HOLLOW SUN, STATIC PRAYER, IRON TIDE, DREAM RECALL. A new instance opens with MIDNIGHT OATH; projects saved before keep their patch.
- Better filters: the high-pass and low-pass now behave like the transconductance (OTA) filters of the late-seventies instruments they come from - a rounder, creamier sweep and a resonance that swells instead of whistling, run at twice the rate so nothing gets grainy. Patches keep their levels.
- The "?" button now sits right beside PHONE, and its menu has "Section zoom" (on by default; one setting for all SWTD plugins) - turn it off if you don't want the panel to zoom when you click a section's name.

## 0.5.11
- Tests: a click test (wave, the effects in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 0.5.10
- The box for typing a value (Cmd/Ctrl-click on a control) and the patch-name box now close when you click anywhere else, without applying - like Esc.

## 0.5.9
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 0.5.8
- Panel: more room between the small print under a fader and its name below it (they no longer sit stacked on each other) – thanks Non Person

## 0.5.7
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 0.5.6
- New: type a value in. Ctrl-click (Mac: Cmd-click) a knob or slider, type the value - with or without its unit, e.g. 1.2k, 350 ms, 40 - and press Enter: the control jumps there. Esc cancels.

## 0.5.5
- Fix: A patch you wrote as USER no longer jumps back to the last factory patch when you load it (Cubase and other VST3 hosts). (Thanks Non Person for the report!)
- Fix: Loading a DAW preset (e.g. Cubase's own preset browser) now also shows the name of the patch it was saved with, not the patch you had open before.

## 0.5.4
- New LOW SPLIT block on the panel and in STUDIO VIEW (next to the ribbon): OCTAVE turns on one extra voice below the split point, the same sound at 0, -1 or -2 octaves (last-note, with its own glide). SPLIT POINT: press it, then play a key - that key is the lowest of the upper part (mouse wheel on the readout moves it by one key). Kept when you change patches.

## 0.5.3
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.5.2
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.5.1
- The sustain pedal (CC 64) now holds the notes like on any keyboard; when it comes up they fade with their own release, at least as long as the SUSTAIN slider.

## 0.5.0
- New look: DR34MLESS's own night-city panel - a gunmetal chassis between black aluminium rails, every section a plate of its own, machined slider caps with a glowing inlay (amber for layer I, cyan for layer II), an amber display with new keys (WRITE, INIT, NEXT, PREV, LIST, MENU), the effects row built into the same chassis.
- New names for the factory patches: the NIGHT CITY sounds (NEON DUSK, HIGHRISE BRASS, RAIN BLUES, AFTERGLOW, OLD PHOTOGRAPH, LATE LOUNGE, SKYLINE STRINGS, GLASS BELLS, NIGHT FLUTE, UNDERCITY and more). They sound as before and keep their places, so your projects still load the same patch.
- The studio view's skyline is new: more towers far off in the haze, warning lights on the roofs.

## 0.4.3
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.4.2
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.4.1
- Larger print on the panel, easier to read, also on a 1080p screen. All names now have the same height; one with little room beside it is set a little narrower instead of smaller.

## 0.4.0
New: the first ten patches made again, from what players love the great dual-layer polysynths for - two layers a few cents apart, the HPF and LPF band that the IL/AL envelope sweeps, velocity for the bite and pressure for brightness and vibrato, the small scoop into each note. Brighter and clearer, and they sound alive without aftertouch too.
New: SPACE is smoother - twice the lines and a diffuser in every one of them: no metallic ring, a denser, wider tail.
Changed: less hall in every factory patch - shorter, darker and under the sound, as one would set it in a mix.

## 0.3.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.3.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.2.0
New: PHONE REMOTE. Click PHONE in the expander (studio view: MENU > PHONE REMOTE), switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets both layers' filters, envelopes and levels, the master section, ring mod, chorus, tremolo, SPACE, ALL OFF and the presets - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.1.5
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.1.4

- Larger print on the panel, easier to read (users found it too small).
- The window opens as large as fits the screen the first time; after that it keeps the size you left it at.
- Section zoom: click a section's name (VCO, VCF, VCA, TOUCH RESPONSE, or a group on the master row and the
  expander) to show it as large as the window allows; the X, ESC or a click beside it goes back.

## 0.1.3

- Fixed: loud bursts through SPACE (reported with TIMPANI and CLARINET, Cubase on Windows). Now and then the
  reverb read one value past the end of its delay lines; on Windows that could be any number at all - a burst,
  coming round again with the reverb's slow movement. The reads stay inside their lines now.
- A new memory check (in the tests): every patch at 44.1, 48, 88.2 and 96 kHz under the address and
  undefined-behaviour sanitizers.

## 0.1.2

- Fixed: notes that went on sounding for ever. A patch chosen while keys were held (browsing patches while a loop
  plays, say) from a poly patch into a mono one - HOVER GLIDE, TRUMPET, CLARINET, OBOE, DUAL BASS - left the held notes stuck,
  beating against each other in loud, regular swells. A new voice mode now lets go of what was sounding.
- The PWM SPEED slider goes down to 0.25 Hz (was 0.7): the slow pulse-width sweeps of RAIN BLUES, AFTERGLOW,
  OLD PHOTOGRAPH and SWELL PAD now move as slowly as they were meant to.
- A new test plays every patch through the plugin as a host does, and browses them while playing.

## 0.1.1

- New slider caps: upright and square on their slots like the real ones - flat-topped moulded blocks with rounded
  edges and an index groove, lit by the lamp (soft shadow, a partial reflection in the gloss), each one a little
  different (yellowed, faded, rubbed matt, scuffed, now and then a chip). The caps stop short of the slot ends, so
  they no longer cover the printed values.

## 0.1.0

- First version: 8 voices, two layers each (VCO with PWM, saw, noise, sine; HPF + LPF; the IL/AL filter envelope
  IL / AL / A / D / R; ADSR; velocity and pressure per layer), the master section, the expander (ring modulator,
  chorus, tremolo), SPACE (a long dark hall).
- Two views: PANEL (the instrument with its effects unit - played and toured: worn caps, two of them lost, scratches, a chipped
  corner, a scratched OLED) and STUDIO (a city at night behind smoked glass: one layer or both, filter curve, envelopes to drag, the
  touch matrix, SWELL, the ribbon).
- Pressure from channel aftertouch, the newest note only, SWELL (without aftertouch) or MPE; poly aftertouch always.
- 34 factory patches, the night-city sounds first.
- VST3 (Windows, Mac, Linux), AU (Mac), LV2 and Standalone (Linux).
