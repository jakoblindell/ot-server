#!/bin/bash
# Puts the whole world as a minimap file (tools/worldmap, made with the server
# image) where the website serves it (site: /data/worldmap/<key>.otmm):
#
#   $FILES/worldmap/<key>.otmm   the file, under a random name: the game
#                                server tells it only to those who may see the
#                                full map (data/lib/worldmap)
#   $FILES/worldmap/key          that name
#
# Runs before every server start (run-server.sh). A new map gets a new name,
# so clients may keep the file for good.
set -uo pipefail

FILES=${GAME_FILES:-/srv/game-files}/worldmap
MAP=${WORLD_MAP:-/srv/sabrehaven/world.otmm}

[ -f "$MAP" ] || exit 0
mkdir -p "$FILES" || exit 1
key=$(cat "$FILES/key" 2>/dev/null)
if [ -n "$key" ] && cmp -s "$MAP" "$FILES/$key.otmm"; then
	exit 0
fi
key=$(od -An -N16 -tx1 /dev/urandom | tr -d ' \n')
[ ${#key} = 32 ] || exit 1
cp "$MAP" "$FILES/$key.otmm" && echo "$key" > "$FILES/key" || exit 1
find "$FILES" -name '*.otmm' ! -name "$key.otmm" -delete
echo "world map: new file for the clients"
