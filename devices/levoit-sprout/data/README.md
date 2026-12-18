# Sprout audio files

When you run `esphome run`, the build puts the files in this folder into the `assets` SPIFFS partition.

The build supports up to 6 MP3 files. Put the files that you want here before you build. The build silently skips missing files.

| File | Sound |
|------|-------|
| `100001.mp3` | Summer rain |
| `100002.mp3` | Gentle sea wave |
| `100003.mp3` | Sound 03 |
| `100004.mp3` | Sound 04 |
| `100005.mp3` | Sound 05 |
| `100006.mp3` | Insects chirp by the stream |

The build supports only MP3 files. It skips all `.ogg` files and shows a warning.

## File size

Keep files small. The `assets` partition is approximately **1.44 MB** total (4 MB flash) or **2 MB** (8 MB flash).

If necessary, re-encode the files:
```bash
ffmpeg -i input.mp3 -b:a 32k -ar 32000 -ac 1 output.mp3
```
