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

The program stops if the database does not give the control count, or if something that it opens from 1936 to 1945 or closes from 1930 to 1936 is not settled. What other sources correct is in `data/spain/rail_changes.txt`, each line with its source; the lines outside Spain are in `data/spain/rail_abroad.txt`.

| | km, by the database | km over the ground | Stations |
|---|---|---|---|
| Broad gauge, opened by 1936 and not closed (control) | 12,135 | 12,352 | 2,012 |
| Out: not open yet on 20 July | 94 | 95 | 13 |
| Out: in the wrong file, metre gauge | 10 | 10 | 2 |
| Out: halts opened long after the war | 0 | 0 | 8 |
| In: Silla-Cullera, widened in 1935 | 25 | 26 | 5 |
| **Broad gauge on the map** | **12,056** | **12,272** | **1,994** |
| Narrow gauge, opened by 1936 and not closed (control) | 5,058 | 5,156 | 1,346 |
| Out: a cableway, two lines closed in the twenties, one station out of place | 51 | 52 | 12 |
| Out: the track was there, but no trains ran | 398 | 404 | 67 |
| Out: halts opened long after the war | 0 | 0 | 7 |
| In: Trubia-Quirós and Teverga | 43 | 44 | 8 |
| In: from the broad file | 10 | 10 | 2 |
| **Narrow gauge on the map, all widths** | **4,662** | **4,755** | **1,270** |

- The database measures on a projection that shortens Spain by about 1.8 %; that is why both columns differ. V. García Lozano ([TST 39, 2019](https://asihf.org/wp-content/uploads/2024/03/TST39_2.pdf), p. 66) quotes 12,253 km of broad and 5,159 of narrow gauge in 1936: his narrow figure counts lines that stood idle.
- The file has 6 narrow stations more than the table, 1,276: where two gauges meet, the station stands on both.
- Double track, by the database: 1,470 km of broad gauge and 179 of narrow. Its years for double track are in part approximate, as it says itself. About 2 km at La Puebla de Híjar are in the database twice.

### What the database gets wrong around the war

Its years near 1936 are not safe. Everything that it closes from 1930 to 1936 or opens from 1936 to 1945 has been looked at one by one:

| What | Open on 20 July? | Source |
|---|---|---|
| Huelva-Ayamonte, 47.8 km | No. Used by the military from 22 August, opened by an edict of 4 September, passengers from 1 August 1940 | M. J. Muriel, [Vía Libre, 2004](https://www.vialibre-ffe.com/noticias.asp?not=1144); C. E. Torres and J. C. López Peco, [Cronología](https://fcmaf.es/Publicaciones/Cronologia_Ferrocarril_Espa%C3%B1a.pdf), FCMAF 2026 |
| Zafra-Jerez de los Caballeros, 46.3 km | No. Goods from 23 November; [others](https://historiaferrocarrilextremadura.blogspot.com/2020/02/estaciones-de-ferrocarril-de-zafra.html) say 8 November | V. García Lozano, TST 39, p. 70 |
| Embajadores station, Madrid | No. It is the underground station, 9 August | [Comunidad de Madrid](https://www.comunidad.madrid/node/73051) |
| Cuenca-Utiel; Alcañiz-Bot-Tortosa; Toledo-Bargas | No. Opened in stretches from April 1938 on | García Lozano, pp. 67-74; Cronología, pp. 19-20 |
| Soria-Castejón; Santiago-La Coruña | No. 30 September 1941 and 14 April 1943 | Cronología, p. 20 |
| Maitena-Barranco de San Juan, Sierra Nevada | No. 1947, or 1944 by the database | [J. Peris Torner](https://www.spanishrailway.com/tranvia-de-granada-a-el-charcon-sierra-nevada/) |
| **Trubia-Quirós, 750 mm**, and the branch of Teverga, 42.7 km | **Yes.** Since 1884, and the branch since about 1902. The database says 1941 | J. M. Fernández Álvarez, [Vía Libre, 2013](https://vialibre-ffe.com/noticias.asp?not=11579); [Peris Torner](https://www.spanishrailway.com/ferrocarril-de-trubia-a-quiros/), who also writes that it was "clausurada en 1910": not followed, against the others, which have it at work until 1963 |
| **Silla-Cullera**, 25.4 km | **Yes, in the broad gauge**, since 1 March 1935. The database only has the metre line that it replaced | [Peris Torner](https://www.spanishrailway.com/silla-a-cullera-silla-al-puerto-de-cullera/) |
| Cariñena-Zaragoza, the metre line; Arriondas-Covadonga; Mazarrón-Puerto | No. Closed in 1933, 1933 and 1935. The last has no source but the database | [Peris Torner](https://www.spanishrailway.com/tranvia-a-vapor-de-arriondas-a-covadonga/) for the second |
| Costa station, Santander, with 300 m of track | Pending: closed in 1936, the month is not known. Out of the map | Database |

### Track without trains

These had their track in place on 20 July 1936, but no service, and are not on the map. A rule that puts an idle line back to work, or lifts it for its rails, is for later: in the war both things were done.

| Line | km | Without trains | Source |
|---|---|---|---|
| Ojos Negros-Sagunto (Sierra Menera), metre | 202 | 1932 to 1940 | J. Olaizola, [Sierra Menera](http://historiastren.blogspot.com/2022/11/sierra-menera-el-mayor-ferrocarril.html); [Peris Torner](https://www.spanishrailway.com/il-de-ojos-negros-a-sagunto-ferrocarril-de-la-compania-minera-de-sierra-menera/) |
| Minas de Cala-San Juan de Aznalfarache, metre | 149 | 25 March 1934 to 1940. Peris Torner also says passengers until 1936 | [Olaizola](http://historiastren.blogspot.com/2026/05/el-ferrocarril-de-las-minas-de-cala-i.html); [Peris Torner](https://www.spanishrailway.com/ferrocarril-de-minas-de-la-cala-a-san-juan-de-aznalfarache-2/) |
| Calahorra-Arnedo-Préjano, metre | 29 | 25 August 1935 to 12 April 1942 | [Olaizola](http://historiastren.blogspot.com/2012/11/la-sociedad-de-ferrocarriles-electricos.html); [Vías Verdes](https://viasverdes.com/itinerarios/cidacos/historia-del-ferrocarril.asp) |
| Fuencarral-Colmenar, 1,445 mm | 15 | 1935 to 1 January 1943. In doubt: Peris Torner adds that it carried food to Madrid in the war, and [a local account](https://fuencarralelpardo.com/2013/01/20/el-tranvia-de-fuencarral-al-soto-de-vinuelas-y-colmenar-viejo/) that it never stopped | [Vía Libre](https://vialibre-ffe.com/noticias.asp?not=1087); [Peris Torner](https://www.spanishrailway.com/ferrocarril-de-madrid-a-colmenar-viejo-fuencarral-colmenar/) |
| Sierra Alhamilla-Almería, metre | 9 | From 17 November 1927; lifted during the war | [Peris Torner](https://www.spanishrailway.com/ferrocarril-de-sierra-alhamilla-al-puerto-de-almeria-the-chorrillo-almeria-railway-c%C2%BA-ltd/) |
| Aznalcóllar-Cuchichón, metre | 3 | 1931 to 1946 | [Peris Torner](https://www.spanishrailway.com/ferrocarril-de-minas-de-aznalcollar-al-rio-guadalquivir-camas/) |

Kept on the map, with doubts: La Loma (Linares-Úbeda), stopped on 21 May 1936 when its current was cut off and handed to the State on the 27th; the Guadarrama line, whose sources contradict each other; Castro-Traslaviña, with a few passenger trains; the quarry of Villavieja, which stopped at some point of 1936.

**Lines may still be missing, and others may be too many.** For idle lines, some fifty of the narrow ones have been looked up, mostly in one page each, and some of those pages were too long to read to the end. Not looked up: most of the broad gauge, the narrow lines of Mallorca, Riotinto and Langreo, the big companies of the north and of Barcelona, Alcoy-Gandía, Mollerusa-Balaguer and the trams of Valencia and Granada, and the mining lines that the database does not hold, such as those of Orconera and Franco-Belga.

### Gauges

The narrow file holds lines of very different widths. Each width is a network of its own, so no train passes from one to another: 1,440 mm (Langreo), 1,435 (Sarriá and Ferrocarriles de Cataluña), 1,300 (Les Serretes), 1,219 (Tharsis), 1,150 (Galdames), 1,067 (Riotinto, Buitrón, Cartagena-La Unión), 914 (Mallorca), 762 (San Telmo and Cueva de la Mora), 750 (San Feliu, Palamós-Gerona-Bañolas, Onda-Grao, Valdepeñas-Puertollano, Sierra Nevada, Trubia-Quirós), 650 (Laviana-Rioseco) and 600 (Guardiola-La Pobla de Lillet). The rest is a metre.

- Nearly all these gauges, and the metre of the others, rest on two specialised websites: spanishrailway.com, by J. Peris Torner, and historiastren.blogspot.com, by J. Olaizola. The page for each line is in `rail_changes.txt`. Only Ujo-Turón is left without one.
- Spanish gauge in 1936: six Castilian feet, 1,672 mm by the order of 31 December 1844 and 1,674 in practice. 1,668 mm came after a Renfe report of March 1955. Source: [Cambio automático de ancho de vía de los trenes en España](https://tecnica-vialibre.es/documentos/Libros/Cambio_ancho_de_via.pdf), 2010, pp. 15 and 24; [University of Cantabria](https://ocw.unican.es/pluginfile.php/3092/course/section/2947/2.0%20Consideraciones%20generales%20sobre%20la%20via.pdf).
- France: 1,435 mm. Source: the same book, p. 16.
- Tánger-Fez: the European gauge, so it is a network of its own. Source: [Peris Torner](https://www.spanishrailway.com/ferrocarril-de-tanger-a-fez-protectorado-de-marruecos/).

### Lines joined by sharing a hexagon

Lines of one gauge that share a hexagon of 4 km are joined on the map, whether they met or not.

- Mended: near Yeles the Malpartida line is kept one hexagon away from that of Ciudad Real; in Gerona, Palamós-Bañolas is a network apart from San Feliu.
- Right as it is: in Bilbao the lines of Plencia, Munguía and Lezama did meet those of Santander and San Sebastián, by Matico-Azbarren since 15 April 1918 and by Luchana and Sondica ([Olaizola](http://historiastren.blogspot.com/2018/11/la-linea-3-de-metro-de-bilbao-mas-de_96.html), [and on Munguía](http://historiastren.blogspot.com/2015/05/el-ferrocarril-de-lutxana-mungia.html)). On the map they also meet across the estuary, which is false but shortens the way by a few kilometres only.
- Left, where the way by the real track is 20 km or longer: Getafe, Linares, Casetas (west of Zaragoza), Valencia, San Vicente de Calders and, the longest, Granollers and Montmeló, where the lines of France and San Juan de las Abadesas run side by side and the real way is by Barcelona, 43 km.

### Names of stations

The database writes the names of today. `rail_changes.txt` has each change with its source, and `tools/rails.py` applies them:

- Later names out: Renfe, Feve, FGC and Euskotren; Quintanilla de Onésimo was Quintanilla de Abajo until 1941, Getafe Industrial was Getafe-Alicante, Zaragoza-El Portillo was Campo Sepulcro, Príncipe Pío was the Estación del Norte. Where no source gives the old name, only the addition is taken off and the line says pending: Santander, Mieres, Plaza de Cataluña, Guadiana.
- 15 halts out because they opened between 1961 and 2008, 11 of them around Madrid. The database gives every station the year of its line, so others like them must remain; those suspected are listed there as pending.
- Some 70 slips put right (Urnieta, Onteniente, Medina de Pomar), and words run together. Accents and capitals are taken from the town beside the station, because the game finds the station of a town by its name.
- `names.txt` gives eight towns their name of 1936: Onteniente, Perelada, Mollerusa, Binisalem, Quintanilla de Abajo, Azaña, San Leonardo and Alcocero. It is not complete.

### Still pending

- Whether stations and towns should bear the Spanish name that the companies and the State used in 1936 (Orense, Lérida) or today's: many have today's.
- Stations whose name joins two places (Galapagar-La Navata) are not recognised as that of the town when it loads in the next hexagon.

- The doubts above, the gauge of Ujo-Turón and the 3 km branch to Parla, which looks like one of today: listed in `rail_changes.txt`.
- Mollet-Caldas de Montbuy, broad, 15 km, is not in the database: closed in 1932, at work again in 1937.
- Trubia stood by Gijón, where there is another place of that name; it is now by its station, 25 km away. The other towns of `places.txt` are where their stations are, or in their province if they had none. The roads around it were laid again by hand, as `tools/spain.py` could not be run.

### Credit inside the game

- Español: «Vías y estaciones de 1936: a partir de Guillermo Esteban-Oliver y Jordi Martí-Henneberg, *Railways of Spain GIS (1848-2023)*, Universitat de Lleida, doi.org/10.34810/data917, licencia CC BY 4.0 (creativecommons.org/licenses/by/4.0). Modificado: líneas abiertas el 20 de julio de 1936, corregidas con otras fuentes y pasadas a hexágonos de 4 km.»
- English: "Railways and stations of 1936: based on Guillermo Esteban-Oliver and Jordi Martí-Henneberg, *Railways of Spain GIS (1848-2023)*, University of Lleida, doi.org/10.34810/data917, licensed under CC BY 4.0 (creativecommons.org/licenses/by/4.0). Modified: lines open on 20 July 1936, corrected from other sources and laid on 4 km hexagons."
