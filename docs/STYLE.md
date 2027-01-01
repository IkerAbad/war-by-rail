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

## Letters

- **Saira Stencil One**: titles, big figures, the red key.
- **Special Elite** (typewriter): headings on paper, dates, signatures.
- **Barlow**: everything that has to be read. Tables and figures always.

## Division counters

`counter()` in `src/app/pictures.cpp`. A square card in the colour of its side, never rounded.

| Part | Says |
|---|---|
| Box | The arm: cross infantry, M militia, diagonal cavalry, dot artillery, oval tanks, arrow machine guns, comb sappers, peak anti-tank, two wheels trucks, small cross medics |
| Bar | Men left by its length, general state by its colour |
| Clip of five rounds | Ammunition, one round for each 20 of 100. Empty and struck out under 15, when a division fights at less than half |
| Tags on the top edge | What is running out: round, loaf, or flag for morale. The round is white on red when there is none left |

The enemy's card has no clip, because its supply is not known. Brass frame: chosen. Dimmed: it has already acted. On the supply layer each division is a small card, struck out if it lacks ammunition or food.

The signs are the usual ones of war games. They have not been checked against the Spanish regulations of 1936: pending.

## Rules

1. Reading comes first. Texture never goes behind small text with less than 4.5:1 contrast.
2. Square corners, edges with light and shadow. No pills, no soft cards, no gradients for decoration.
3. Every figure says what it is, and every problem has a button that takes you to it.
4. Both sides are drawn with the same care. No glorifying, no gore.
5. Everything is ours or has a licence written in `LICENSE`. We look at other games to learn what works; nothing is traced or copied.
6. Look at it at 1100x680 and at 1920x1080, in Spanish and in English.

## Still to do

- Start screen: a real scene of the front instead of hills, a sun and a train.
- Buildings, trains and trucks with their own drawings instead of coloured squares.
- Map: a paper sheet with folds, grid and hand-drawn notes; seasons, smoke, craters.
- Spot photographs or drawings for reports and decisions.
- Sound: telegraph, trains, distant guns, rain.
