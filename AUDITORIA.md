# Auditoría general · 7-12-2026

Revisión de todo: motor, Pi, web (sobre todo en el móvil), visuales, efectos del máster y el Phatty.
La anterior (10-11-2026, estabilidad, sonido y Pi 3) está en `AUDITORIA-2026-11-10.md`; casi todo lo suyo ya está hecho.

Leyenda: **[hecho]** ya arreglado en esta versión · **[propuesta]** espera a que Jorge diga sí · **[Jorge]** lo tiene que hacer Jorge (necesita su contraseña o su oído).

## 1. Lo más importante (afecta al directo)

1. **La Pi se «duerme» en la wifi.** [Jorge] La wifi de la Pi tiene el ahorro de energía encendido (`Power save: on`). Con él, la Pi deja de contestar a la web del móvil y al ssh aunque siga sonando. Esta tarde pasó: se reinició bien a las 14:14, el Kaks tocó, pero dejó de verse en la red. Para quitarlo, una vez, en el terminal de la Pi (pide tu contraseña):
   `printf '[connection]\nwifi.powersave = 2\n' | sudo tee /etc/NetworkManager/conf.d/freon-wifi-sin-ahorro.conf && sudo /sbin/iw dev wlan0 set power_save off`
   Ya va también en `deploy/ajustes-pi.sh`, para futuras instalaciones.
2. **Los «cortes» del Kaks.** [hecho] Eran el filtro y el release de los sintes (el bajo desaparecía y las notas se cortaban), no el audio. El registro no tiene ni un aviso de audio en todo el día.
3. **Si la Freon se reinicia con el Oxi sonando, el break se queda esperando el Play.** [hecho, 7-12: reloj + notas de las pistas sin Stop = en marcha] Pasaba también con el Kaks (ya arreglado: ahora arranca si llegan reloj y notas). Los breaks siguen esperando un Play del Oxi, así que tras un cuelgue en directo no vuelven hasta que hagas Stop y Play. Propuesta: el mismo criterio que el Kaks (reloj + notas = en marcha). Ojo: tú usas mucho el Stop como recurso, así que solo contaría si llegan notas del Oxi.
4. **Lo que hace el Kaks no queda en `live.freon`** (sí en el audio grabado). [propuesta] Si quieres poder corregir o volver a renderizar un live tocado con Kaks, habría que guardarlo.

## 2. Motor: fallos y eficiencia

- Compilación con avisos extra (`-Wextra -Wshadow -Wconversion`): limpio. Solo hay sombras de nombres inofensivas.
- Estrés de 20 s con ThreadSanitizer (carreras entre núcleos) y con AddressSanitizer (memoria): **0 errores**, 0 muestras rotas.
- Render con 1 y con 4 núcleos: idéntico.
- Hilo de audio: sin reservas de memoria, sin bloqueos y sin E/S (revisado línea a línea en `Audio`). El único mutex es para quien escribe en la cola de MIDI, nunca para el audio.
- El Kaks trabaja con textos cada 10 ms en el hilo de control: gasto despreciable en la Pi 5, y no toca el audio.
- [propuesta] `ui/` lleva tres neveras antiguas (`nevera-v37.html`, `nevera-v41.html`, `nevera-chimera.html`, 2,5 MB). Nada las usa; se pueden sacar del repositorio (siguen en el historial de GitHub).

## 3. Web y móvil

Hecho en esta versión:
- **[hecho]** En el móvil, la cabecera fija ocupaba 218 px, casi un tercio de la pantalla. Ahora ocupa unos 115: las pestañas van en una sola fila que se desliza de lado, con un difuminado que indica que sigue a la derecha (Kaks, Rec…).
- **[hecho]** Los avisos de arriba (Oxi sin conectar, CPU alta…) quedaban fuera de la pantalla del móvil, cortados. Ahora salen justo después de «Engine connected».
- **[hecho]** Al cambiar de pestaña, la nueva se abría a media página, a la altura de la anterior. Ahora empieza por arriba.
- **[hecho]** Los botones de cortes del break medían 18 × 26 px, imposibles con el dedo. En el móvil van en dos filas de 8, de 34 px de alto.
- **[hecho]** Las barritas (por ejemplo, la del Kaks) son más altas en pantallas táctiles.
- **[hecho]** Junto al botón Kaks se ve qué va a hacer en cada frase.

Propuestas:
- [propuesta] En el móvil hay 143 textos de 10 px: casi ilegibles en escenario. Subirlos a 11-12 px solo en el móvil.
- [propuesta] Una pestaña o pantalla «Escenario» para el móvil: Kaks y su barrita, Rec, mutes de las pistas, los 8 efectos del máster con su cantidad, y el aviso de lo que esté mal. Todo con botones grandes. Existió la pestaña Perform y se quitó para simplificar; esta sería solo para el móvil.
- [propuesta] El botón del Kaks en una controladora (pendiente: botones 4-8 de arriba de la XL 3).

## 4. Visuales (la nevera)

- La nevera v50 abre sin errores. En reposo va a 60 imágenes por segundo, con la peor de 35 ms y sin bloqueos largos. Memoria estable (9-12 MB).
- No pude medirla con el show a tope: sin una Freon sonando, las escenas no reciben audio, y el panel del navegador estaba oculto (frena la animación). **Pendiente:** medirla en la Pi con el proyector y un live sonando, escena por escena (el modo demo las recorre todas) y con el registro de la página.
- `nevera.html` pesa 1,16 MB, de los que 820 KB son imágenes metidas dentro. Carga bien en local; no hace falta tocarlo.
- [propuesta] Si se corta la conexión con la Freon, la nevera reintenta varias veces por segundo sin parar (cientos de avisos en la consola). Espaciarlo (1, 2, 4… hasta 5 s) aligera el navegador de la Pi si la Freon tarda en volver.

## 5. Efectos del máster: qué hacen otros y qué podríamos adaptar

Lo que ya tiene la Freon: filtro DJ, repeat (con pitch y ternarios), comb, space (4 reverbs), delay throw (con freeze), tape stop, riser, lo-fi, gater, sweep (phaser/flanger), chorus y spatializer. Es casi toda la lista de la Octatrack (filtro, EQ, phaser, flanger, chorus, spatializer, comb, compresor, lo-fi, echo freeze delay, plate, spring y dark reverb).

Lo que falta y encaja con la filosofía «un mando, a tempo, se suelta limpio en el 1»:

1. **[hecho y quitado, 7-12: Jorge no lo quiere]** **Aislador / kill EQ de DJ** (Octatrack «DJ-style Kill EQ», mezcladores Pioneer, Mixxx). Es el gesto de DJ más típico: quitar el bajo durante 8 compases y devolverlo de golpe en el 1. Un solo mando: hacia la izquierda se van los graves, hacia la derecha los agudos. Gasta poquísimo (filtros Linkwitz-Riley, como el «isolator» de Mixxx). Al Kaks le vendría perfecto para los drops. **Mi primera recomendación.**
2. **Reverse en el repeat** (el «Backspin» o «Reverse» de Pioneer y Serato). El trozo capturado suena al revés. Es un interruptor más en el repeat que ya existe: casi no gasta.
3. **Pump** (el bombeo sidechain del house y el techno, a negras). Ahora el gater suave se le acerca; un «pump» de verdad baja de golpe y sube con curva, al ritmo del bombo. Barato.
4. Descartados por ahora: pitch shifter (gasta mucho y suena raro), compresor de máster (ya está la suma y el limitador).

Fuentes de código abierto:
- [Mixxx](https://github.com/mixxxdj/mixxx/wiki/Developer-Guide-Effects): software de DJ en C++, efectos en `src/effects`. Licencia GPL, compatible con la nuestra (el KR-106 ya es GPL v3).
- [Soundpipe](https://github.com/paulbatchelor/soundpipe): librería en C, MIT, con beat repeat y muchos módulos.
- [Lista OpenAudio](https://github.com/webprofusion/OpenAudio): catálogo de plugins libres (Key Repeat, NotNotchFilter…).
- [Lista de efectos de la Octatrack](https://www.manualsdir.com/manuals/657165/elektron-octatrack.html?page=86).

## 6. El Phatty: por qué el Deep Dive sale y el Grind My Bass no

El Grind My Bass vive del **Overload**, y nuestro Overload está simplificado. Hoy es «saturar la entrada del filtro» (un `softClip` de la mezcla). Según el manual y el análisis del circuito real (blog atosynth, [2024](https://atosynth.blogspot.com/2024/01/moog-overload-circuit.html) y [2025](https://atosynth.blogspot.com/2025/08/little-phatty-overdrive.html)), el Overload real son tres cosas movidas por el mismo mando:

1. **Realimentación positiva:** la salida de la distorsión vuelve a entrar en el mezclador de osciladores, que alimenta otra vez la distorsión. Un bucle.
2. **Distorsión suave con dos diodos**, asimétrica según el manual (cada mitad de la onda se recorta distinto). La ganancia va de ×1 a ×3.
3. **Ganancia tras el filtro**, de ×1,6 a ×2,3.

Lo más revelador: con la realimentación puesta, la etapa **se dispara con señales pequeñas** (por debajo de ~0,6 V se va a los topes), mientras que las grandes pasan bien. Eso explica lo que oíste: «el Phatty es más rugoso, sobre todo al principio de la nota». Es un comportamiento del bucle que nuestra saturación simple no puede dar, por mucho que movamos sus parámetros. Al Deep Dive no le afecta porque apenas usa Overload.

[en prueba, 7-12] Modelar el bucle. Hecho en una copia de prueba y medido contra tu grabación (energía entre armónicos al principio de la nota y en el sostenido, y agudos):
- El bucle con «memoria» fuerte (histéresis, como el circuito real) es el que más se acerca (error 3,3 frente a 4,4 de ahora), pero **se bloquea**: con el Overload alto, o con pulso estrecho y los dos osciladores, el bajo se queda casi mudo (−40 a −50 dB). No puede ir al directo así.
- La versión segura (la memoria se ajusta a lo que oscila la onda por cada lado, y recorte distinto en cada mitad) no se bloquea en ninguno de 240 casos extremos (como mucho 3 dB por debajo de la actual), pero se acerca poco (4,2 frente a 4,4).
- Escucha: `comparacion-phatty/GRINDMYBASS overload - 1 tuyo, 2 Freon ahora, 3 Freon con bucle.wav`. Con Overload a 0 (Deep Dive) no cambia nada: da exactamente lo mismo.
- El Phatty de la Freon sigue igual hasta que Jorge decida de oído.

Idea original: modelar el bucle: realimentación de la distorsión al mezclador, con la cantidad ligada al Overload, y el recorte asimétrico. Probarlo contra tu grabación del Grind My Bass con el mismo método de comparación de armónicos, solo en el Phatty y con el Deep Dive como control, para no estropear lo que ya está bien. Es un experimento de varias pruebas de escucha contigo.
