#!/bin/sh
# MY FUNKEY from the menu: the program is in the firmware (/usr/games/myfunkey) and may not run from the card, because it lends the card to the
# computer. So ask for it and close the start screen: "frontend" then runs it first (tools/myfunkey/home-fw.sh).
[ -x /usr/games/myfunkey ] || exit 0
mkdir -p /mnt/FunKey/.errorlink
touch /mnt/FunKey/.errorlink/show
sync
pkill retrofe 2>/dev/null
pkill gmenu2x 2>/dev/null
pkill errordos 2>/dev/null
pkill pocketdos 2>/dev/null
pkill -x skullray 2>/dev/null
exit 0
