<p align="center">
  <img src="assets/logo.png" alt="Trauma, in dripping dithered letters" width="760">
</p>

<p align="center"><em>Meetings leave marks. We keep the records.</em></p>

A meeting recorder for Linux, written in [Blood](https://github.com/anomalyco/blood). It records your microphone and your computer's sound, works out who said what, writes a summary, and saves everything as Markdown in a folder you choose.

It all runs on your computer. The network is only used to download models.

<p align="center">
  <img src="assets/readme/theatre.gif" alt="The main window: a button to start recording above a beating, dithered heart, with blood dripping from the top edge" width="820">
</p>

**Status:** early. Recording, transcription and speaker names have been tested on a virtual sound card and display, not yet in real calls. Summaries have not been tested with the real models.

## What it looks like

| | |
|---|---|
| ![Recording screen with a waveform for the microphone and one for the computer's sound](assets/readme/recording.png) | ![Speaker list with buttons to pick a name from the people invited](assets/readme/speakers.png) |
| **Recording.** You and everyone else, on separate tracks. | **Witnesses.** Match the voices to the people invited. |
| ![Transcript with a name and time above every paragraph](assets/readme/transcript.png) | ![Settings with the models to download, listed as donor organs](assets/readme/models.png) |
| **Last words.** Who said what, and when. | **Donor organs.** The models, downloaded from inside the app. |

The people and meetings in the pictures are invented.

## Install

Download the AppImage from the [latest release](https://github.com/davidsmorais/trauma/releases/latest), make it executable and run it. It uses your system's libraries, listed under **Needs** below.

To build it yourself instead, you need [Blood](https://github.com/anomalyco/blood) 0.0.26, Clang 19 or newer, `unzip`, and the development packages of the libraries below.

```sh
./build.sh     # fetches the engines and builds into dist/; asks for sudo once
./install.sh   # copies it to ~/.local/opt/trauma and adds it to your applications
```

**Needs:** x86-64 from about 2013 on, glibc 2.38 or newer (Garuda, Pop!_OS 24.04), a Vulkan driver, PipeWire with `pipewire-pulse` or PulseAudio, and:

- Garuda: `sudo pacman -S --needed libpulse util-linux curl bzip2 xdg-utils wayland libxkbcommon libxcb harfbuzz fontconfig freetype2 vulkan-icd-loader`
- Pop!_OS: `sudo apt install pulseaudio-utils util-linux curl bzip2 xdg-utils libwayland-client0 libxkbcommon0 libxcb1 libxcb-randr0 libharfbuzz0b libfontconfig1 libfreetype6 libvulkan1 libgomp1`

## Use

1. Open **Settings**, choose your notes folder and press **Harvest everything I need**. That's about 3 GB, of which 2.5 GB is the summary model.
2. Press **Open a vein** when the meeting starts and **Stop the bleeding** when it ends.
3. Name the speakers. Changes are written to the note when you press **Stitch it up** or go to another screen.

Recording people without telling them is illegal in many places. Ask first. That goes twice for **Remember voice**, which saves a voiceprint.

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

`TRAUMA_HOME` moves the last three. `TRAUMA_LLAMA` points to another `llama-server`.

The calendar reader understands single events and daily or weekly repeats. It does not convert time zones other than UTC: a time in another zone is read as local time.

## Code

| Folder | What |
|---|---|
| `core` | Decisions: joining speech, echo, voices, calendar, notes, prompts. No access to anything outside. |
| `engine` | `trauma-engine`: downloads, transcripts, summaries. `speech.c` is the thin C layer over sherpa-onnx. |
| `app` | The window. Every joke is in `copy.blood`, every pixel in `dither.blood`. |

Test with `blood test core app`. Blood is pre-alpha and changes without notice, so `workspace.blood` pins 0.0.26.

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
