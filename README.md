<p align="center">
  <img src="assets/logo.png" alt="Trauma, in dripping dithered letters" width="760">
</p>

<p align="center"><em>Meetings leave marks. We keep the records.</em></p>

<p align="center"><a href="http://trauma.bloodpkgs.org/">trauma.bloodpkgs.org</a></p>

A meeting recorder for Linux and Windows 11, written in [Blood](https://github.com/anomalyco/blood). It records your microphone and your computer's sound, works out who said what, writes a summary, and saves everything as Markdown in a folder you choose.

It all runs on your computer. The network is only used to download models and to ask GitHub whether there is a new version, which you can turn off.

<p align="center">
  <img src="assets/readme/theatre.gif" alt="The main window: a button to start recording above a beating, dithered heart, with blood dripping from the top edge" width="820">
</p>

**Status:** early. Recording, transcription and speaker names have been tested on a virtual sound card and display on Linux and with computer voices on Windows 11, not yet in real calls. Of the summary models, only Qwen3 1.7B has been tried, on Windows, and it got a day wrong. Check what it writes.

## What it looks like

| | |
|---|---|
| ![Recording screen with a waveform for the microphone and one for the computer's sound](assets/readme/recording.png) | ![Speaker list with buttons to pick a name from the people invited](assets/readme/speakers.png) |
| **Recording.** You and everyone else, on separate tracks. | **Witnesses.** Match the voices to the people invited. |
| ![Transcript with a name and time above every paragraph](assets/readme/transcript.png) | ![Settings with the models to download, listed as donor organs](assets/readme/models.png) |
| **Last words.** Who said what, and when. | **Donor organs.** The models, downloaded from inside the app. |

While it records, Trauma shrinks to a small widget that stays above your other windows, with the time, both waveforms and buttons to pause and stop. Drag it anywhere. Nothing is recorded during a pause. On Wayland, staying on top needs a compositor with layer-shell, which GNOME does not have, and the widget cannot be dragged.

The people and meetings in the pictures are invented.

## Install

### Linux

Download the AppImage from the [latest release](https://github.com/davidsmorais/trauma/releases/latest), make it executable and run it. It uses your system's libraries, listed under **Needs** below.

To build it yourself instead, you need [Blood](https://github.com/anomalyco/blood) 0.0.26, Clang 19 or newer, `unzip`, and the development packages of the libraries below.

```sh
./build.sh     # fetches the engines and builds into dist/; asks for sudo once
./install.sh   # copies it to ~/.local/opt/trauma and adds it to your applications
```

**Needs:** x86-64 from about 2013 on, glibc 2.38 or newer (Garuda, Pop!_OS 24.04), a Vulkan driver, PipeWire with `pipewire-pulse` or PulseAudio, and:

- Garuda: `sudo pacman -S --needed libpulse util-linux curl bzip2 xdg-utils wayland libxkbcommon libxcb harfbuzz fontconfig freetype2 vulkan-icd-loader`
- Pop!_OS: `sudo apt install pulseaudio-utils util-linux curl bzip2 xdg-utils libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 libharfbuzz0b libfontconfig1 libfreetype6 libvulkan1 libgomp1`

### Windows 11

Download `Trauma-<version>-setup.exe` from the [latest release](https://github.com/davidsmorais/trauma/releases/latest) and run it. It installs for you alone, without administrator rights. There is also a `Trauma-<version>-windows-x64.zip` to unpack anywhere, but that one cannot update itself.

The programs are not code-signed, so Windows may warn you the first time.

To build it yourself you need [Blood](https://github.com/anomalyco/blood) 0.0.26, [LLVM](https://github.com/llvm/llvm-project/releases) 19 or newer, PowerShell 7, and the [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022) with **Desktop development with C++**.

```powershell
./build.ps1     # fetches the engines and builds into dist\
./install.ps1   # copies it to %LOCALAPPDATA%\Programs\Trauma and adds it to the Start menu
```

**Needs:** a 64-bit processor from about 2013 on. If a recording has no microphone sound, look under **Settings > Privacy & security > Microphone** and let desktop apps use it. Trauma records the default microphone and speakers, and follows you when you change them during a meeting.

## Use

1. Open **Settings**, choose your notes folder and press **Harvest everything I need**. That's about 3 GB, of which 2.5 GB is the summary model.
2. Press **Open a vein** when the meeting starts and **Stop the bleeding** when it ends.
3. Name the speakers. Changes are written to the note when you press **Stitch it up** or go to another screen.

Recording people without telling them is illegal in many places. Ask first. That goes twice for **Remember voice**, which saves a voiceprint.

### Putting it right

- **A misheard word:** mark it in the transcript with the mouse, or double click it, type what was really said and press ✓. The note changes too.
- **A summary that is off:** press **Tweak** and say what's wrong. The summary model writes it again.
- **Every summary:** under **Settings**, **Instructions for the coroner** says how you want them written.
- **The same word every time:** add it to the **Dictionary** in Settings, with the ways it usually comes out. Parakeet then listens for it. Whisper has no such option, so there only the ways you typed are replaced. It counts from the next transcript on.

`Page Up`, `Page Down`, `Home` and `End` scroll.

### Updates

Trauma asks GitHub for the newest version when it starts, and shows a line at the top when there is one. **Update now** downloads it, compares it with GitHub's checksum and installs it: on Windows with the installer, on Linux by replacing the AppImage. Other copies, such as your own build, the zip or the AUR package, get the link to the release instead. To stop the question, untick it in Settings under **Fresh blood**.

## How it knows who is who

- Your microphone is a separate track, so you are always known. If several people share your microphone, they all count as you.
- Everyone else comes from the computer's sound and is split by voice into Speaker 1, Speaker 2 and so on.
- You can name them by hand, pick from the people invited (typed, or from an `.ics` file), or have Trauma recognise voices you asked it to remember.
- Without headphones your microphone also hears the others. Trauma drops those repeats.

Check the names before you share a note. Two similar voices can end up as one person, and one person can be split in two.

## Files

| Where | What |
|---|---|
| The folder in Settings | Markdown notes. A note you edited yourself is never overwritten: the new version gets a number. |
| `~/.local/share/trauma/meetings` | Transcripts, and the sound until it has been transcribed (115 MB an hour for each track) |
| `~/.local/share/trauma/models` | Downloaded models |
| `~/.local/share/trauma/voices.json` | Remembered voices |

On Windows the last three are in `%LOCALAPPDATA%\Trauma`. `TRAUMA_HOME` moves them. `TRAUMA_LLAMA` points to another `llama-server`.

The calendar reader understands single events and daily or weekly repeats. It does not convert time zones other than UTC: a time in another zone is read as local time.

## Code

| Folder | What |
|---|---|
| `core` | Decisions: joining speech, echo, voices, calendar, notes, prompts. No access to anything outside. |
| `engine` | `trauma-engine`: downloads, transcripts, summaries, updates. `speech.c` is the thin C layer over sherpa-onnx, and `windows.c` records sound on Windows. |
| `app` | The window. Every joke is in `copy.blood`, every pixel in `dither.blood`. |

Test with `blood test core app`. Blood is pre-alpha and changes without notice, so `workspace.blood` pins 0.0.26.

To release, put the version in the three `package.blood` files and `core/update.blood`, describe it in `CHANGELOG.md`, and push a tag with that number.

The logo is drawn by `assets/logo.py`, with the same dithering as the app.

## Made with

- [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) (Apache-2.0) and [ONNX Runtime](https://github.com/microsoft/onnxruntime) (MIT)
- [llama.cpp](https://github.com/ggml-org/llama.cpp) (MIT)
- [wgpu-native](https://github.com/gfx-rs/wgpu-native) (MIT or Apache-2.0)
- [OpenMono and OpenMono Kinky](https://openmono.com) (SIL Open Font License 1.1, in `assets/fonts/OFL.txt`)
- Models, downloaded separately: NVIDIA Parakeet v3 and TitaNet, OpenAI Whisper, pyannote segmentation, Silero VAD and Qwen3. Each has its own licence. Check them before you sell anything built on this.

```text
@@@@@@@@@@@@    @@@@@@@@            @@@@        @@@      @@@    @@@      @@@@       @@@@
%%%%%%%%%%%%    %%%%%%%%%%%        %%%%%        %%%      %%%    %%%%     %%%%       %%%%%
    %%%         %%%    %%%%        %%%%%%       %%%      %%%    %%%%%   %%%%%      %%%%%%
    %%%         %%%     %%%       #%%%%%%       %%%      %%%    %%%%%  #%%%%%      %%% %%%
    ###         ###    ####       ###  ###      ###      ###    ###### ## ###     #### ###
    ###         ###########      *###  ###      ###      ###    ### ##### ###     ###   ###
    ***         **********       **********     ***      ***    ***  ***  ***    **********
    ***         ***     ***     ***********     ***      ***    ***       ***    ***********
    +++         +++     +++     +++     ++++    ++++++++++++    +++       +++   ++++     +++
   =+*+=        +++   =++*++=  ++*+      +++   =+*++*++*++*+  =+*++       ++*+=+*++      +*++
    =*=                 *#=     =*=             =*=+*+=*==*=    *          +*+ =*=        *
    =*=                  =      =*=             =*==*=##+ *     *          =*=  *         *
     *                           *               *  *  =  *    ##=          *   *         #
     *                           *               *  *     *                 *  ##+        +
    ##+                          *               *  *     *                 *  **=
    ##+                          *               * ##+   ##=                *
                                ##=             ##+++=   ++:               ##+
                                ++:              =                          :
```
