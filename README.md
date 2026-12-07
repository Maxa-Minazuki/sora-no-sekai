<h1 align="center">Sora no Sekai · Broken Sky</h1>

<p align="center"><b>Third-person action RPG in Unreal Engine 5 (C++)</b><br>
Floating sky islands over a sea of clouds, Kage monsters pouring out of sky rifts, and a two-phase boss.</p>

<p align="center"><img src="Docs/screenshots/01_title.png" width="860" alt="Title screen"></p>

<table>
<tr>
<td><img src="Docs/screenshots/03_dialogue.png" alt="Dialogue with portrait cards"></td>
<td><img src="Docs/screenshots/05_boss.png" alt="Boss fight"></td>
</tr>
<tr>
<td><img src="Docs/screenshots/04_wave.png" alt="Enemy wave"></td>
<td><img src="Docs/screenshots/10_menu.png" alt="Pause menu with graphics settings"></td>
</tr>
</table>

## Story

Kaito Amemiya, an exiled sky guardian whose sword absorbs the power of defeated enemies, returns to the
islands when rifts tear the sky open. He fights through waves of Kage to reach Tsukiyomi-no-Kage, the shadow
that guards the rift.

## Features

- **Combat:** light combo, heavy attack, dodge with invulnerability frames, skills with cooldowns, stamina.
- **RPG:** levels and XP, item rarity and loot drops, inventory, NPC quests with an objective waypoint.
- **Enemies:** finite-state-machine AI (idle → chase → attack → stagger), elite variants, a two-phase boss.
- **Presentation:** cel-shaded anime post-process, outlines on characters, dialogue camera with typewriter
  text and portrait cards, title camera, ending and credits.
- **Systems:** pause menu with graphics quality and volume, autosave, new-player hints, packaged Windows build.
- **Audio:** every sound effect and both music tracks are synthesised by a Python script (`Scripts/synth_audio.py`), no third-party audio.

## Architecture: 9 design patterns, all used for real

| Pattern | Where |
|---|---|
| Abstract Factory | `World/SoraEnemyFactory`: a factory per island creates its own enemy family |
| State | `AI/SoraEnemyState`: enemy behaviour as state objects |
| Strategy | skills: interchangeable attack strategies |
| Observer | quest subsystem reacts to kills, pickups and dialogue |
| Prototype | items are cloned from templates when loot drops |
| Bridge | `Combat/SoraWeapon`: any weapon (katana, odachi) pairs with any element (wind, shadow, moon) |
| Command | `Input/SoraCommand`: input mapped to command objects |
| Facade | `Core/SoraGameFacade`: one entry point for UI and game systems |
| Singleton | game subsystems (quests, audio) |

UML diagrams are in [`Docs/uml`](Docs/uml), the full report and slides are in [`Docs`](Docs).

## Tech

Unreal Engine 5.8 · C++ (gameplay, animation instance, HUD on Canvas) · editor Python scripts build the levels
and import assets · tuned for an RTX 3050 laptop GPU.

```
Source/SoraNoSekai/   Characters · Combat · AI · Animation · Items · Quests · Core · UI
Scripts/              level building, asset import, audio synthesis, packaging, autotest
Docs/                 game design document, report, slides, UML (English/Russian/Kazakh)
```

## Running it

The hero character and animations come from **Mixamo** (Adobe). Their licence allows using them in a game
but not redistributing the files, so they are **not in this repository**. To build the full game:

1. Download the character *Ganfaul M Aure* and the *Sword and Shield Pack* from mixamo.com (FBX, with skin).
2. Put them in `SourceArt/Mixamo/` and run `Scripts/import_mixamo.py` from the Unreal editor.
3. Build with `Scripts/build.ps1` and open `SoraNoSekai.uproject`.

Environment art: [Quaternius](https://quaternius.com) (CC0). Everything else is original.

---

**По-русски:** экшен-RPG от третьего лица на Unreal Engine 5 и C++. Парящие острова, волны монстров Кагэ,
босс с двумя фазами, прокачка, лут, квесты, диалоги с портретами. Внутри 9 паттернов проектирования, отчёт,
презентация и UML. Персонаж и анимации из Mixamo в репозиторий не входят из-за лицензии, как их подключить,
написано выше.

<p align="center">Made by <b>Makhambet</b> · Almaty, 2026</p>
