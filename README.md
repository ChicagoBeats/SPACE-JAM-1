# SPACE JAM VST3 for Windows 7 / 8

## Build on GitHub
1. Unzip. Upload CMakeLists.txt, Plugin.cpp, Presets.h and art.zip to the TOP LEVEL of the repo.
   Keep art.zip zipped.
2. The workflow must be at .github/workflows/build.yml. If your phone cannot upload that folder:
   Add file > Create new file, type the name .github/workflows/build.yml, paste the contents, commit.
3. Open Actions. Wait for "Build SPACE JAM" (or press Run workflow).

## Install
- 32-bit DAW: download SPACE-JAM-Win32. 64-bit DAW: SPACE-JAM-x64.
- Copy "SPACE JAM.vst3" to:
  - 32-bit Windows: C:\Program Files\Common Files\VST3
  - 64-bit Windows, 32-bit plugin: C:\Program Files (x86)\Common Files\VST3
  - 64-bit Windows, 64-bit plugin: C:\Program Files\Common Files\VST3
- Rescan plugins in your DAW. A standalone .exe is in the same download.

web-version.html is the browser synth (not part of the build). Open it in Chrome.
