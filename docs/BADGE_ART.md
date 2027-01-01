# The drawings of the badges

What each badge is, its dates and its sources are in `docs/BADGES.md`. Here is how it is drawn and what it was checked against.

- `tools/badges.py` paints `data/ui/badges.png`, in the order of `enum Badge`. `tools/badges.py DIR` also paints a sheet with all of them on the two side colours.
- `badge(key, side, day)` in `src/app/badges.hpp` says which one a key has on a day. `badge_of()` picks the one for a card. `badge_cell()` says where it is in the picture.
- Three sizes. **16 x 10** is set pixel by pixel; **32 x 20** and **96 x 60** come from shapes, the last with the true proportions of the flag and its arms. All carry a dark edge of one pixel around them, so that ochre and slate green do not eat yellow or green.
- They are not on the cards yet.

## To add one

Its row in `docs/BADGES.md`, a name in `enum Badge`, a row in `src/app/badges.cpp`, a drawing in `tools/badges.py`, and run that tool. `tests/badges.cpp` fails if a key of the list has no drawing, or a drawing has no key.

## Not drawn, because the list has them as `pending`

`mehal_la`, `estat_catala`, `ugt`, `jsu`, `izquierda_republicana`, `guardia_republicana`, `nicaragua`, `guatemala` (not known if its flag was in force). Nothing either for the rebels before 29 August 1936 or the Spanish zone of Morocco before 7 January 1937.

## Our choices

- **Dark plate, pale emblem:** Legion, Regulares, Guardia Civil and Carabineros, because no source tells the colours. Ifni has the same plate behind its red diamond.
- **No crown** on Legion, Regulares and Guardia Civil: nobody has found when it changed on each side. Asalto keeps its mural crown, in the two bigger sizes.
- **Three-pointed star** with one point up, and **CNT and FAI** with red above: the list advises it and no source settles it.
- **Falange:** the emblem is red on black, a lighter red than the stripes so that it can be seen. The white one of 1937 is `pending`.
- **Spain, Nationalist, first flag:** without arms, as in the decree. Army and Navy flags carried them.
- **United Kingdom:** the Union flag, also for ships. Merchant ships really flew the red ensign, and its drawing is still to do.
- **Germany:** the cross stands on a plain grey box, with its white bands. At 16 x 10 the box is white and the bands are lost in it. Its measurements are ours: those of the order of 1936 are `pending`.
- **Proportions** of Netherlands, Denmark, Australia and New Zealand are `pending`: they take those of the box, 5 to 8. So do the emblems that are not flags.
- **Asalto and Guardia Civil** go on the day of the decree on the Republican side. Units at the front kept their name for longer, each until its own day: that date has to come with the unit.

## Checked against a picture

Each drawing was made from words and then put beside a picture, to look for mistakes. None was traced, and no picture is in the game. They are modern drawings in free packages of Ubuntu 24.04, not photographs of the time: they confirm order, position and shape, **not** shades or what was really carried in 1936.

| Picture | Badges |
|---|---|
| `openclipart-svg` 0.18 | Spanish Republic, Nationalist Spain first flag, Soviet Union, CNT and FAI, Euzkadi, Catalonia |
| `triplea` 1.9.0 | Nationalist Spain second flag, Germany black cross, Italy with arms |
| `freeciv-data` 3.1.0 | Germany of 1919, Italy without arms, Portugal, France, Mexico, Morocco, Ireland, United Kingdom, United States, Canada (old flag), Poland, Czechoslovakia, Belgium, Netherlands, Luxembourg, Norway, Denmark, Sweden, Finland, Switzerland, Austria, Hungary, Yugoslavia, Bulgaria, Romania, Greece, Turkey, Albania, Estonia, Latvia, Lithuania, Cuba, Argentina, China, Philippines, Costa Rica, Australia, New Zealand, Panama, Japan, Bolivia, Paraguay, El Salvador, Vatican |

Where the picture shows a later flag, the list wins: 48 stars, green leaves for Canada, no sun for Argentina, no arms for Costa Rica, Bolivia or Czechoslovakia. The eagle of Mexico was only compared with the present one, not with the model of 1934.

**No picture seen, only words:** Legion, Regulares, Ifni, Requeté, Falange, POUM, PCE, PSOE, International Brigades, Asalto, Guardia Civil, Carabineros, Morocco Spanish zone, Non-Intervention, League of Nations, Red Cross. For POUM and PCE, the hammer and sickle was compared with that of the Soviet flag. Somebody has to put these sixteen beside a photograph before the game is sold: the sites that have them were out of reach.

The way the arms of the Legion cross (halberd upright with its half moon to the left, crossbow from upper left to lower right, arquebus across it) is from [El Faro de Ceuta](https://elfarodeceuta.es/uniformidad-legion/): "media luna hacia la izquierda", "ballesta en banda", "arcabuz pasantes en aspa", read through a tool that summarises.

## Pairs to watch at 16 x 10

Netherlands and Paraguay (dark or middle blue, and a dot), China and the Spanish zone of Morocco (blue or green corner), Australia and New Zealand (white or red stars). The name always shows when the pointer rests on the card.
