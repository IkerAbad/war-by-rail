# The engine

`src/engine` runs the war on the map of Spain, hour by hour. It knows nothing about windows, files on disk or clocks. The Madrid front still runs on the older rules in `src/sim`; its systems move here one at a time.

## The pieces

| File | What it is |
|---|---|
| `world.hpp` | `World`: the whole state, as plain data. No logic and no pointers |
| `engine.hpp`, `engine.cpp` | `Engine`: the rules. Holds the map and working memory, never game state |
| `files.cpp` | Saved wars, and scenarios written as text |
| `units.cpp` | What can be asked about the units: stacks, the front, the view from far away |
| `src/app/railway.cpp` | How it looks: reads the world, gives orders |
| `data/scenarios/*.txt` | Where a war starts |
| `tests/engine_test.cpp` | What the engine promises |

```
player, computer, network  --give(order)-->  World  --tick()-->  World + events  -->  screens
```

## What must stay true

1. **Same orders, same war.** On any machine, and also when a game is saved and opened halfway. So the world holds whole numbers only (kilograms, minutes, hexagons), the only chance comes from `World::dice`, and nothing loops over an unordered container.
2. **One way in.** Whoever plays changes the world only through `give()`, which checks the order and says why it refuses it. The computer gets no private door.
3. **Nothing appears or vanishes.** Every kilogram and every locomotive is somewhere.
4. **Everything that happens is an `Event`**, with its place, its hour and what it cost. Reports are made from events, never from guesses. The engine writes no sentences: the screens do, in both languages.
5. **The forecast is the game.** `ahead()` runs the same rules on a copy, so what the player is told is what will happen if nobody interferes.
6. **Fast.** A whole war with 74 services and almost 500 trains takes about 4 seconds.

## The railways

There are several networks and they never join. Two are always there: the Spanish broad gauge (1668 mm, pending) and the narrow lines. The map can bring more, declared in `data/spain/rail.txt`: a foreign railway such as the French one, or a narrow line of its own width that must not run into its neighbour. Each network has its own track on the map, its own locomotives in every depot and its own trains; a service says which one it runs on. Goods change network only by way of a depot: one train unloads them into its stock and another takes them on from there at its own hour. The transfer itself costs no time or men yet.

The map keeps, for each network, which sides of each hexagon the track crosses and where it is double, plus the stations. `tools/hexmap.py` lays a real course on it, says what the file and `rail.txt` look like, and refuses to write a map if most of the file falls outside it. At 4 km two lines of the same network that share a hexagon are joined, whether or not they met there.

A town need not have the track in its own hexagon: if a station of that network stands in the one next to it, trains of the town's depot start and end there (`HexMap::yard`). With several, it is the one named most like the town: "Peñarroya" loads at "Peñarroya-Pueblonuevo". The depot itself is still the town, so it is lost when the town is.

## An hour

`tick()` runs the systems in a fixed order: repair lines, send trains, move them, march the units, and only then advance the clock. A new system takes its place in that list.

- A goods train needs 12 minutes for 4 km on the plain and up to 24 in high mountains.
- A single track takes 2 trains an hour on each stretch, a double one 6, counted apart for each network. Priority decides who goes first.
- A train needs a locomotive and coal for the round trip. Without them it waits, and the delay shows when it arrives.
- A cut is one side of one hexagon, on one network. Trains look for another way; if there is none they stop, and go on once it is mended. Going round counts as being late.
- A train whose depot is lost turns back with its load. An engine returns to its own depot, and only joins another if its own is lost or the enemy is in between.
- A captured hexagon takes the trains on it, and the depot with all it holds.

These figures are first guesses to be balanced.

## Units

A unit has a name, a side, an arm, its size, number, country and corps (`syl::Formation`), its own men, a hexagon and the unit above it. Several share a hexagon. A unit with others under it is a command: its men are only its own, and it fills no front. A unit of unknown whereabouts is off the map.

- **Marching** (`MoveUnit`): 4 km on foot take 60 minutes on the plain, 80 in hills, 120 in mountains, 180 among peaks, 90 in a city, and 60 more across a river with no road. Cavalry takes two thirds of that, armour and transport half. A unit marches 8 hours a day. The foot figures start from "A normal foot march day is 8 hours, for a distance of 32 km at a rate of 4 kph" (US Army, FM 21-18, a later manual); the rest are ours, to be balanced.
- A march crosses only its own side's ground; the last step may take ground the enemy holds and has no units on. If the enemy gets in the way the unit looks for another, and stops if there is none. There is no fighting yet.
- **Stacks** (`stack`, `stacks`): by side, the larger unit first.
- **Front** (`front`): the line is where ground held by one side touches the other's. Each hexagon facing the enemy says how much of it the units fill, in hundredths: a company 10, a battalion 35, a regiment 75, a brigade 100, a division 250, which spills to the hexagons beside it; with the size pending, by its men at 3,500 to a brigade. Guns, anti-aircraft, transport and medical units and commands fill none. All ours.
- **From far away** (`groups`): the units gathered under the division, corps or army above them, with their men and the hexagon of one of them nearest their middle.

## Adding a system

Looking for a way is the dear part: a train or a service that finds none looks again only when `World::network` has grown, which happens when a line is mended or ground changes hands.

1. Its data goes in `World`, listed in `fields()`. That alone saves it, loads it and puts it in the fingerprint. Raise `kVersion` and keep reading the old files.
2. Its limits go in `valid()` in `files.cpp`: a damaged file must be refused, not crash.
3. What the player can do is a new `Order` and its checks in `give()`.
4. What happens each hour is a function called from `tick()`.
5. What is worth telling is a new `What`, with a comment saying what `a` and `b` are, and its sentence in `tell()`.
6. Its promises go in `tests/engine_test.cpp`.

## Scenarios

One thing per line, `#` for comments, `_` for spaces in names, loads in tonnes:

```
date 1936 7 20
depot Valencia engines 12 food 4000 coal 2500
depot Bilbao engines 6 narrow 4 coal 2500
train Valencia Madrid every 12 at 6 priority 1 food 220 fuel 30
train Bilbao Santander narrow every 24 at 6 priority 1 food 50
```

Units, and who holds the ground:

```
hold republic 40.9 -4.0 40.9 -3.0 40.36 -3.0 40.36 -4.0
unit 1_Brigada republic infantry brigade 1 men 3000 country pending corps none at 40.41 -3.70 under 5_Division
unit 5_Division republic infantry division 5 men pending country pending corps none at pending under none
```

- `hold <republic|nationalist>` and three or more latitude and longitude pairs: the hexagons with their centre inside are that side's. Before any depot or unit: the map has the ground of 20 July.
- Arm: `infantry militia cavalry artillery armor engineers machine_gun anti_tank anti_air transport medical pending`. Size: `company battalion regiment brigade division corps army pending`. Number: a figure, a roman numeral, `none` or `pending`.
- `men` are the unit's own, never those of the units under it. `at pending` leaves it off the map. Names are unique.
- A hexagon with units of one side only is that side's; with both, it stays as it was.

A mistake is reported with its line number.
