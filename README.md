# War by Rail: Spain 1936

*[English below](#english)*

Juego de estrategia y logística por turnos sobre la Guerra Civil española. Las batallas se ganan o se pierden por lo que llegó antes al frente: fábricas, trenes, depósitos, camiones y las divisiones que dependen de ellos.

**En desarrollo.** Hoy se juega el frente de Madrid, de noviembre de 1936 en adelante, con cualquiera de los dos bandos y en español o inglés. En el mapa de toda España ya circulan trenes con horario, prioridades y cortes de vía; las demás reglas pasarán allí por partes.

![Portada](docs/start.jpg)

![Suministro en el frente de Madrid](docs/supply.jpg)

## Qué hay
- Una cadena de producción completa: minas, acero, química, munición, armas y víveres.
- Vías con capacidad, locomotoras que gastan carbón y camiones que se averían o se pierden.
- Divisiones que diseñas tú, con cada fusil contado desde la fábrica.
- Trabajadores, apoyo de la población, leyes, comercio exterior y dilemas.
- Partes de cada bombardeo, avería y combate: dónde fue, qué rompió y cuánto costó.
- Un mapa de España con hexágonos de 4 km, relieve, ríos y la red ferroviaria.

![Mapa de España](docs/spain.jpg)

El punto de partida será el de la guerra real: cada dato histórico lleva su fuente. Qué está contrastado y qué falta: [docs/HISTORY.md](docs/HISTORY.md).

## Compilar
Hace falta CMake 3.24, Ninja, Python 3 y un compilador de C++20. En Linux:
```
tools/fetch.sh && tools/deps.sh linux
cmake -S . -B build -G Ninja && cmake --build build
ctest --test-dir build
```
Para Windows se compila desde Linux con MinGW: `tools/deps.sh win` y `-DCMAKE_TOOLCHAIN_FILE=cmake/mingw.cmake`.

- `src/engine`: el motor de la guerra en el mapa de España. Cómo funciona y cómo se amplía: [docs/ENGINE.md](docs/ENGINE.md).
- `src/sim`: las reglas del frente de Madrid, el mapa y los textos.
- `src/app`: la ventana, con SDL3, RmlUi y OpenGL 3.3.

## Licencia
© 2026-2027 Iker Abad. Todos los derechos reservados: el código se publica para leerlo, no para reutilizarlo ni distribuir el juego. Detalles y licencias de terceros en [LICENSE](LICENSE).

---

## English

A turn-based strategy and logistics game about the Spanish Civil War. Battles are won or lost by what reached the front beforehand: factories, trains, depots, trucks and the divisions that depend on them.

**In development.** The Madrid front is playable from November 1936, on either side, in English or Spanish. On the map of the whole of Spain trains already run by a timetable, with priorities and cut lines; the other rules will move there step by step.

### What is in it
- A full production chain: mines, steel, chemicals, ammunition, weapons and food.
- Railways with limited capacity, locomotives that burn coal, and trucks that break down or get lost.
- Divisions you design yourself, with every rifle counted from the factory.
- Workers, public support, laws, foreign trade and dilemmas.
- A report for every raid, breakdown and battle: where it happened, what it broke and what it cost.
- A map of Spain in 4 km hexagons, with relief, rivers and the railway network.

The starting point will be that of the real war: every historical figure carries its source. What is checked and what is still missing: [docs/HISTORY.md](docs/HISTORY.md).

### Building
You need CMake 3.24, Ninja, Python 3 and a C++20 compiler. Use the commands above on Linux; the Windows version is cross-compiled with MinGW.

- `src/engine`: the engine of the war on the map of Spain. How it works and how to extend it: [docs/ENGINE.md](docs/ENGINE.md).
- `src/sim`: the rules of the Madrid front, the map and the texts.
- `src/app`: the window, built on SDL3, RmlUi and OpenGL 3.3.

### Licence
© 2026-2027 Iker Abad. All rights reserved: the code is public to be read, not to be reused or to redistribute the game. Details and third-party licences in [LICENSE](LICENSE).
