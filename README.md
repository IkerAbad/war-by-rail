# War by Rail: Spain 1936

*[English below](#english)*

Juego de estrategia y logística por turnos sobre la Guerra Civil española. Las batallas se ganan o se pierden por lo que llegó antes al frente: fábricas, trenes, depósitos, camiones y las divisiones que dependen de ellos.

**En desarrollo.** Hoy se juega el frente de Madrid, de noviembre de 1936 en adelante, con cualquiera de los dos bandos y en español o inglés. El mapa de toda España se puede recorrer, pero aún no tiene reglas.

![Suministro en el frente de Madrid](docs/supply.jpg)

## Qué hay
- Una cadena de producción completa: minas, acero, química, munición, armas y víveres.
- Vías con capacidad, locomotoras que gastan carbón y camiones que se averían o se pierden.
- Divisiones que diseñas tú, con cada fusil contado desde la fábrica.
- Trabajadores, apoyo de la población, leyes, comercio exterior y dilemas.
- Partes de cada bombardeo, avería y combate: dónde fue, qué rompió y cuánto costó.
- Un mapa de España con hexágonos de 4 km, relieve, ríos y la red ferroviaria.

![Mapa de España](docs/spain.jpg)

Las vías, las poblaciones y el frente del mapa grande están por contrastar con fuentes de la época.

## Compilar
Hace falta CMake 3.24, Ninja, Python 3 y un compilador de C++20. En Linux:
```
tools/fetch.sh && tools/deps.sh linux
cmake -S . -B build -G Ninja && cmake --build build
ctest --test-dir build
```
Para Windows se compila desde Linux con MinGW: `tools/deps.sh win` y `-DCMAKE_TOOLCHAIN_FILE=cmake/mingw.cmake`.

`src/sim` contiene las reglas, deterministas y sin gráficos. `src/app` es la ventana, con SDL3, RmlUi y OpenGL 3.3.

## Licencia
© 2026-2027 Iker Abad. Todos los derechos reservados: el código se publica para leerlo, no para reutilizarlo ni distribuir el juego. Detalles y licencias de terceros en [LICENSE](LICENSE).

---

## English

A turn-based strategy and logistics game about the Spanish Civil War. Battles are won or lost by what reached the front beforehand: factories, trains, depots, trucks and the divisions that depend on them.

**In development.** The Madrid front is playable from November 1936, on either side, in English or Spanish. The map of the whole of Spain can be explored but has no rules yet.

### What is in it
- A full production chain: mines, steel, chemicals, ammunition, weapons and food.
- Railways with limited capacity, locomotives that burn coal, and trucks that break down or get lost.
- Divisions you design yourself, with every rifle counted from the factory.
- Workers, public support, laws, foreign trade and dilemmas.
- A report for every raid, breakdown and battle: where it happened, what it broke and what it cost.
- A map of Spain in 4 km hexagons, with relief, rivers and the railway network.

Railways, populations and the front on the large map still have to be checked against period sources.

### Building
You need CMake 3.24, Ninja, Python 3 and a C++20 compiler. Use the commands above on Linux; the Windows version is cross-compiled with MinGW.

`src/sim` holds the rules, deterministic and free of graphics. `src/app` is the window, built on SDL3, RmlUi and OpenGL 3.3.

### Licence
© 2026-2027 Iker Abad. All rights reserved: the code is public to be read, not to be reused or to redistribute the game. Details and third-party licences in [LICENSE](LICENSE).
