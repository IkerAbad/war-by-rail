# Badges: flags and emblems for the corner of a unit card

The colour of a card says the side and its sign says the arm and size. The badge in the corner says **where it is from**: the flag of a country, or the emblem of a corps with a character of its own. This is the list to draw from. How they are drawn: `docs/BADGE_ART.md`.

Date format is day month year. "End" means the end of the war, 1 April 1939.

## How to read it

**How sure we are**, one word per row:

| Word | Means |
|---|---|
| `law` | Read in the law or gazette that created it, or in its official copy |
| `study` | Read in a signed study, a museum or an official history |
| `second` | Read in a second-hand collection, above all Flags of the World (FOTW). Good enough to draw, to be replaced when a better source turns up |
| `pending` | Not found, or the sources contradict each other. Do not draw it as fact |

- **Small** is the mark that must survive at 16 x 10 pixels. It is our advice, not history.
- **Ratio** is height to width. All badges share one 16 x 10 box, so the true ratio only matters in the large version. Square flags stay square.
- **Shades.** Almost no law of the time fixes a shade, so the exact tones are ours to choose. The modern codes quoted in some sources are not evidence for 1936.
- **Pictures.** No image was copied, and none may be traced. We could not confirm a free licence for any reference picture, so none is offered: draw from the words. FOTW, the Virtual Spanish Civil War Museum and the shops that sell old badges all keep their rights.
- **How it was read.** The pages were read as text, through a tool that summarises them, and not as pictures. Text in quotation marks was returned as literal by that tool: check it against the page before printing it in the game.

## Rules that hold for every badge

1. **No badge is the normal case.** An ordinary unit of either army carries none.
2. **One badge per card.** A foreign unit shows its country. A Spanish unit with an identity shows its corps.
3. **The badge follows the date.** It changes on the day in the table.
4. **A country has the same badge on both sides** unless its people fought under different flags. That happened with Germans, Italians and Russians: see "Three cases to get right".
5. **Ships keep two facts:** the flag they fly and the country that sells the cargo. Ships sailed for the Republic under British, Dutch, Norwegian, Swedish, Finnish and Belgian flags, among others ([García Santamaría and Sánchez Illán 2024][hn], p. 38).
6. **Aircraft in Spain wore the marks of the side they served**, not their own. A German or Italian squadron still gets its country badge, because the badge says origin.

## Three cases to get right

**Germans and Italians fought on both sides.** The same flag for both would be false.

| Who | Badge | Why |
|---|---|---|
| Germany as a state: Condor Legion, warships, arms, cargoes | Black cross | The rule of the project. The cross is a real military mark of those dates, see below |
| German volunteers of the International Brigades | Black, red and gold, flat horizontal stripes | **Our convention.** It was the flag of the Republic that fell in 1933 ([FOTW][de19]). The flags we could trace for the Thaelmann units in Spain were red, with white letters ([Sorando][sor]; [Herreros 2003][her]) |
| Italy as a state: CTV, aircraft, warships, arms | Tricolour **with** the arms of Savoy | [Law of 1925][it] |
| Italian volunteers of the International Brigades | Tricolour **without** arms | **Our convention**, with some support: the Garibaldi Battalion's flag was "probably" red with the Italian tricolour in the corner, known from a black and white photograph ([Herreros 2003][her]) |

The sample picture of 1 January 2027 puts the arms of Savoy on the XII Brigade of the Republic. That has to change when the cards are drawn.

**Russians too.** The Soviet flag is only for the men, arms and ships that the Soviet Union sent to the Republic. Between 150 and 170 White Russians fought for Franco ([Núñez Seixas and Beyda 2024][rus]). They asked for a unit of their own and did not get it. The largest group joined the Carlist Tercio Doña María de Molina; others served in the Tercio de Navarra, the Legion and the Italian CTV. So they show the badge of that unit, and never the Soviet flag.

**The black cross.**
- Shape: an upright cross with four equal straight arms, black, with a narrow white band along the sides of each arm. The ends of the arms stay open, without white.
- An order of 8 August 1935 set it for aircraft, and one of 2 July 1936 named it the military national insignia and gave its measurements ([Panzerworld][pz], citing the file RL 2-III/130). We have not seen the measurements: `pending`.
- Small: black cross on a pale box, arms about a quarter of the height.
- It stands for Germany everywhere, ships and cargoes included. German ships really flew another flag, and the game should say so in one line of its manual.
- **Never drawn:** the swastika, the eagle that holds it, runes, the skull of the tank crews, or the standard given to the Condor Legion in 1939.
- German law forbids the signs of the Nazi organisations, such as the swastika and the SS runes ([German media authority][bzkj]). That text does not mention the black cross either way. Whether the cross is safe for sale in Germany is `pending`: ask a lawyer before Steam.

## Keys for the data

One word per badge, so that units, ships, cargoes and drawings speak of the same thing. Proposed here, in the form the unit data accepts (small letters, digits, `_` and `-`).

- **Country:** `albania argentina australia austria belgium bolivia bulgaria canada china costa_rica cuba czechoslovakia denmark el_salvador estonia finland france germany greece guatemala hungary ireland italy japan latvia lithuania luxembourg mexico morocco morocco_spanish netherlands new_zealand nicaragua norway panama paraguay philippines poland portugal romania soviet_union spain sweden switzerland tangier turkey united_kingdom united_states vatican yugoslavia`
- **Corps:** `legion regulares ifni mehal_la requete falange euzkadi catalonia estat_catala cnt_fai poum pce psoe ugt jsu izquierda_republicana carabineros asalto guardia_civil guardia_republicana international`
- **Bodies:** `non_intervention league red_cross`
- **No second key for Germans and Italians.** The country is the same. The side decides the badge: see the cases above. White Russians have no key: they take the corps of their unit. The same goes for `spain`, by side and date.

## Spain

Needed for trade, ships, diplomacy and reports. Ordinary Spanish units carry no badge.

| Badge | From, to | How it is | Ratio | Small | Sure | Source |
|---|---|---|---|---|---|---|
| Spanish Republic | 27 Apr 1931, end | Three horizontal bands of equal width: red, yellow, dark purple. In the centre, the arms on the back of the five-peseta coins of 1869 and 1870 | 3:5 (Army order of 6 May 1931: 1.35 x 2.25 m) | Three equal bands, purple at the bottom. Leave the arms out | `law` | [Gazette, 28 Apr 1931][gmd118], p. 359-360; [text][law31]; [the order of 1931][ratio] |
| Republic, merchant ships | Same | The same without arms (article 5) | Same | The same badge | `law` | Same |
| Rebels, no common flag | 17 Jul to 28 Aug 1936 | None. Navarre was among the first to take back red and yellow; some units used equal red, yellow and red stripes, often by changing the purple for red | | Plain plate in the colour of the side | `study` | [Larraza and Baraibar][nav], p. 523; [FOTW][es36] |
| Nationalist Spain, first | 29 Aug 1936 to 1 Feb 1938 | Three horizontal bands, red, yellow, red. The decree only says "bandera bicolor roja y gualda". The yellow is twice as wide as each red according to FOTW. Army and Navy flags keep the size they had before the Republic and carry "the current" arms, which were still the Republican ones | | Red, wide yellow, red | `law` for the flag, `second` for the widths | [Decree 77][bjd14]; [Order of 13 Sep 1936][bjd22]; [FOTW][es36] |
| Nationalist Spain, second | 2 Feb 1938, end | The same bands, with the new arms and the eagle of Saint John | | The same badge: the arms cannot be seen at this size | `study` | [Manzano 1997][man], p. 73 |

## Spanish corps: Nationalist side

| Badge | Who carries it | From, to | How it is | Small | Sure | Source |
|---|---|---|---|---|---|---|
| The Legion (Tercio) | Its Banderas | Before the war, end | A halberd with a crossbow and an arquebus crossed over it, and a crown in the middle. Royal crown in 1923, mural crown from 16 Apr 1931. When the crown changed again is `pending` | Three weapons crossing at one point, in the pale ink of the card. No crown | `study` | [El Faro de Ceuta][leg], citing Colección Legislativa no. 532 of 26 Nov 1923; [De Quesada 2014][dq1], p. 15 |
| Regulares | Their five groups (Tetuán 1, Melilla 2, Ceuta 3, Larache 4, Alhucemas 5) and their tabores. Number 1 was called Melilla until 1916 | Before the war, end | Crescent, two crossed rifles for infantry, two crossed lances for cavalry, the number of the group, and a crown: mural under the Republic, removed under Franco | Crescent, points up, with two crossed strokes | `study`; the crescent's position is `pending` | [Martín Cabrero 2012][reg], p. 4-6 |
| Tiradores de Ifni | Their tabores. Unit created on 9 Jun 1934 | Before the war, end | Open yellow star of five points on a red diamond. After 1937, a blue star over a white crescent, points up | Yellow star on a red diamond | `second` | [Wikipedia][ifni], citing Bueno 1971 |
| Mehal-la and Mehaznía | The Khalifa's troops | Before the war, end | The cap carried "el emblema de la Mehal-la", which the source does not describe. Three of them (Tetuán 1, Melilla 2, Larache 3) had the right to the Spanish "Bandera Nacional". The red flag with the green corner was for merchant ships: not theirs | **None.** Do not draw until the emblem is found | `pending` | [El Faro de Ceuta][meh] |
| Requeté | The Carlist Tercios | Before the war, end | Red saltire with ragged edges, like two lopped branches. White field in its classic form; the field of the Carlist one is not stated. Adopted by the Carlists in 1934 or 1935: sources differ. The First Requeté of Pamplona had it on the back of its flag, 88 x 96 cm | Red X on white. At this size the edges are straight | `study` | [La cruz de Borgoña][borg]; [Wikipedia][borgw]; [FOTW][civ] |
| Falange | Its Banderas and Centurias | Before the war, end | Three vertical stripes, red, black, red, with the yoke and five arrows in red on the black. The party of 1937 may have used it in white | Red, black, red, upright, with one light mark in the middle | `second`; the colour of the emblem in 1937 is `pending` | [FOTW, party][fe]; [FOTW, 1937][fet]; [EcuRed][ecu]; origin in 1931 and 1934: [De Lizardi][yugo] |

- **The badges of Requeté and Falange outlive the unification.** The decree of 19 April 1937 joined both militias "conservando sus emblemas y signos exteriores" ([Decree 255, article 3][boe182]). One single badge for the joint party would be wrong for the units. Until when each unit shows it follows the same convention as on the other side: see "When a militia badge goes away".
- **The Army of Africa has no badge of its own.** We found none for the whole. Its parts carry theirs: Legion, Regulares, Ifni, Mehal-la.
- **Monarchists (Renovación Española, JAP) and other small militias:** `pending`.

## Spanish corps: Republican side

| Badge | Who carries it | From, to | How it is | Small | Sure | Source |
|---|---|---|---|---|---|---|
| Euzkadi | The battalions and ships of the Basque Government | 21 Oct 1936 (decree of 19 Oct) until the unit is lost. The Basque Navy lowered it at Santoña on 5 Aug 1937 | Vermilion field, green saltire, white upright cross on top, both reaching the edges. On 5 x 2.80 m the bands are 0.43 m. The first decree said 0.20 m and was corrected on 24 Oct. Ratio 14:25 | White cross over a green X on red. Bands of 1 pixel | `law` | [Basque Government][eus]; [De la Granja 2007][gran], p. 438; [FOTW][pv]; [Basque Auxiliary Navy][mar] |
| Catalonia | Forces of the Generalitat | Before the war, end | Four red bars on yellow (article 4 of the Interior Statute, 25 May 1933). The direction of the bars is not in the text: horizontal on a flag, to be confirmed | Yellow with four red lines | `law` | [Estatut Interior, 1933][cat] |
| Estat Català | Its militia | 1936 to militarisation | The Catalan flag with a blue triangle at the hoist and a white star in it, as defined in 1928. That its militia carried it in the war is `pending` | Blue triangle on red and yellow | `pending` | [Enciclopèdia Catalana][est] |
| CNT and FAI | Anarchist columns | Jul 1936 to militarisation | Two triangles, red and black, first shown in Barcelona on 1 May 1931. Two flags of August 1936 have the colours in opposite order, and a third study says that order and direction vary | Red above, black below, split by a diagonal from the lower hoist to the upper fly. No letters | `study`; that order is our choice | [Navarro 2014][cnt], p. 142-143; [FOTW][cntf]; [Herreros 2025][her25] |
| POUM | Its columns | Jul 1936 to militarisation, late Apr 1937 | Red with hammer and sickle. Nobody is sure if the signs were white or yellow | Red with a white hammer and sickle, no star | `second` | [FOTW][sc] |
| PCE and Fifth Regiment | Communist militias | Jul 1936 to militarisation | Before the war the party used the Soviet flag. Nothing found on the Fifth Regiment's own badge: `pending` | Yellow hammer and sickle on red | `second` | [FOTW][pce] |
| PSOE | Socialist militias | Same | Anvil, book, inkpot and pen, seen on a joint poster of 1937, on red | White anvil on red | `second` | [FOTW][sc] |
| UGT, JSU, Izquierda Republicana | Their battalions | Same | Posters exist, but no description we could read | None until there is one | `pending` | [FOTW][sc] |
| Carabineros | Their battalions and brigades | 21 May 1931, end | Two crossed carbines over a sun with rays. Colour not stated | Two crossed strokes over a round sun | `study` | [Núñez Calvo][car], citing Colección Legislativa del Ejército |
| Guardia de Asalto (Security and Assault Corps) | Its groups, **on both sides** | **Republic:** Mar 1932 to 27 Dec 1936, when the decree that dissolves it is published (article 17). Units at the front kept their name and commanders until they went back to police duty: a date per unit. **Nationalists:** Mar 1932, end. The corps still existed when the law of 8 Mar 1941 replaced it | The letters C and S interlaced under a mural crown, on a blue tunic. Catalan units changed the Spanish arms for the Catalan ones. Changes on the Nationalist side during the war: `pending` | Pale CS on dark blue. The colour of the letters is not stated | `study` for the emblem, `law` for the end dates | [Asalto][asa]; [Toledo][tol]; [Gazette, 27 Dec 1936][grp362], p. 1125; [Gazette, 8 Apr 1941][boe98], p. 2341-2342 |
| Guardia Civil | Its units, **on both sides** | **Republic:** 20 May 1931 to 30 Aug 1936, when it changes its name: next row. **Nationalists:** 20 May 1931, end. There it "se mantuvo intacto" | The letters G and C interlaced inside a wreath, 30 x 20 mm. From 30 Jul 1935 also under a mural crown; both were in use in July 1936. On the Nationalist side it changed again in 1937: how is `pending`, and a collar badge with the royal crown appears in 1938 | GC, one letter over the other. The crown cannot be seen at this size | `study` | [Núñez Calvo 2017][gc]; [collection][gcc]; [Gazette, 31 Aug 1936][gmd244] |
| Guardia Nacional Republicana | The Guardia Civil that stayed with the Republic | 30 Aug 1936 to 27 Dec 1936, dissolved by the same decree as Asalto, and with the same exception for units at the front | The decree changes the name and leaves the uniform to a commission. It names no emblem | None | `law` for the dates, `pending` for the emblem | [Gazette, 31 Aug 1936][gmd244], p. 1564; [Gazette, 27 Dec 1936][grp362], p. 1125; [uniform study][ciia] |

- **When a militia badge goes away. Our convention, the same for both sides:** the badge lasts while the unit keeps its militia name, and goes on the day it becomes a numbered unit of the army. That day is different for each unit and comes with the order of battle.
  - We found no order that takes the emblems away from the Republican militias. The order of 20 October 1936 says that the battalions "tomarán el número correlativo" and ends the commands run by parties, without a word on emblems ([Gazette, 27 Oct 1936][gmd301], p. 515-519).
  - **Requeté and Falange** pass the same test to the end: their Tercios and Banderas went on under their own names (the Tercio Doña María de Molina, for one, in May 1938: [same article][rus]), and Decree 255 also let them keep their emblems. A Tercio or Bandera turned into a numbered unit would lose the badge too.
  - **CNT and POUM** are treated alike. The Durruti Column became the 26th Division, and the POUM militia the 29th, both in April 1937 ([26th][d26]; [29th][d29]; [Durgan][poumd]). Both lose the badge then.
  - Units may have gone on showing their colours after that day: `pending`. If a dated source shows it, that unit keeps its badge, whichever its side. The page of the unit tells where it came from in any case.
- **The red star of the People's Army is not a badge.** It was a rank mark worn by everybody: an order of late 1936 (one source gives no. 226 of 31 October, another no. 223 of 5 November) put a red star of five points on sleeves ([order of 6 Jan 1937][com]; [Naranjo 2023][nar], p. 412-414). Putting it on every card would say nothing.
- **Carabineros, Guardia Civil and Guardia de Asalto split between both sides.** About 5,000 to 6,000 of some 16,000 Carabineros were in their zone in July 1936 ([Wikipedia][carw]). The badge is the same on both sides while each corps lasts there, and the last two do not last the same: see their rows.
- **The Security Corps of the Republic**, which replaced Asalto and the Guardia Nacional Republicana, has no badge here. Its decree leaves the uniforms to a council and names no emblem: `pending`.

## Aircraft marks

Not corner badges, but whoever draws aircraft will need them.

| Side | Mark | From | Sure | Source |
|---|---|---|---|---|
| Republic | Red, yellow and purple roundel and rudder, with red bands on fuselage and wing tips | Roundel from 1931. Date of the bands `pending` | `second` | [FOTW][afmk] |
| Nationalists | Black saltire on a white rudder, roundels painted black. A white saltire on the black disc came later | Order of 8 Aug 1936, the day after a Breguet 19 from Seville was shot down by mistake | `study` | [Air Force academy centre][sanand], citing Salas Larrazábal 1969, p. 78; [Blog de heráldica][aspa] |

## Countries with troops, sailors or airmen in Spain

| Country | On cards of | From, to | How it is | Ratio | Small | Sure | Source |
|---|---|---|---|---|---|---|---|
| Italy | CTV, its aircraft and ships, the mixed "Flechas" brigades it raised | Whole war | Vertical green, white, red. On the white, the royal arms: a white cross on red with a blue edge. State flags add the crown | 2:3 | White cross on a red square, in the middle | `law` | [Law 2264 of 1925][it] |
| Germany | Condor Legion, ships, arms | Whole war | Black cross, see above | | Black cross | `study` | [Panzerworld][pz] |
| Portugal | Portuguese volunteers ("Viriatos"), military mission, transit | Whole war | Vertical: dark green two fifths, scarlet three fifths. On the line, a yellow armillary sphere half as high as the flag, with the arms | 2:3 | Green and red, unequal, with a yellow disc on the line | `second`: the decree of 19 Jun 1911 was not read directly | [FOTW][pt]; [draft with the decree's figures][ptw] |
| Soviet Union | Advisers, tank crews, airmen, ships, arms | Whole war. Flag approved in 1923, and written into the constitution of 1936 | Red. In the upper corner by the staff, gold hammer and sickle, and over them a red star edged in gold. Emblem a quarter of the height, centred a third of the height from the staff | 1:2 | Red with one yellow mark in the corner | `law`; measurements `second` | [Constitution of 1936][su36]; [FOTW][suc] |
| Morocco, Spanish zone | **Merchant ships of the zone only**, never troops | 7 Jan 1937, end | Red, with a green box in the upper corner by the staff, half the height, and a white star of five points in it, made of lines and edged by a thin white braid | | Green corner with a white point, on red | `second`: one author draws a six-pointed star | [FOTW][maes], citing article 3 of the dahir, on the ensign of the merchant navy |
| Morocco, Spanish zone, before that | The same ships | To 6 Jan 1937 | Plain red, in a list of flags of 1934 | | None. A plain red box says nothing, and the later flag would be false | `second` | [FOTW][maes] |
| Morocco, French zone | Trade, recruits | Whole war | Red with a green star of five points made of lines, by dahir of 17 Nov 1915 | | Green star on red | `second` | [CN8IC][macn] |
| Tangier, international zone | Trade, ships, the railway to Fez | Whole war | The flag of the French zone was also its civil ensign. Its arms date from 18 Aug 1938 and its own flag with them only from 1953: do not use it | | As the French zone | `second`, and no date given for that use | [FOTW][tan] |
| Ireland | O'Duffy's Bandera on one side, the Connolly Column on the other | Jan to mid 1937; with the XV Brigade | Vertical green, white, orange. Confirmed by the Constitution on 29 Dec 1937 | 1:2 | Green at the staff, **orange** at the fly | `law` | [Irish Government][ie]; [FOTW][duf] |
| France | Volunteers of the XI to XV Brigades; the Bandera Jeanne d'Arc on the Nationalist side (21 May 1937 to 13 Mar 1938); aircraft, trade, naval patrol | Whole war | Vertical blue, white, red. At sea the widths are 30, 33 and 37 (rule of 17 May 1853) | | Blue, white, red, upright | `law` | [Élysée][fr]; [FOTW][frs]; [Dewaele][jda], p. 287-289 |

- **Regulares are Spanish Army.** They carry their own emblem, not the flag of Morocco. The Mehal-la does not carry that flag either: see its row.
- **The Khalifa's own flag** (green, with a yellow star) is only described in a rule of 1945 ([FOTW][maes]). Do not use it for these years.
- **Flechas brigades.** Only part of their men were Italian: half the officers and a fifth of the troops at the start in Blue Arrows ([catalogue note][flechas]). They keep the Italian badge because Italy raised them. Revise if the order of battle says otherwise.
- **O'Duffy's own flag** was a saffron wolfhound on emerald green, by his own account ([FOTW][duf], quoting *Crusade in Spain*, p. 109). Good for the unit's page, too small for the card.

## International Brigades

**Emblem:** a red star with three points.
- It was the sign of the Popular Front International ([Sorando][sor]) and a Madrid workers' militia, the MAOC, already showed it on 1 May 1936 ([Herreros 2025][her25]). On 31 October 1937 five brigades received a Republican flag with the red three-pointed star on the back ([Herreros 2003][her]).
- **On cards:** brigade headquarters, and battalions or services of many nations. A battalion of one nation shows its country. Small: red star of three points on a pale box, one point up. That way up is `pending`.
- **From, to:** October 1936 to the withdrawal announced on 21 September 1938.
- Their real flags were mostly red with white letters, or the Republican tricolour. Flags of other countries were rare. So a country flag on a battalion card says who its men were, **not what it carried**. The game should say so once.

| Battalion | Brigade | Badge | Note |
|---|---|---|---|
| Edgar André, Thaelmann, Hans Beimler | XI | Germany, black, red and gold | |
| 12 February | XI | Austria | |
| Commune de Paris | XI, then XIV | France | French and Belgian |
| Garibaldi | XII | Italy, no arms | |
| André Marty | XII, and others | France | French and Belgian |
| Dabrowski | XI from 24 Oct 1936, XII from the end of Nov 1936, 150 from Jun 1937, XIII from Aug 1937 | Poland | Poles, with Balkan men at first |
| Palafox | 150, then XIII from Aug 1937 | Poland | Polish and Spanish |
| Mickiewicz | XIII from Nov 1937 | Poland | |
| Rakosi | XIII | Hungary | Hungarian and Spanish |
| Tchapaiev | XIII, then 129 | Three-pointed star | 21 nations |
| Louise Michel | XIII, Dec 1936 to Jan 1937 | France | French and Belgian. Merged into the Henri Vuillemin |
| Henri Vuillemin | XIII | France | |
| Pierre Brachet | XIV from Oct 1937 | Belgium | A Belgian section of Nov 1936 was led by the man it is named after |
| Vaillant-Couturier, Henri Barbusse | XIV | France | |
| Nine Nations | XIV | Three-pointed star | |
| Domingo Germinal | XIV | CNT and FAI, or none | Spanish |
| Lincoln, Washington | XV | United States | Joined in July 1937 |
| Mackenzie-Papineau | XV | Canada | Canadians and Americans |
| British (Saklatvala) | XV | United Kingdom | |
| Connolly Column | XV | Ireland | Company inside other battalions |
| 6 February | XV | France | French and Belgian |
| Dimitrov | XV, then 129 | Three-pointed star | Several Balkan nations |
| Masaryk | 129 | Czechoslovakia | |
| Djakovic | 129 | Yugoslavia | |

Sources: [SBHAC][bi], p. 9-27; [Pietrzak 2021][piet], p. 170-172; [order of battle][bob]. Battalions moved between brigades often: the dates belong to the order of battle, not here. How many men each country sent is disputed, so no figure is given ([Durgan 1999][dur] explains why).

## Countries of volunteers, arms, ships and diplomacy

Read from FOTW unless another source is named, so `second` unless it says otherwise. All were in force during the whole war unless dated. The letters under "Here for" are: **V** volunteers, **A** arms or goods, **S** ships, **P** patrol, **N** member of the Non-Intervention Committee, **D** diplomacy.

| Country | Here for | How it is | Ratio | Small | Source |
|---|---|---|---|---|---|
| United Kingdom | V A S P N | Land: blue field, white saltire, red saltire split and off-centre, red upright cross edged in white. **Merchant ships: red ensign**, red with that flag in the corner (`law`). Warships: white ensign, `pending` | 1:2 at sea | Red cross edged in white, white diagonals, blue | [FOTW][gb]; [Merchant Shipping Act 1894, s. 73][msa] |
| United States | V A | 13 stripes, red and white, blue corner with **48** stars in six rows of eight (4 Jul 1912 to 3 Jul 1949) | 10:19 | Red stripes, blue corner with a few dots | [FOTW][us] |
| Canada | V | Red ensign with the arms of 1921 in the fly. Its maple leaves were **green** until 1957. Never the modern leaf flag | | Red, British corner, pale shield at the right | [Canadian Encyclopedia][ca] |
| Poland | V A N D | White over red, like cinnabar. Plain for the State and its offices. **Merchant ships carry the arms on the white** | 5:8 | White over red | `law`: [Dz.U. 1927, 980][pl], art. 2, 5 and 12 |
| Czechoslovakia | V A N | White over red, with a blue wedge from the staff to the centre | 2:3 | Blue wedge | `law`: [committee report, 1920][cs] |
| Mexico | V A | Vertical green, white, red. On the white, the model of 5 Feb 1934: eagle on a cactus, biting a snake | 2:3 or 4:7, sources differ | Dark bird in the middle | [1934 flag][mx34]; [FOTW][mx] |
| Belgium | V A S N | Vertical black, yellow, red | 13:15; ships 2:3 (Royal Decree of 28 Nov 1936) | Black at the staff | [FOTW][be]; [ensign][bee] |
| Netherlands | V A S N | Horizontal red, white, blue. Colours confirmed by order no. 93 of 19 Feb 1937 | `pending` | Red, white, dark blue | [FOTW][nl] |
| Luxembourg | V N | Horizontal red, white, **light blue** (circular of 12 Jun 1845; no law until 1972) | 3:5 | Very close to the Dutch one | [FOTW][lu] |
| Norway | V S N | Red, with a dark blue Nordic cross edged in white (Act of 10 Dec 1898) | 8:11 | Blue cross in white on red | [facts][no]; [layout][nol] |
| Denmark | V S N | Red with a white Nordic cross | `pending` | White cross on red, off-centre | [FOTW][dk] |
| Sweden | V S N | Blue with a yellow Nordic cross (22 Jun 1906) | 5:8 | Yellow cross on blue | [FOTW][se] |
| Finland | V A S N | White with a blue Nordic cross (law of 29 May 1918) | 11:18 today; 1918 `pending` | Blue cross on white | [law][fil]; [layout][fi] |
| Switzerland | V A | Red square with a white upright cross that does not reach the edges. Its arms are a sixth longer than wide (12 Dec 1889) | 1:1 | White cross on a **square** red box | [FOTW][ch] |
| Austria | V N | Horizontal red, white, red. State flag with a black two-headed eagle (1 May 1934 to 13 Mar 1938). Afterwards part of Germany; its volunteers keep the plain flag | 2:3 | Red, white, red, no eagle | [FOTW][at] |
| Hungary | V N D | Horizontal red, white, green. State flag with the crowned arms | 1:2 | Red over green | [FOTW][hu] |
| Yugoslavia | V N | Horizontal blue, white, red | 2:3 | Blue on top | [FOTW][yu] |
| Bulgaria | V N | Horizontal white, green, red | 3:5 | White on top | [FOTW][bg] |
| Romania | V N | Vertical blue, yellow, red | 2:3 today | Blue, yellow, red, upright | [FOTW][ro] |
| Greece | V A S N | On land, white cross on blue. **Ships: nine blue and white stripes with the cross in the corner.** In this war Greece is above all ships and arms, so use the striped one. Crowns of the kingdom after 1935: `pending` | 2:3 today | Blue and white stripes, white cross in the corner | [history][gr]; [layout][grl] |
| Turkey | N | Red with a white crescent and a star of five points (law of 29 May 1936, no. 2994 or 2995: the sources differ) | 2:3 | White crescent and dot | [FOTW][tr]. If it sold arms: `pending` |
| Albania | V N | Red with a black two-headed eagle. Helmet over the eagle on some models of 1934 to 1939, which ones is `pending` | 5:7 today | Black shape on red | [1934][al34]; [layout][al] |
| Estonia | V S N | Horizontal blue, black, white (law of 27 Jun 1922) | 7:11 | Black in the middle | [FOTW][ee] |
| Latvia | S N | Horizontal carmine, white, carmine, widths 2:1:2 (law signed in Jan 1923) | 1:2 | Dark red with a thin white line | [FOTW][lv] |
| Lithuania | V N | Horizontal yellow, green, red | 2:3 | Yellow on top | [FOTW][lt] |
| Cuba | V | Five stripes, blue and white, red triangle with a white star | 1:2 | Red triangle, blue stripes | [FOTW][cu] |
| Argentina | V | Horizontal sky blue, white, sky blue. The sun was only for the State until 1985 | 1:2 or 2:3 | Sky blue, white, sky blue | [FOTW][ar] |
| China | V | Red with a blue corner and a white sun of twelve rays (decree of 19 Dec 1928 or earlier, sources differ) | 2:3 | Blue corner with a white dot | [FOTW][cn] |
| Philippines | V | White triangle with a yellow sun and three stars, blue over red. Order no. 23 of 25 Mar 1936 | 1:2 | White triangle, blue over red | [FOTW][ph] |
| Costa Rica | V | Horizontal blue, white, red, white, blue, the red twice as wide | 2:3 or 3:5 | Wide red in the middle | [FOTW][cr] |
| Australia | V | Blue ensign for the government, red for ships and civilians: British flag in the corner, a seven-pointed star under it, Southern Cross at the right | `pending` | British corner with white points | [FOTW][au] |
| New Zealand | V | Government ensign, national flag since 12 Jun 1902. Ships: red ensign with four white stars | `pending` | British corner with four points | [FOTW][nz] |
| Panama | S | Four quarters: white with a blue star, red, blue, white with a red star. A flag of convenience: eight of the 90 foreign ships in [this list of losses][ships] | 2:3 | Four quarters, no stars | [flag law][pa] |
| Japan | A D | White with a red disc three fifths of the height. Merchant ships: disc a hair towards the staff (decree 57 of 27 Jan 1870) | 7:10 | Red disc | [FOTW][jp] |
| Bolivia | A | Horizontal red, yellow, green | 2:3 | Red, yellow, green | [FOTW][bo] |
| Paraguay | A | Horizontal red, white, blue, with a small round shield on the white | 3:5, older figure | Like the Dutch one with a dot | [FOTW][py] |
| El Salvador | D | Horizontal blue, white, blue, with the arms. It recognised Burgos on 8 Nov 1936 ([telegram][sal]) | 189:335 | Blue, white, blue | [FOTW][sv] |
| Guatemala | D | Vertical blue, white, blue (1871). In force in 1936: `pending` | `pending` | The same, upright | [FOTW][gt] |
| Nicaragua | D | `pending`: our source contradicts itself on the order of the stripes | 3:5 | | [FOTW][ni]; [telegram of 27 Nov 1936][nic36] |
| Vatican City | D | Vertical yellow and white, with the keys and tiara on the white (8 Jun 1929) | 1:1 | Yellow and white **square** | [FOTW][va] |

**Who sold what**, so that no flag is here by guesswork:
- Mexico, Poland, Czechoslovakia, Belgium (to the Basques), Bolivia, Paraguay, Japan and Finland: small arms that reached the Republic or were shipped to it ([Heinz 2016][heinz], p. 10-21). Some may be resales and not sales by the State.
- Greece and Switzerland: guns through middlemen. Britain and the Netherlands: old airliners, to both sides. United States: fuel to the Nationalists ([Pérez Expósito 2017][perez], p. 9-22).
- Sunk or lost foreign ships by flag: British 29, French 18, Soviet 10, Greek 9, Panamanian 8, Norwegian 4, Danish 3, Dutch 2, Estonian 2, German 2, Belgian 1, Italian 1, Latvian 1 ([list][ships], `second`).
- Dates on which each country recognised Franco's government: [list][recog], `second`.
- Members of the Non-Intervention Committee, 27 countries: [Eden in the Commons, 14 July 1937][nicl].

**To check against a picture.** These details are not in the text we read, and come from how the flags are usually known: the blue over red of the Philippines, the British flag in the corner of the red ensign, the order of colours in the Norwegian cross, the yellow of the Portuguese sphere.

**Countries still without a badge**, `pending`: Cyprus, Jewish volunteers from Palestine (the Botwin Company used Republican colours with letters, [FOTW][civ]), Iceland, Manchukuo, Peru, Chile, Uruguay, Egypt and Brazil.

## Patrols and international bodies

| Badge | On cards of | From, to | How it is | Small | Sure | Source |
|---|---|---|---|---|---|---|
| Non-Intervention Committee | Merchant ships with an observer on board, control ports, land observers | 20 Apr 1937. End `pending` | White with two black balls. It had to be lit at night. How the balls sit, and if it was a pointed pennant, is not in the source. The Irish order of 17 Apr 1937 makes masters fly "the special pennant", without describing it | Two black dots, side by side, on white | `law` that it existed, `second` for the look | [S.R.&O. 76/1937][sro], art. 14; [FOTW][nicf] |
| Patrol warships | British, French, Italian and German ships | 20 Apr 1937. Germany and Italy left after the *Leipzig* affair of June 1937 | The flag of each navy, Germany with the black cross | Country badge | `study` | [Virtual museum][zones]; [Wikipedia][nyon] |
| League of Nations, military commission | The officers who counted the foreign volunteers leaving Spain | Set up on 30 Sep 1938, in Barcelona from 16 Oct 1938 to early 1939 | Flag on its cars. One side: the Republic's colours with the commission's initials. Other side: white with "S. de N." Colour of the letters not stated | White with dark letters "SdN" | `second` | [FOTW][imc] |
| League of Nations, general | Geneva | Whole war | **It never adopted a flag.** The two stars in a blue pentagon date from the New York fair of 1939: do not use them | White with "SdN", and say that it is our sign | `study` | [UN Archives Geneva][lon] |
| Red Cross | Hospitals, trains, ships, the International Committee's delegates | Whole war | Red cross on white, the Swiss colours reversed (Geneva, 27 Jul 1929, article 19) | Red cross on white | `law` | [Convention text][gen] |

**Careful with the red cross.** It is not a free decoration: article 24 of the same convention reserves the sign for protecting medical services. Use it only on those, never as a generic "health" icon, and check with a lawyer before Steam.

## Pairs that look the same at 16 x 10

| Pair | What tells them apart |
|---|---|
| Italy with arms, Italy without, Mexico, Hungary | Cross on red; nothing; dark bird; lying stripes |
| Italy without arms, Ireland | Red against orange at the fly. Push the orange |
| Netherlands, Luxembourg, Paraguay, Yugoslavia | Dark blue; light blue; dot; blue on top |
| Falange, CNT | Three upright stripes; two triangles |
| Soviet Union, PCE, POUM, China | Star over the emblem; no star; white emblem; blue corner |
| Switzerland, Denmark, Red Cross | Square and short arms; cross to the edges and off-centre; colours reversed |
| Czechoslovakia, Cuba, Philippines, Estat Català | Blue wedge; red; white; blue over red and yellow bars |
| Nationalist Spain, Austria, Latvia | Yellow in the middle; wide white; thin dark-red and white |
| Germany of 1919, Belgium | Lying stripes; upright stripes |
| El Salvador, Argentina, Guatemala | Dark blue; sky blue; upright |
| Regulares, Turkey | No red field; red field |

Colour must not work alone, so the name of the country or corps always shows when the pointer rests on the card.

## What is missing

In order of use for November 1936, the first date the game will show on hexagons:

1. Colour and direction of the CNT flag on a dated photograph.
2. Emblems of the Fifth Regiment, UGT, JSU and Izquierda Republicana.
3. Emblem of the Mehal-la, and the crown of the Legion and the Regulares from July 1936.
4. Colour of the yoke and arrows on the Falange flag before and after April 1937.
5. Measurements of the black cross in the order of 2 July 1936.
6. The look of the Non-Intervention pennant, in the British instructions to masters of 1937.
7. The flags of Turkey, Greece, Denmark, the Netherlands and Finland in a list printed at the time. The German Navy's *Flaggenbuch* of 1939 should cover most of them and could replace many `second` rows. We have not read it.
8. Two legal questions before Steam: the black cross in Germany, and the red cross everywhere.

[ratio]: https://crwflags.com/FOTW/FLAGS/es_ratio.html
[grp362]: https://boe.es/gazeta/dias/1936/12/27/pdfs/GRP-1936-362.pdf
[boe98]: https://boe.es/gazeta/dias/1941/04/08/pdfs/BOE-1941-98.pdf
[d26]: https://en.wikipedia.org/wiki/26th_Division_(Spain)
[d29]: https://en.wikipedia.org/wiki/29th_Division_(Spain)
[poumd]: https://libcom.org/article/international-volunteers-poum-militias
[rus]: https://www.cambridge.org/core/product/03934CBB661853E8ED1BF1F039A95719/core-reader
[tan]: https://www.crwflags.com/fotw/flags/ma-t_iz.html
[gmd118]: https://www.boe.es/gazeta/dias/1931/04/28/pdfs/GMD-1931-118.pdf
[law31]: https://crwflags.com/fotw/flags/es_law31.html
[bjd14]: https://boe.es/gazeta/dias/1936/08/30/pdfs/BJD-1936-14.pdf
[bjd22]: https://boe.es/gazeta/dias/1936/09/16/pdfs/BJD-1936-22.pdf
[boe182]: https://boe.es/gazeta/dias/1937/04/20/pdfs/BOE-1937-182.pdf
[gmd244]: https://boe.es/gazeta/dias/1936/08/31/pdfs/GMD-1936-244.pdf
[gmd301]: https://boe.es/gazeta/dias/1936/10/27/pdfs/GMD-1936-301.pdf
[es36]: https://crwflags.com/FOTW/FLAGS/es1936.html
[man]: https://revistas.ucm.es/index.php/MILT/article/download/MILT9797120065A/3402/4329
[nav]: https://ojs.ehu.eus/index.php/HC/article/download/12799/11579
[leg]: https://elfarodeceuta.es/uniformidad-legion/
[dq1]: https://psi329.cankaya.edu.tr/uploads/files/de%20Quesada%2C%20%20The%20Spanish%20Civil%20War%2C%201936%E2%80%931939%2C%20%281%29--Nationalist%20Forces%20%28Osprey%20Publishing%2C%202014%29.pdf
[reg]: https://dialnet.unirioja.es/descarga/articulo/7453897.pdf
[ifni]: https://en.wikipedia.org/wiki/Tiradores_de_Ifni
[meh]: https://elfarodeceuta.es/askaris-oran-soldados-grupos-fuerzas-regulares-indigenas-numero-tres-ceuta-v
[borg]: https://aesvm.com/wp-content/uploads/2018/02/la-cruz-de-borgoc3b1a.pdf
[borgw]: https://es.wikipedia.org/wiki/Cruz_de_Borgo%C3%B1a
[civ]: https://crwflags.com/fotw/flags/es%5Ecivil.html
[fe]: https://www.crwflags.com/fotw/flags/es%7Dfe.html
[fet]: https://www.crwflags.com/fotw/flags/es%7Dfet.html
[ecu]: https://www.ecured.cu/Falange_Espa%C3%B1ola
[yugo]: https://acrobertbrasillach.substack.com/p/el-triple-origen-del-yugo-y-flechas
[eus]: https://www.euskadi.eus/gobierno-vasco/contenidos/informacion/himo_ikurrina/es_461/ikurrina_especi_tecnicas.html
[gran]: https://ojs.ehu.eus/index.php/HC/article/download/4099/3641/14405
[pv]: https://crwflags.com/FOTW/Flags/es-pv.html
[mar]: http://marinavasca.eu/en/actividades.php?o=5
[cat]: https://media.diba.cat/diba/fitxers/arxiu/fulletons/bib_1178_1933_baixa.pdf
[est]: https://www.enciclopedia.cat/gran-enciclopedia-catalana/estelada
[cnt]: https://www.redalyc.org/pdf/5215/521551967008.pdf
[cntf]: https://www.crwflags.com/fotw/flags/es%7Dcnt.html
[sc]: https://www.crwflags.com/fotw/flags/es%7Dsc931.html
[pce]: https://www.fotw.info/flags/es%7Dpce.html
[car]: https://militaresescritores.es/noticias/la-absorcion-del-cuerpo-de-carabineros-xxxviii/
[carw]: https://en.wikipedia.org/wiki/Carabineros
[asa]: http://asalto.amonio.es/asalto_uniforme.htm
[tol]: https://www.vicentetoledo.es/sites/default/files/cusg_Seguridad_Guardias_Asalto.pdf
[gc]: https://jesusnarcisonunezcalvo.blogspot.com/2017/11/
[gcc]: https://www.coleccionguardiacivilagb.com/uniformidad-1931.html
[ciia]: https://ciia-historia-militar.iniseg.es/administracion/public/uploads/adjuntos/la-guardia-civil-su-historia-organizacion-y-sus-uniformes.pdf
[com]: https://www.lavozdelarepublica.es/2017/01/uniformes-de-los-comisarios-del.html
[nar]: https://amesete.es/wp-content/uploads/2023/05/Antiguas%20divisas%20del%20EAE.pdf
[afmk]: https://crwflags.com/FOTW/FLAGS/es%5Eafmk.html
[sanand]: https://www.cud.upct.es/wp-content/uploads/2019/01/la-cruz-de-san-andrs.pdf
[aspa]: https://blogdeheraldica.blogspot.com/2008/12/aspa-negra.html
[it]: https://edizionieuropee.it/law/html/1/zn13_01_00a.html
[pz]: https://panzerworld.com/german-armor-balkenkreuz
[de19]: https://www.fotw.info/flags/de1919.html
[bzkj]: https://www.bzkj.de/resource/blob/130174/3487010270e47902e1ccf9d1406b2591/201802-hakenkreuze-in-filmen-data.pdf
[pt]: https://crwflags.com/FOTW/flags/pt.html
[ptw]: https://pt.wikipedia.com/wiki/Usu%C3%A1ria:Beria/Bandeira_de_Portugal
[su36]: https://www.departments.bucknell.edu/Russian/const/36cons04.html
[suc]: https://www.crwflags.com/fotw/flags/su'.html
[maes]: https://crwflags.com/fotw/flags/ma_es.html
[macn]: https://www.qsl.net/cn8ic/drapeau_du_maroc.html
[ie]: https://www.gov.ie/en/publication/adc448-the-national-flag
[duf]: https://crwflags.com/FOTW/FLAGS/ie%5Eduffy.html
[fr]: https://www.elysee.fr/la-presidence/le-drapeau-francais
[frs]: https://crwflags.com/fotw/flags/fr~ens.html
[jda]: https://recyt.fecyt.es/index.php/Hyp/article/view/44852/26387
[flechas]: https://www.mymilitaria.it/Liste_02/frecce_azzurre.htm
[sor]: https://fiav.org/wp-content/uploads/2021/04/11-14-Sorando-Muzas.pdf
[her]: https://www.flaginstitute.org/pdfs/Sebastia%20Herreros.pdf
[her25]: https://bibliotecavirtual.diba.cat/documents/d/ca-l-altisent/banderes-de-les-brigades-internacionals_2025
[bi]: http://www.sbhac.net/Republica/Fuerzas/EPR/EprM/BrigadasInternacionales.pdf
[piet]: https://revistas.ucm.es/index.php/CHCO/article/download/78176/4564456558755/4564456625296
[bob]: https://en.wikipedia.org/wiki/International_Brigades_order_of_battle
[dur]: https://www.marxists.org/history/etol/writers/durgan/1999/xx/intbrigades.htm
[hn]: https://e-revistas.uc3m.es/index.php/HISPNOV/article/download/8028/6369
[heinz]: https://www.forgottenweapons.com/wp-content/uploads/2016/09/Small-Arms-of-the-Spanish-Civil-War.pdf
[perez]: https://diposit.ub.edu/dspace/bitstream/2445/120807/1/TFG%20P%c3%a9rez%20Exp%c3%b3sito%2c%20Llu%c3%ads.pdf
[ships]: https://en.wikipedia.org/wiki/List_of_foreign_ships_wrecked_or_lost_in_the_Spanish_Civil_War
[nicl]: https://api.parliament.uk/historic-hansard/written_answers/1937/jul/14/spain
[sro]: https://www.irishstatutebook.ie/eli/1937/sro/76/made/en/print
[nicf]: https://crwflags.com/fotw/flags/int_nic.html
[zones]: https://vscw.ca/en/node/661
[nyon]: https://en.wikipedia.org/wiki/Nyon_Conference
[imc]: https://crwflags.com/FoTW/flags/int_limc.html
[lon]: https://libraryresources.unog.ch/UNArchivesGenevaBlog/posts/test-newsletter
[gen]: https://history.state.gov/historicaldocuments/frus1929v01/d215
[gb]: https://www.crwflags.com/Fotw/flags/gb.html
[msa]: https://legislation.gov.uk/ukpga/Vict/57-58/60/section/73/enacted/data.xht
[us]: https://crwflags.com/fotw/flags/us-1912.html
[ca]: https://thecanadianencyclopedia.ca/en/article/red-ensign
[pl]: https://eli.gov.pl/eli/DU/1927/980/ogl/pol/pdf
[cs]: https://psp.cz/eknih/1918ns/ps/tisky/t2659_00.htm
[mx34]: https://crwflags.com/fotw/flags/mx_1934.html
[mx]: https://crwflags.com/FotW/FLAGS/mx.html
[be]: https://www.crwflags.com/fotw/flags/be.html
[bee]: https://www.crwflags.com/fotw/flags/be~civ.html
[nl]: https://crwflags.com/fotw/FLAGS/nl.html
[lu]: https://www.crwflags.com/fotw/flags/lu.html
[no]: https://crwflags.com/FOTW/FLAGS/no_fact.html
[nol]: https://www.crwflags.com/fotw/flags/no.html
[dk]: https://www.crwflags.com/fotw/flags/dk_his.html
[se]: https://www.crwflags.com/FOTW/FLAGS/se_fact.html
[fil]: https://www.crwflags.com/fotw/flags/fi-law.html
[fi]: https://www.crwflags.com/fotw/Flags/fi.html
[ch]: https://www.crwflags.com/fotw/flags/ch.html
[at]: https://www.crwflags.com/fotw/flags/at-34-38.html
[hu]: https://www.crwflags.com/fotw/flags/hu_h918.html
[yu]: https://www.crwflags.com/fotw/flags/yu_shs.html
[bg]: https://www.fotw.info/flags/bg.html
[ro]: https://www.fotw.info/flags/ro.html
[gr]: https://www.crwflags.com/fotw/flags/gr_evna2.html
[grl]: https://www.crwflags.com/fotw/flags/gr_law.html
[tr]: https://www.crwflags.com/fotw/flags/tr.html
[al34]: https://www.crwflags.com/fotw/flags/al_k1934.html
[al]: https://www.crwflags.com/fotw/flags/al.html
[ee]: https://www.crwflags.com/fotw/flags/ee-histo.html
[lv]: https://www.crwflags.com/fotw/flags/lv-hist.html
[lt]: https://www.crwflags.com/fotw/flags/lt.html
[cu]: https://www.fotw.info/flags/cu.html
[ar]: https://www.crwflags.com/fotw/flags/ar.html
[cn]: https://www.crwflags.com/fotw/flags/tw.html
[ph]: https://www.crwflags.com/fotw/flags/ph-hist2.html
[cr]: https://www.crwflags.com/fotw/flags/cr.html
[au]: https://www.crwflags.com/fotw/flags/au.html
[nz]: https://www.fotw.info/flags/nz_ens.html
[pa]: https://crwflags.com/fotw/flags/pa_law.html
[jp]: https://www.fotw.info/flags/jp.html
[bo]: https://www.crwflags.com/fotw/flags/bo.html
[py]: https://www.crwflags.com/fotw/flags/py.html
[sv]: https://crwflags.com/fotw/flags//sv_nat.html
[sal]: https://history.state.gov/historicaldocuments/frus1936v02/d501
[gt]: https://www.crwflags.com/fotw/flags/gt-hist.html
[ni]: https://crwflags.com/fotw/flags/ni.html
[nic36]: https://history.state.gov/historicaldocuments/frus1936v02/d523
[va]: https://www.crwflags.com/fotw/flags/va.html
[recog]: https://en.wikipedia.org/wiki/Dates_of_establishment_of_diplomatic_relations_with_Francoist_Spain
