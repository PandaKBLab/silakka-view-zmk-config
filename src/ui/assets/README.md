# Paired Color View theme artwork

Five animated scenes use the original PandaKB Color View Studio sprite sheets from [the website source, gh-pages commit 4e9af201](https://github.com/PandaKBLab/color-view/tree/4e9af201d5e9df6403bb88c8bebcaa4790c282b3/themes). Each PNG contains 60 paired 256 x 96 scenes at 10 frames/second. Use `scripts/pack_themes.py` for the Orbit, Analog, Eyes and Quest sheets. Meter uses pixel geometry generated from `paired-themes.js`.

The default Neon Rally artwork comes from a paired Color View Studio v1 JSON export. Run `node scripts/pack_panda.js <export.json>` to regenerate either Rally or Panda. The importer takes the middle 96 rows of each 128 × 128 frame and converts the palette to RGB111. The firmware draws the top and bottom bars with live data. Rally shows the active layer on the left and WPM with a one-minute trend on the right. The export's demo keyboard is ignored.

At configure time `scripts/pack_animation.py` reads the six animation includes for the selected half. Each 15-frame bank has a little-endian row index and deduplicated RLE rows compressed together with LZSS. Only the current bank is expanded in RAM. The generated include lives in the build directory. CI checks the original frame hashes for both sequential playback and arbitrary seeks across themes.
