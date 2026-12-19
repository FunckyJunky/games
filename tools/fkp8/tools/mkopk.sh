#!/bin/bash
# mkopk.sh [id ...] - one OPK per line of games.txt (or only the ids given): fkp8.funkey + the carts + icon + desktop file + licences
set -e
cd "$(dirname "$0")/.."
mkdir -p opk
grep -v '^#' games.txt | while IFS='|' read -r id name carts author from licence comment; do
    [ -n "$id" ] || continue
    if [ $# -gt 0 ] && ! printf '%s\n' "$@" | grep -qx "$id"; then continue; fi
    d=build/opk/$id; rm -rf "$d"; mkdir -p "$d"
    cp fkp8.funkey "$d/fkp8"
    chmod 755 "$d/fkp8"   # the FunKey only starts it as a program (a copy can lose the x bit)
    for c in $carts; do cp "carts/$c" "$d/$c"; done
    cp "opk/icons/$id.png" "$d/$id.png"
    first=${carts%% *}
    printf '[Desktop Entry]\nName=%s\nComment=%s\nExec=fkp8 %s\nIcon=%s\nCategories=games;\nTerminal=false\nType=Application\n\n' \
        "$name" "$comment" "$first" "$id" > "$d/$id.funkey-s.desktop"
    {
        echo "$name by $author"
        echo "From: $from"
        echo "Licence: $licence"
        echo "Packed for the FunKey S unchanged (the cart as published); played by fkp8."
        echo
        echo "fkp8 = fake-08 (a PICO-8 player, MIT, github.com/jtothebell/fake-08, $(cut -c1-7 fake08/UPSTREAM_COMMIT))"
        echo "with a FunKey S host (screen scaling, buttons, lid / Instant Play, saves)."
        echo "Not related to or supported by Lexaloffle. PICO-8 is worth buying: lexaloffle.com/pico-8.php"
        echo "Font of the on-screen labels: font8x8 by Daniel Hepper (public domain)."
        echo
        echo "=========================== fake-08 and its libraries ==========================="
        cat fake08/LICENSE.MD
    } > "$d/LICENSES.txt"
    rm -f "opk/$id.opk"
    (cd "$d" && mksquashfs * "../../../opk/$id.opk" -all-root -no-xattrs -noappend -no-exports >/dev/null)
    echo "opk/$id.opk  $(stat -c %s "opk/$id.opk") bytes  ($name)"
done
