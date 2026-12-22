# Attribution

This is an independent hardware port. Its ESP32-S3 adapter is distributed under GPL-2.0-only. See [LICENSE](LICENSE). No endorsement by the original publisher or the OpenJazz developers is implied.

The setup script retrieves [OpenJazz](https://github.com/AlisterT/openjazz/tree/a1626f4edd4a7af72c54103021790c56d8ecfced), copyright AJ Thomson, Carsten Teibes and contributors, GPL-2.0-or-later. It selects single-player sources and adapts startup, video, file handling and pause handling in a separate generated tree. The upstream checkout remains intact.

See [upstream notices](https://github.com/AlisterT/openjazz/blob/a1626f4edd4a7af72c54103021790c56d8ecfced/doc/licenses.txt) and the original files in ext/xmp, ext/miniz and ext/stb for the bundled third-party components. The small SDL-compatible interface here implements the subset of surface and timing functions used by this port.

The ESP-IDF SDK and tools are installed separately. Game files, music and artwork belong to their respective owners and are not distributed in this repository.
