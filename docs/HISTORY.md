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
| Railways, stations, double track in Spain | Checked origin, real course; doubts [below](#the-railways-of-july-1936) | Esteban-Oliver and Martí-Henneberg, [Railways of Spain GIS (1848-2023)](https://doi.org/10.34810/data917), CC BY 4.0 |
| Railways of Portugal, France, Morocco | Pending, from memory | To be found |
| Population of each town | Pending, from memory | 1930 census, [INE](https://www.ine.es/inebaseweb/treeNavigation.do?tn=92538); ESPOP 1860-1930, on request to its authors |
| Who held what on 20 July 1936 | Pending, by province with exceptions | To be settled town by town; maps listed in *Mapas y cartógrafos en la Guerra Civil española*, [IGN 2013](https://www.ign.es/resources/acercaDe/libDigPub/Mapas_cartografos_Guerra_Civil.pdf) |
| Roads | Pending, a computed network | To be found: a road map of the 1930s |
| Army, garrisons, units | Not in the game yet | *Anuario Militar de España* 1936; R. Salas Larrazábal, [Aspectos militares de la Guerra Civil española](https://revistas.um.es/analeshc/article/download/108462/143041/606431); M. Alpert |
| Railways during the war | Not in the game yet | V. García Lozano, [TST 39 (2019)](https://asihf.org/wp-content/uploads/2024/03/TST39_2.pdf) |
| Locomotives, wagons, traffic | Pending, invented | *Anuario de Ferrocarriles Españoles* |
| Industry, stocks | Pending, invented | To be found |
| Ships, aircraft, foreign aid | Not in the game yet | To be found |

Known limits of today's map: outside Spain a railway follows the easiest ground between two towns instead of its real course, and small rivers, forests and the Canary Islands are missing.

## The railways of July 1936

`data/spain/rail.txt` is written by `tools/rails.py` from the database of G. Esteban-Oliver and J. Martí-Henneberg (University of Lleida), *Railways of Spain GIS (1848-2023)*, https://doi.org/10.34810/data917, licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Put its four files `vias_*.zip` in a folder:

```
python3 tools/rails.py <folder>
python3 tools/hexmap.py data/spain.map data/spain/rail.txt
```

The program stops if the database does not give the control count. What other sources correct is in `data/spain/rail_changes.txt`, each line with its source; the lines outside Spain are in `data/spain/rail_abroad.txt`.

| | km, by the database | km over the ground | Stations |
|---|---|---|---|
| Broad gauge, opened by 1936 and not closed (control) | 12,135 | 12,352 | 2,012 |
| Out: not open on 20 July | 94 | 95 | 13 |
| Out: in the wrong file, metre gauge | 10 | 10 | 2 |
| **Broad gauge on the map** | **12,031** | **12,247** | **1,997** |
| Narrow gauge, opened by 1936 and not closed (control) | 5,058 | 5,156 | 1,346 |
| Out: cableway, and two lines already closed | 51 | 52 | 11 |
| In: from the broad file | 10 | 10 | 2 |
| **Narrow gauge on the map, all widths** | **5,017** | **5,115** | **1,337** |

- The database measures on a projection that shortens Spain by about 1.8 %; that is why both columns differ. V. García Lozano ([TST 39, 2019](https://asihf.org/wp-content/uploads/2024/03/TST39_2.pdf), p. 66) quotes 12,253 km of broad and 5,159 of narrow gauge in 1936.
- The file has 5 narrow stations more than the table, 1,342: where two gauges meet, the station stands on both.
- Double track, by the database: 1,470 km of broad gauge and 179 of narrow. Its years for double track are in part approximate, as it says itself. About 2 km at La Puebla de Híjar are in the database twice.

### Opened or closed in 1936, one by one

| What | Open on 20 July? | Source |
|---|---|---|
| Huelva-Ayamonte, 7 stretches, 47.8 km, and its stations Aljaraque, Ayamonte, Cartaya, Isla Cristina, La Mezquita, Lepe and La Redondela | No. Used by the military from 22 August, opened by an edict of 4 September, passengers from 1 August 1940 | M. J. Muriel, [Vía Libre, 2004](https://www.vialibre-ffe.com/noticias.asp?not=1144); C. E. Torres and J. C. López Peco, [Cronología](https://fcmaf.es/Publicaciones/Cronologia_Ferrocarril_Espa%C3%B1a.pdf), FCMAF 2026 |
| Zafra-Jerez de los Caballeros, 6 stretches, 46.3 km, and its stations Alconera, Burguillos del Cerro, Jerez de los Caballeros and Llanos de la Granja | No. Goods from 23 November; [others](https://historiaferrocarrilextremadura.blogspot.com/2020/02/estaciones-de-ferrocarril-de-zafra.html) say 8 November | V. García Lozano, TST 39, p. 70 |
| Embajadores station, Madrid | No. It is the underground station, 9 August | [Comunidad de Madrid](https://www.comunidad.madrid/node/73051) |
| Costa station, Santander, narrow gauge, closed in 1936 with 300 m of track | Pending: the month is not known. Out of the map | Database |

Both lines were nearly or wholly built in July: a rule that opens them on their day is for later. No narrow line opens in 1936 in the database.

### Gauges

The narrow file holds lines of very different widths. Each width is a network of its own, so no train passes from one to another: 1,440 mm (Langreo), 1,435 (Sarriá and Ferrocarriles de Cataluña), 1,445 (Fuencarral-Colmenar), 1,300 (Les Serretes), 1,220 (Tharsis), 1,150 (Galdames), 1,067 (Riotinto, Buitrón, Cartagena-La Unión), 914 (Mallorca), 762 (San Telmo and Cueva de la Mora), 750 (San Feliu, Palamós-Gerona-Bañolas, Onda-Grao, Valdepeñas-Puertollano, Sierra Nevada), 650 (Laviana-Rioseco) and 600 (Guardiola-La Pobla de Lillet). The rest is taken as a metre.

- Spanish gauge in 1936: six Castilian feet, 1,672 mm by the order of 31 December 1844 and 1,674 in practice. 1,668 mm came after a Renfe report of March 1955. Source: [Cambio automático de ancho de vía de los trenes en España](https://tecnica-vialibre.es/documentos/Libros/Cambio_ancho_de_via.pdf), 2010, pp. 15 and 24; [University of Cantabria](https://ocw.unican.es/pluginfile.php/3092/course/section/2947/2.0%20Consideraciones%20generales%20sobre%20la%20via.pdf).
- France: 1,435 mm. Source: the same book, p. 16.

### Still pending

- The gauge of 18 lines taken as a metre, one of 750, the end of the Tharsis line at Huelva and whether Minas de Cala was working: listed in `rail_changes.txt`.
- Only what opened or closed in 1936 has been looked at one by one. Other lines may have stood idle that July.
- Station names are those of the database, some of them of today (Tres Cantos, Cartagena-FEVE).
- Lines that share a hexagon and a gauge are joined on the map even if they did not meet.

### Credit inside the game

- Español: «Vías y estaciones de 1936: a partir de Guillermo Esteban-Oliver y Jordi Martí-Henneberg, *Railways of Spain GIS (1848-2023)*, Universitat de Lleida, doi.org/10.34810/data917, licencia CC BY 4.0 (creativecommons.org/licenses/by/4.0). Modificado: líneas abiertas el 20 de julio de 1936, corregidas con otras fuentes y pasadas a hexágonos de 4 km.»
- English: "Railways and stations of 1936: based on Guillermo Esteban-Oliver and Jordi Martí-Henneberg, *Railways of Spain GIS (1848-2023)*, University of Lleida, doi.org/10.34810/data917, licensed under CC BY 4.0 (creativecommons.org/licenses/by/4.0). Modified: lines open on 20 July 1936, corrected from other sources and laid on 4 km hexagons."
