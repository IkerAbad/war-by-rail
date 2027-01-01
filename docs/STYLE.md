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
| Republic, Nationalists | `kSideLook` in `src/app/app.hpp`, the only place where they are written, with the letters that go on each |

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

## Unit cards

`draw_card()` in `src/app/pictures.cpp`. Square, in the colour of its side. **No bars**: figures and words, here and in every screen.

| Part | Says |
|---|---|
| Frame | The arm, with the NATO sign: crossed lines infantry, diagonal cavalry, dot artillery, oval armour, comb engineers, peak anti-tank, arrow on a base machine guns, wheel transport, cross medical |
| Fill of the frame | Pale: regular troops. Khaki: militia, which is infantry and carries its sign |
| Above the frame | Size: X brigade, XX division. Nothing when the rules do not say it. To come: II battalion, III regiment |
| Beside the frame | Number of the unit, when its name has one |
| Figures | Men, and days until ammunition falls so low that it fights badly, if nobody fights. A battle takes much more |
| Tag on the top edge | In trouble, and why: an icon and a word. White on red when there is no ammunition |
| The enemy | No figures, only what is known: "with casualties", "badly mauled" |

Amber figure: low. Red on paper: in trouble. Brass edge: chosen. Darker plate: it has already acted; its letters keep full strength.

The card says more the nearer you look: the frame alone from afar, then figures, then name and words. The supply layer draws the same cards, under the name, with the same tag for a unit in trouble.

The cards of a zone never leave its borders, because pressing one chooses the zone under it, and never cover a name or another card. When there is no room they say less, in this order: no words, figures under the frame, all in one line, and at last **one card for the whole zone**: the sign most of them carry, how many they are (×4), the men of all, the days of the worst and of the best supplied (0 to 66 d), and on the tag how many are in trouble (1 of 4). The mark of a battle covers no name either.

What is seen on top takes the click: a mark, then the number of a railway, a name, a building or a card, and last the railway under them.

These signs are later than 1936. They are used because they read best.

## Rules

1. Reading comes first. Texture never goes behind small text with less than 4.5:1 contrast.
2. Square corners, edges with light and shadow. No pills, no soft cards, no gradients for decoration.
3. Every figure says what it is, and every problem has a button that takes you to it.
4. Both sides are drawn with the same care. No glorifying, no gore.
5. Everything is ours or has a licence written in `LICENSE`. We look at other games to learn what works; nothing is traced or copied.
6. English is the language of the game: every text is written in English in the code. Spanish is an optional translation in `data/es.txt`; a text without it is shown in English.
7. Look at it at 1100x680 and at 1920x1080, in English and in Spanish.

## Still to do

- Start screen: a real scene of the front instead of hills, a sun and a train.
- Buildings, trains and trucks with their own drawings instead of coloured squares.
- Map: a paper sheet with folds, grid and hand-drawn notes; seasons, smoke, craters.
- Spot photographs or drawings for reports and decisions.
- Sound: telegraph, trains, distant guns, rain.
