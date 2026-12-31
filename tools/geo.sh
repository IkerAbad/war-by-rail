#!/bin/bash
# tools/geo.sh <folder>: downloads what tools/spain.py needs (about 200 MB)
set -e; mkdir -p "$1/gn"; cd "$1"
for f in land admin_0_countries admin_1_states_provinces rivers_lake_centerlines rivers_europe; do curl -sSfO "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/ne_10m_$f.geojson"; done
for c in ES PT FR MA DZ AD GI; do curl -sSfO "https://download.geonames.org/export/dump/$c.zip"; unzip -qo "$c.zip" "$c.txt" -d gn; done
