<div align="center">
  <img src="https://avatars.githubusercontent.com/u/329755507?s=200&v=4" alt="QSTM" width="120" height="120">

  # QSTM

  Minimalist task manager

  [![License: BSD 2-Clause](https://img.shields.io/badge/License-BSD%202--Clause-AB2B28.svg)](./LICENSE)

  [![Русский](https://img.shields.io/badge/lang-Русский-lightgrey)](README.md)
  [![English](https://img.shields.io/badge/lang-English-blue)](README.en.md)
</div>

## About

QSTM is a minimalist task manager combining functionality with lightness. Supported platforms: Linux, FreeBSD.

## Features

**Configuration**
- **scale** (0.5–10.0) - interface scale (1.0 = 100%)
- **font** - font (fontconfig name or path to .ttf/.otf), monospace
- **font_size** (6–72) - font size at scale=1.0
- **window_width** - window width on startup
- **window_height** - window height on startup
- **refresh_interval_ms** (200–60000) - process list auto-refresh interval
- **default_sort** (0–8) - sort column on startup (0 PID … 8 COMMAND)
- **sort_desc** (bool) - sort descending on startup
- **color_bg** - process list background
- **color_header** - table header background
- **color_text** - text
- **color_text_dim** - inactive text
- **color_border** - lines and borders
- **color_selection** - selected row background
- **color_selection_text** - selected row text
- **color_high_cpu** - high CPU usage highlight
- **color_high_mem** - high memory usage highlight
- **color_status_bg** - status bar background
- **color_confirm_bg** - confirmation dialog background
- **color_confirm_text** - confirmation dialog text

Everything is configured in `~/.config/QSTM/config.conf` after the first launch.

## Build / Run

**FreeBSD**
```
doas pkg install libxcb xcb-util-image xcb-util-keysyms xcb-util-cursor freetype2 fontconfig pkgconf gmake
gmake

./QSTM
```

**Ubuntu/Debian**
```
sudo apt install build-essential pkg-config libxcb1-dev libxcb-image0-dev libxcb-keysyms1-dev libxcb-cursor-dev libfreetype-dev libfontconfig1-dev
make

./QSTM
```

## Technologies

- C11, XCB, FreeType2, Fontconfig

## License

Distributed under the terms of the BSD 2-Clause license, as specified
in the [LICENSE](./LICENSE) file.

```
Copyright (c) 2026, QSBSD Contributors
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```
