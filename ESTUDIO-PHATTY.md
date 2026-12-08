# Clonar el Slim Phatty de Jorge, parámetro a parámetro

Objetivo: que el Phatty de la Freon suene como el de Jorge con **cualquier** preset, no solo con dos. Hasta ahora se ha comparado con dos grabaciones (GRINDMYBASS y DEEP AND DARK). Con eso no se sabe qué parte del sonido sale de cada mando, y por eso el Grind My Bass sigue sin parecerse.

La idea es medir cada mando por separado, con todo lo demás quieto, y ajustar el motor mando a mando. Al final se comprueba con presets enteros y con el oído de Jorge.

## Lo que hace falta (una vez)

- **Audio:** la salida del Phatty a la entrada 2 de la Scarlett, como en las grabaciones del 6-12.
- **MIDI:** el Phatty conectado a la Pi por USB, para que la Freon le mande las notas y los mandos (CC). El Phatty recibe todos sus mandos por CC.
- **En el Phatty:** recibir CC activado y el canal MIDI anotado.
- **Un rato con la Pi libre**, sin tocar un live. Las pruebas suenan y graban. Las tomas van a `~/archivo-freon/tomas-prueba` y se borran al terminar.

Nada de esto escribe ajustes guardados en el Phatty: solo se le mandan notas y mandos, que olvida al cambiar de preset o al apagarlo.

## El método

Para cada mando:
1. Se parte de un sonido neutro: una sierra, el filtro abierto, sin envolvente de filtro, Overload a 0 y Release corto.
2. Se recorre el mando en 9-17 posiciones. En cada una suenan 3 notas (grave, media y aguda) de 1-2 s.
3. Todo va automático, desde un archivo de pruebas que toca la Freon y graba la entrada 2. Son 1-3 min por mando.
4. Se mide la grabación. Después la Freon toca lo mismo con su Phatty y se comparan las dos.

## Qué se mide de cada mando

| Bloque | Mandos | Qué se mide |
|---|---|---|
| Osciladores | Forma de onda 1 y 2, octava, Frequency del osc 2, sync, niveles | Armónicos de cada forma a lo largo de todo el recorrido; afinación en centésimas; cómo se mezclan los dos |
| Filtro | Cutoff, Resonance, KB Amount, polos (6-24 dB) | Corte en Hz según el mando (curva real); cuánto sube el pico y cuánto grave se pierde con la resonancia; caída por octava con cada número de polos |
| **Overload** | Overload, con el filtro abierto y cerrado, y con 1 y 2 osciladores | Armónicos pares e impares y nivel según el mando; si cambia con el volumen de los osciladores (el bucle de realimentación); qué pasa en el ataque de la nota |
| Envolventes | Attack, Decay, Sustain y Release de las dos; EG Amount | Tiempos en ms según el mando; forma de la curva; cuánto mueve el filtro la envolvente |
| Modulación | LFO Rate, Mod Amount, fuentes y destinos | Velocidad en Hz; profundidad en semitonos u octavas |
| Resto | Glide, Velocity, Volume | Tiempo del glide; respuesta a la velocidad; si la salida satura al subir el volumen |

## Cómo se ajusta y se comprueba

1. **Mando a mando:** para cada uno se apunta la curva real (mando → Hz, ms o dB) y se cambia en el motor hasta que coincidan. Se mide el error y se comparan los espectros y las envolventes.
2. **Presets enteros:** GRINDMYBASS, DEEP AND DARK y 3-4 más de Jorge. Se graban los dos (el Phatty y la Freon) con las mismas notas.
3. **El oído de Jorge decide:** archivos A/B (1 su Phatty, 2 la Freon) en `comparacion-phatty/`. Hasta que Jorge diga sí, la Freon no cambia su sonido.

## Orden propuesto

1. **Overload**, porque es lo que más se nota en el Grind My Bass.
2. **Filtro:** corte, resonancia y polos.
3. Envolventes.
4. Osciladores.
5. Lo demás.

Los tres primeros pueden ir en una sesión de una hora.

## Resultados (8-12-2026, rama `phatty-clon`, pendiente del oído de Jorge)

Medido con su Slim Phatty por USB (canal 9) y su salida en la entrada 2. Lo que ya calca la Freon:

| Mando | Real | En la Freon |
|---|---|---|
| Cutoff | 30 Hz (mando 20), 408 Hz (64), 14,4 kHz (127); curva medida con la autooscilación | Presets convertidos con esa curva (adiós al «×4») |
| Filtro | No satura con el nivel normal; caída con 1-4 polos | Igual a 1-2 dB hasta 1 kHz |
| Resonance | Se come el grave: −3,4 dB (16) … −15,8 dB (127); autooscila 3 dB por debajo de la sierra | Igual (antes perdía solo −2,5 dB) |
| KB Amount | Gira alrededor de la nota 50; 0,98 oct/oct a tope, 0,45 a la mitad | Menos de un semitono de error |
| EG Amount | Hueco de ±4 pasos en el centro, luego 0,11 octavas por paso (±6,5 oct a tope) | ±5 % (antes ±5 oct lineal) |
| Decay (amp y filtro), Release del filtro | Tiempos medidos de 0 a 127 (Decay a tope: unos 13 s a −40 dB) | ±10 %; los tiempos llegan ahora a 20 s |
| Overload | Después del filtro, curva fija según la señal: hasta +8 dB, la sierra se hace casi cuadrada | ±1 dB y ±1-2 dB por armónico |
| Formas de onda | Triángulo redondeado → sierra → pulso que crece → cuadrada (+3,6 dB) → pulso estrecho (9 %) | Tablas medidas; error medio de 4,7 a 1,8 dB |
| Volume | Curva medida | Sin cambios |

| Attack (amp y filtro), Release del amp | Medidos de 0 a 127 (Attack a tope: 5,5 s del amp, 7,4 s del filtro) | ±10-20 %; los Attack llegan ahora a 20 s |

**Ojo, fallo del Slim Phatty:** si le llega el Release de la envolvente del filtro a 0 (CC 26 = 0), deja de cerrar el amplificador al soltar las notas (suena como un dron) hasta que se apaga. Ni el cambio de preset lo arregla. Las medidas usan 1.

**Presets enteros (8 tocados en su aparato):** convertidos del SysEx salían de 0,4 a 2,8 octavas más cerrados que los suyos; el corte de cada uno se ajustó a su Phatty. Error por bandas (entre su Phatty y la Freon, con el mismo nivel): SLIM NOT SLIM 1,5 dB (antes 4,6), RIPSAW 1,1 (1,9), UNRULY 1,7 (10,2), LITTLE LEAD 4,6 (4,3), GRINDMYBASS 1,3 (2,8), DEEP AND DARK 7,4 (10,7), ANALOG DRUM 3,6 (5,7), ELECTRO SITAR 2,9 (4,4). Archivos A/B en `comparacion-phatty/8 presets (8-12)/`.

**Presets 00-07 como en el Phatty de Jorge (8-12-2026):** la Freon trae ahora los mismos 8 que su aparato, en su orden y con su número: 00 SLIM NOT SLIM, 01 RIPSAW BASS, 02 UNRULY LEAD, 03 LITTLE LEAD, 04 GRINDMYBASS, 05 DEEP AND DARK, 06 ANALOG DRUM y 07 MINOR SLIDER (sustituye a ELECTRO SITAR). MINOR SLIDER se sacó del SysEx de fábrica (preset 8) y su corte se ajustó a su grabación: error 1,4 dB (sin ajustar, 16,4).

Descubierto: **Velocity (CC 110) no cambia el volumen**. Mueve la envolvente del filtro: en el centro (61) no hace nada; por encima, más velocidad abre más el filtro; por debajo, lo cierra. En la Freon, Velocity sigue bajando el volumen con poca velocidad: cambiarlo es decisión de Jorge.
