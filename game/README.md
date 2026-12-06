# Usagi Yojimbo GBC — V22.4

Native Game Boy Color fan adaptation.

## Build requirements

- GBDK 4.5.0
- SDCC 4.5.1
- POSIX-compatible shell

## Build

From this directory:

    GBDK_OUTPUT_DIR=build \
    GBDK_ROM_NAME=usagi-v22.4-ui-fix.gbc \
    GBDK_LCC="$HOME/toolchains/gbdk/bin/lcc" \
    ./build.sh

Adjust GBDK_LCC to match your GBDK installation.

## Output

    build/usagi-v22.4-ui-fix.gbc

## Reproducibility

The exported source was compiled independently and
produced a byte-for-byte identical V22.4 ROM.

Expected SHA-256:

    cd7f2a935ad1482fb9224010333e99052a5bc4d86193117fe03b713b9bc277d3

## Testing limitations

Some historical regression tests require reference
fixtures that are not included in this source export.

A complete uninterrupted title-to-ending playthrough
has not yet been documented.

## Copyright

Unofficial, non-commercial fan adaptation.

The original game, characters, graphics, music and
other third-party materials retain their respective
copyrights.

The MIT license for the standalone engineering examples
does not grant rights to third-party game content.
