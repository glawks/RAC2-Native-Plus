# Native+ dev66 — menu regression evidence

Date: 5 December 2026. User reports Options submenus no longer appear to open, except Mods, after OpenRAC moved/integrated Keyboard and Mouse settings. The failure persists without Enhanced Camera loaded. Do not treat upstream change as a proven root cause.

## Evidence from supplied sessions

- Pasted text(20261205-142544).txt — initial log.
- Pasted text(20261205-143024).txt — follow-up log without Enhanced Camera.
- image(20261205-142735).webp — user screenshot.
- NTSC-U (SCUS_972.68), Windows, level 6; dev66 loaded; keyboard-mouse 2.3.0 built in; old standalone keyboard-mouse mod not loaded.
- Video bridge unavailable; stock native Video should remain usable.
- Root overlay active; all 24 weapon icons preloaded successfully. This evidence does not establish all Weapons interactions work.

Follow-up log lines 315–332:

```
Native+ menu survey: level=6 source=2670344 expected_options=2670344 ... 
Native+ root state: level=6 page=2670344 ... count=7 ...
Native+ root overlay active level=6 identity=relocated
Native+ options probe: restored
Native+ options probe: waiting: level=6 ... next=2680432
Native+ menu survey: level=6 source=2680432 expected_options=2670344 tab=1 rows=11 enabled=1 table=3761126864 linked_parent=0 ...
Native+ options probe: fallback: page identity level=6 source=2680432 relocated=2670344 linked=0
```

Root and actual Options are distinct. The Options probe's expected address equals the observed root address in this session. The live Options table contains consistent return links to 2680432. Later child transitions request real destinations and return to Options, despite the user reporting inaccessible menus. A native transition may be happening without correct presentation; investigate rather than assuming confirmation is broken.

## Observed table (line 331)

Decimal addresses below are session observations only, not proposed constants. Labels are inferred from the conversation; confirm text IDs against actual source.

| Row | Text ID | Type | Destination | Return |
|---:|---:|---:|---:|---:|
| 0 | 11667 | 3 | 2685448 | 2680432 |
| 1 | 11668 | 4 | 2688536 | 2680432 |
| 2 | 11669 | 5 | 2688840 | 2680432 |
| 3 | 11617 | 3 | 2679360 | 2680432 |
| 4 | 32386 | 3 | 3761127104 | 2680432 |
| 5 | 32387 | 3 | 3761127408 | 2680432 |
| 6 | 11671 | 3 | 2688064 | 2680432 |
| 7 | 11672 | 3 | 2689496 | 2680432 |
| 8 | 32514 | 3 | 3761126560 | 2680432 |
| 9 | 11673 | 3 | 2687152 | 2680432 |
| 10 | 11675 | 12 | 0 | 0 |

Likely order: HelpDesk, Save, Load, Controller, Keyboard and Mouse, Mods, Sound, Camera, Video, Subtitles, Quit Game. Verify rather than hardcode it. Follow-up lines 334–410 show repeated fallback and transitions to child pages. Lines 371–390 show port-statics page accepted as a candidate but refused by panel layout scan (one occupied slot, zero valid); this is a guard, not justification to remove it.

## Questions to resolve in source

- Did keyboard/mouse integration change a native Options descriptor, row order/count, registration ownership, relocation resolution, or callback identity? Compare upstream before/after.
- Why does expected_options resolve to the root? Does parent discovery fail because a port clone or expected row signature changed?
- Are native pages truly hidden or merely left unenhanced? Trace suppression, flags, snapshots, input interception and restoration. Confirm whether users can operate pages with Native+ disabled.
- Is the virtual Native+ row carrier still correctly bound to Mods? Do not conflate entering the port Mods page with general native submenu routing.
- Do port pages need a separate supported adapter, or should they remain native? Check the stock Video fallback and actual built-in keyboard/mouse implementation.

## Targeted acceptance checklist

Use the same OpenRAC build, NTSC-U, current save and level 6 to compare disabled-mod baseline, dev66 and dev67. Then test other planets and restricted menus.

- [ ] Pause root and Options, all live entries, Back and repeated transitions.
- [ ] HelpDesk, controller, keyboard/mouse, sound, camera, subtitles, Video and Mods (including Native+ hub).
- [ ] Save/load/quit with disposable save and explicit confirmation; avoid unintended destructive actions.
- [ ] Controller D-pad/analog, keyboard and mouse; proper disabled rows and no double activation.
- [ ] Unknown/changed menu layout restores native drawing/input; test mock reorder/add/remove cases.
- [ ] Native versus enhanced mode, theme and font fallback; 4:3, 16:9, 21:9.
- [ ] Weapon icons 24/24, cache hits, actual equip and preview; Gadgets equip; no new gameplay hitch.
- [ ] Fresh and migrated configs, launcher/in-game updates; no duplicate mod registrations.
- [ ] With and without Enhanced Camera; avoid conflating pre-existing incompatibilities.

Record exact host commit/build, SDK, mode, level/load identity, config and relevant logs. No code fix or in-game test was performed in preparing these notes.
