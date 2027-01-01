# History

The game starts from the war as it was: the same railways, towns, garrisons, factories, ships, aircraft and front on the same date. From there the player writes another story.

## Rules

1. **Every historical figure has a source.** Each data file says so in lines that begin with `# source:`. `tools/sources.py` runs with the tests and fails if a file says nothing.
2. **Nothing invented passes for history.** What is missing says `pending`. With `--release` the check fails while anything is pending.
3. **Where sources disagree, the file names them** and says which one is used and why.
4. **Where no figure survives** (the coal in one depot on one day, for instance) it is an estimate: `# source: estimate, <how it was worked out>`.
5. **Both sides get the same care.** Words, maps and figures do not take sides.
6. Sources are read for facts. Texts, maps and tables of others are not copied unless their licence allows it, and then they are credited.

## Where things stand

| What | Now | Source to use |
|---|---|---|
| Coast, rivers | Checked origin | Natural Earth |
| Heights, position of towns | Checked origin | GeoNames |
| Railways, stations, double track | Pending, from memory | Esteban-Oliver and Martí-Henneberg, [Railways of Spain GIS (1848-2023)](https://doi.org/10.34810/data917), CC BY 4.0 |
| Population of each town | Pending, from memory | 1930 census, [INE](https://www.ine.es/inebaseweb/treeNavigation.do?tn=92538); ESPOP 1860-1930, on request to its authors |
| Who held what on 20 July 1936 | Pending, by province with exceptions | To be settled town by town; maps listed in *Mapas y cartógrafos en la Guerra Civil española*, [IGN 2013](https://www.ign.es/resources/acercaDe/libDigPub/Mapas_cartografos_Guerra_Civil.pdf) |
| Roads | Pending, a computed network | To be found: a road map of the 1930s |
| Army, garrisons, units | Not in the game yet | *Anuario Militar de España* 1936; R. Salas Larrazábal, [Aspectos militares de la Guerra Civil española](https://revistas.um.es/analeshc/article/download/108462/143041/606431); M. Alpert |
| Railways during the war | Not in the game yet | V. García Lozano, [TST 39 (2019)](https://asihf.org/wp-content/uploads/2024/03/TST39_2.pdf) |
| Locomotives, wagons, traffic | Pending, invented | *Anuario de Ferrocarriles Españoles* |
| Industry, stocks | Pending, invented | To be found |
| Ships, aircraft, foreign aid | Not in the game yet | To be found |

Known limits of today's map: a railway follows the easiest ground between two stations instead of its real course, and small rivers, forests and the Canary Islands are missing.
