# RmlUi trial (B600)

A trial on the branch `rmlui`: ReCoF screens written as RML and RCSS pages (the HTML and CSS of game interfaces) and drawn by [RmlUi](https://github.com/mikke89/RmlUi) 6.3 inside the game, instead of VGUI1 panels and VGUI2 dialogs written in C++. Nothing in the game uses it yet: a page opens only from the console.

## Commands

| Command | What it does |
|---|---|
| `rml_demo` | Opens the demo page, `resource/rml/demo.rml`. |
| `rml_open <page>` | Opens an RML page from the game's files, in place of the open one. |
| `rml_close` | Closes the page. Escape does the same. |
| `rml_reload` | Reads the open page and its style sheets again, to edit a page while the game runs. |
| `rml_debug` | Shows or hides RmlUi's debugger over the page: the element tree, each element's styles and the log. |

RmlUi's warnings, such as a missing file or an unknown property, go to the console as `RmlUi: ...`; the other messages need `developer 1`.

## Writing a page

Pages live in `cryoffear/resource/rml` (in the repository `tools/dist_extra/cryoffear/resource/rml`, which `make_dist.py` copies). A path in a page is relative to the page; a path that starts with `/` is from the game folder, so `/gfx/vgui/menu_logo.tga` is the menu's logo. Pictures are TGA files of 24 or 32 bits, uncompressed or run-length, or PNG, JPG and BMP files (read by the game's DevIL.dll).

- `rml.rcss` gives the basic elements their display (RmlUi has no default style sheet), `recof.rcss` the look of ReCoF's menus: dark panels, a title band, the red accent and the Inter font (`font-weight: 600` is Inter SemiBold).
- `dp` is one line of a 1080 line screen, so a page written in `dp` keeps its size on every screen.
- An event attribute is a game command line: `onclick="rml_close"`, `onclick="exec mine.cfg; rml_close"`. The game runs it the next frame.
- The data model `cvars` (on the `body`: `data-model="cvars"`) shows and sets console variables. Numbers: `sensitivity`, `volume`, `music` (MP3Volume), `fov` (default_fov), `hud_scale` (rc_hud_scale), `menu_scale` (rc_menu_scale), `brightness`, `gamma`. Checkboxes: `crosshair`, `smooth_frames` (rc_smoothframes), `speedometer` (rc_speedometer), `subtitles` (cl_subtitles). A slider: `<input type="range" min="0" max="1" step="0.05" data-value="volume"/>`; a value in text: `{{ volume * 100 | format(0) }}%`. The list is `s_RcRmlCvars` in `src/cl_dll/rc_rml.cpp`.

## Seeing a page without the game

```
python tools/rml_preview.py resource/rml/demo.rml demo.png [--size 1920x1080] [--click x y] [--hover x y]
```

It draws the page off screen with the game's renderer (`src/cl_dll/rc_rml_render.cpp`) into a PNG, reading the files from `tools/dist_extra/cryoffear`, then `dist/cryoffear` and `dist/valve`. The cvars have fixed values. It links the objects of the last `python tools/build.py link client`.

## How it works

- RmlUi (MIT) and FreeType 2.15.0 (FreeType License) are built into client.dll from `src/external/RmlUi` and `src/external/freetype`; FreeType has only the TrueType modules, with zlib and SVG turned off in `ftoption.h` and `ftmodule.h`.
- `rc_rml_render.cpp` is RmlUi's GL2 backend for the engine's OpenGL context: each frame it saves the state the engine and the client's renderers leave (GLSL and ARB programs, buffer objects, every texture unit, matrices and attributes) and puts it back after. Its textures are numbered from `1 << 28` up, numbers the engine never binds (B181).
- `rc_rml.cpp` draws the RmlUi context in a VGUI1 panel that covers the screen, the viewport's last child, so it is over the game, the picture menu and the other VGUI1 screens. VGUI1 gives it the mouse, `HUD_Key_Event` the keyboard (the console key stays the console's), and the viewport shows the cursor while a page is open. Files come through the engine's file system.

## Limits

- The engine's pixel format has no stencil buffer, so RmlUi's clip masks do nothing: an element with `overflow: hidden` and `border-radius` or a transform does not clip its children to the rounded or turned shape (plain rectangles clip, with the scissor).
- The GL2 backend has no shaders: gradients (`decorator: linear-gradient(...)`), `filter`, `backdrop-filter` and `box-shadow` are not drawn.
- client.dll grows from 2.3 MB to 4.4 MB.

## Licences

RmlUi: MIT, `src/external/RmlUi/LICENSE.txt`. FreeType: the FreeType License, `src/external/freetype/LICENSE.TXT` and `FTL.TXT` (portions of this software are copyright (c) 2026 The FreeType Project, www.freetype.org). Inter: SIL Open Font License 1.1, `fonts/OFL.txt` next to the fonts. Liberation Sans (the HUD's text, B620): SIL Open Font License 1.1, `fonts/LiberationSans-LICENSE.txt` next to the fonts. `rml.rcss` is RmlUi's sample base style sheet (MIT).
