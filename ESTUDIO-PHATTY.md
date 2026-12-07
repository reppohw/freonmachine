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
