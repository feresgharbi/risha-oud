# Risha Oud

![Risha Oud](docs/screenshot.png)

A physically modelled oud for FL Studio (VST3, Windows and macOS), with maqam quarter-tone tuning.

It uses no samples. Each key plays a **double course** (two strings, slightly detuned and plucked a few ms apart). Each string is a digital waveguide, struck by a modelled **risha** (plectrum) and resonating in a bowl-shaped body model. Pitch is accurate to within 1 cent, so quarter tones are correct.

---

## 1. Get the plugin file (no coding needed)

Your computer doesn't need any build tools. GitHub builds the plugin for free:

1. Create a free account at github.com if you don't have one.
2. Click **New repository**, name it `risha-oud`, and set it to Private or Public. Create it.
3. Click **uploading an existing file** and drag in **everything inside this folder**, including the hidden `.github` folder. (If your file browser hides it, turn on "show hidden files". On Windows: Explorer → View → Show → Hidden items.) Commit.
4. Open the **Actions** tab. The "Build Risha Oud" job starts by itself and takes about 10 minutes.
5. When it shows a green tick, open the run and download **RishaOud-Windows** (or **RishaOud-macOS**) at the bottom.

## 2. Install in FL Studio

**Windows**
1. Unzip the download. Copy the folder **`Risha Oud.vst3`** to `C:\Program Files\Common Files\VST3\`
2. In FL Studio: **Options → Manage plugins → Find installed plugins** (wait for the scan).
3. Find **Risha Oud** under *Installed → Generators*, click the star to make it a favourite.
4. Channel rack → **+** → Risha Oud. Play it with your keyboard or the piano roll.

**macOS**
1. Copy `Risha Oud.vst3` to `~/Library/Audio/Plug-Ins/VST3/` (and `Risha Oud.component` to `~/Library/Audio/Plug-Ins/Components/` for Logic/GarageBand).
2. The plugin isn't Apple-notarised, so run this once in Terminal:
   `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Risha Oud.vst3"`
3. Rescan plugins in FL Studio as above.

A standalone app (`Risha Oud.exe` / `.app`) is also included if you want to play without a DAW.

---

## 3. Playing it

### Maqam tuning
Choose a **Maqam**, then set **Tonic** to the note it starts on. Keys that move off piano tuning show a badge on the on-screen keyboard (**1/2** = half-flat).

| Maqam | Traditional tonic | Half-flat notes (with that tonic) |
|---|---|---|
| Rast | C | E½, B½ |
| Bayati | D | E½ |
| Saba | D | E½ |
| Sikah | E (sounds E½) | E½, B½ |
| Huzam | E (sounds E½) | E½ |
| Iraq | B (sounds B½) | B½, E½ |
| Hijaz (expressive) | D | Eb raised 15 ct, F# lowered 15 ct |
| 12-TET | any | none (Nahawand, Kurd, Ajam, Hijaz, Nikriz…) |

To play a maqam on another tonic (Rast on G, Bayati on A…), change **Tonic**. The **Fine tuning** sliders add cents to every C, C#, D… on top of the maqam, so you can make your own scale. For example, set Eb to −20 for Turkish or Iraqi intonation. Double-click a slider to reset it.

### Expression
| Control | What it does |
|---|---|
| **Pitch bend wheel** | Fretless slides. Bend range is set with **Bend** (2 semitones by default) |
| **Mod wheel (CC1)** | Vibrato. Its depth is set with **Vibrato** |
| **Sustain pedal (CC64)** | Lets strings ring |
| **Velocity** | Loudness *and* brightness (a harder risha stroke sounds brighter) |
| **Tremolo** | Rish tremolo: alternating down/up strokes while a key is held (try 10 to 14 Hz) |
| **Slide** | Overlap two notes (legato) and the new note slides from the old pitch, like a fretless glissando |
| Same key again | Re-strikes the ringing string, as a real oud does |

### Sound
* **Brightness**: string tone and attack. **Pluck Pos**: low values pluck near the bridge (thin, nasal), higher values sound rounder.
* **Body**: bowl resonance. **Width**: stereo spread of the course.
* **Sustain / Release**: ring time while held / after release.
* **Detune / Strum**: how far apart the two strings of a course are, in pitch and in time.

Factory presets (FL Studio preset menu): Classic Oud, Taqsim (warm, slow), Tremolo Rish, Bright Turkish Ud, Old Baghdad (dark).

### FL Studio tips
* In the piano roll, use the **channel pitch knob** / pitch-bend automation for slides between notes.
* For maqam changes mid-song, automate the **Maqam** and **Tonic** parameters (*Tools → Last tweaked → Create automation clip*).

---

## Building it yourself (developers)
Needs CMake 3.22+ and Visual Studio 2022 (Windows) or Xcode (macOS). JUCE is downloaded automatically.
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
`Source/OudEngine.h` is the whole sound engine with no framework code. `tests/` holds an offline render/pitch test and a host test that loads the built VST3.

Built with JUCE (AGPLv3 / commercial licence). If you distribute or sell the plugin, check JUCE's licence terms.
