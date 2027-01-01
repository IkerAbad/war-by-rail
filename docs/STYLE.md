# The look

A command post in Spain, 1936. The player sits at a table with a staff map, files, dispatches and a telephone. Nothing should look like an office program or a phone app.

## Materials, and what each one means

| Material | Used for | Made by |
|---|---|---|
| Olive steel, scratched, with rivets | What stays put: top bar, build bar, map buttons, start screen | `steel.png`, `steeldark.png`, `plate`, `frame`, `key` |
| Paper, stained | What is written: problems, files of a place, reports, cards | `paper.png`, `card`, `tag` |
| Canvas | The table under the cards | `canvas.png` |
| Red key | The one thing that moves the game on. One per screen | `red` |

`tools/textures.py` paints them into `data/ui`. The rules that lay them are at the end of `data/ui.rcss`.

## Colours

| | |
|---|---|
| Steel | `#333a28`, dark `#1f2318`, light `#5b6347` |
| Paper | `#d9cca8`, light `#f0e8cd` |
| Ink | `#22241a`, soft `#5c553a` |
| Brass, chosen or warning | `#c9a13b` |
| Good | `#465f1d` on paper |
| Bad | `#982818` |
| Republic, Nationalists | `#9a2f22`, `#34506a` |

Colour never speaks alone: a state also has a word, a shape or an icon.

## Railways on the map of Spain

Told apart by their shape, without a key, also with all of Spain in a small window: there the lines get thinner, but sleepers and dashes keep their size.

| Line | Drawn as |
|---|---|
| Broad gauge | Thick line; with a pale line inside where the track is double |
| Narrow gauge, of any width | Thin line with sleepers across it |
| Not checked yet (Portugal, France, Morocco) | Broken and paler |

Where two gauges take the same way, they run side by side. Stations appear on coming closer: a white square on broad gauge, a white circle on narrow. Their names come later still, where no town has written its own.

## Letters

- **Saira Stencil One**: titles, big figures, the red key.
- **Special Elite** (typewriter): headings on paper, dates, signatures.
- **Barlow**: everything that has to be read. Tables and figures always.

## Rules

1. Reading comes first. Texture never goes behind small text with less than 4.5:1 contrast.
2. Square corners, edges with light and shadow. No pills, no soft cards, no gradients for decoration.
3. Every figure says what it is, and every problem has a button that takes you to it.
4. Both sides are drawn with the same care. No glorifying, no gore.
5. Everything is ours or has a licence written in `LICENSE`. We look at other games to learn what works; nothing is traced or copied.
6. Look at it at 1100x680 and at 1920x1080, in Spanish and in English.

## Still to do

- Start screen: a real scene of the front instead of hills, a sun and a train.
- Units as staff-map counters, with the symbol of each arm, strength and supply.
- Buildings, trains and trucks with their own drawings instead of coloured squares.
- Map: a paper sheet with folds, grid and hand-drawn notes; seasons, smoke, craters.
- Spot photographs or drawings for reports and decisions.
- Sound: telegraph, trains, distant guns, rain.
