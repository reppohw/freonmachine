# Freon Machine · mejoras pendientes

## Batería con dos toms y Metal (9-12-2026)
- [x] Los 8 sonidos de cada kit: bombo, caja, clap, **tom alto**, **tom bajo**, HH cerrado, HH abierto y **Metal** (el rim y el perc salen). Se quedan las notas de antes (tom alto 37, tom bajo 45, Metal 56) porque los patrones del Oxi de Jorge ya iban así, y los mismos CC por columna.
- [x] Metal, un sonido metálico por kit (Decay corto = perc, largo = ride o crash): ride en la 909 (o tu ride.wav), platillo en la 808 con las seis cuadradas de sus hats (el cencerro sale), metal FM en el kit FM, ruido de 7 bits en el Game Boy, campana FM inarmónica en el Experimental y el MULTI en la DRM (tom alto = DRUM 2, tom bajo = DRUM 1).
- [x] Niveles igualados midiendo (`--niveles`): tom alto como el bajo de cada kit y Metal como el perc de antes. Estado v18: el tom alto y el Metal empiezan de fábrica (las notas, el canal de mezcla y el paneo se quedan). Los sonidos de serie del sampler (Odd perc, Bleep GB) suenan como antes.
- [x] Jorge probó el Metal (9-12, noche): en la 808 prefiere su cencerro («en la 808, en el resto estaba bien lo que había»). La 808 vuelve a tener el cencerro del circuito en el carril 7, idéntico al de antes (mismo nivel y pico medidos) y en pantalla se llama Cowbell; los demás kits siguen con su Metal. Mismas notas y CC; en el Oxi la columna se sigue llamando Metal (un mismo instrumento sirve para la 808 y la 909). Sin cambio de versión del estado.
- [ ] Que Jorge escuche el Metal de los demás kits (sobre todo la campana del Experimental).

## Kaks automático (7-12-2026): para tocar Jorge solo
- [x] Fase 1: botón **Kaks** arriba en la web (y cuánto toca, con la barrita). Con el reloj en marcha y a tempo: un efecto del máster al cerrar algunas frases de 8 compases (repeat, gater, throw o filtro; cada 16 compases riser), filtro y reso de T1-T3 en movimiento lento alrededor de tu ajuste, release por frases (Moog, Phatty, Juno) y octavas rítmicas en el Moog. No cambia el estado: al apagarlo o parar el reloj todo vuelve como lo dejaste. Si tocas un mando que mueve él, lo suelta 10 s; un efecto del máster que ya estés usando no lo toca. Probado en el Mac (con ASan); falta oírlo.
- [x] Ajustes de Jorge (7-12): los subidones (riser y filtro) duran 2 o 4 compases; octavas del Moog también a negras durante 4 compases; fuera el tape stop y el filtro del máster ya no cierra del todo (cortaban el audio); el efecto se suelta ~60 ms antes del 1 para caer limpio.
- [x] Los «cortes» (7-12, sin avisos de audio en el registro): eran el filtro y el release de los sintes, que se movían en proporción del recorrido entero; a fondo, el corte del Phatty (el bajo) quedaba en una quinta parte y el release en una sexta. Ahora en unidades musicales: abre hasta ~1,2 octavas, cierra como mucho ~0,4 y el release se acorta como mucho a 0,7. Octavas también en el Phatty (Jorge no tiene el Moog en sus pistas). Lo que hace el Kaks queda en el registro con la hora (`journalctl -u freon-machine | grep Kaks`).
- [ ] Botón en una controladora (por decidir; libres: botones 4-8 de arriba de la XL 3).
- [x] Fase 2 (7-12, «mucha más variabilidad»): arcos de 32 compases con intensidad que sube y baja. Máster: repeat (1/16 o redoble que se acelera, a veces trepando), gater suave (nunca corte seco, sospechoso de cortar el audio), throw, paso bajo o paso alto de 2-4 compases, riser hasta ~0,65 (a tope casi lo quitaba todo), space; remates encima de los subidones, detalles a mitad de frase y frases sin nada. Si tocas efectos del máster, deja los suyos 20 s. T1-T3: filtro quieto, en onda lenta, LFO a tempo o subida (nunca por debajo de la mitad de tu ajuste); release fijo, alterno por compases o de corto a largo. Moog y Phatty (los dos osciladores a la vez; Jorge no tiene el Moog en sus pistas, por eso no se oían): octavas a semicorcheas, corcheas o negras, arriba o abajo. 303: subida continua de Tune en la última frase de algunos arcos y en el final del show. Voces: pads del sampler en One shot cuando no suenan batería (ni golpes en 2 compases o canales 0-2 muteados) ni break, como mucho una cada 3-9 compases. Break, si suena: cortes cambiados por una semicorchea (sin descolocarlo) y Repeat, Reverse, Half, Random o Gate al final de algunos compases; si tocas sus botones, lo deja 20 s. La web dice qué va a hacer en cada frase al lado del botón. Probado en el Mac (ASan, render idéntico 1/4 núcleos); falta oírlo.
- [x] Ajustes de Jorge (7-12, noche): **fuera el aislador** (Isolator). **Octavas en escalera**: sube de octava en octava (por compás, por tiempo o cada 2 compases) hasta 2-3 por encima, lo que dé el Phatty o el Moog, y vuelve de golpe en el 1 o bajando. **Microcortes al final de frase:** el Delay del máster quita el seco al subir y el Kaks lo ponía a tope (y al 80 % a mitad de frase): la música desaparecía hasta el primer eco. Ahora lo pone a 0,5 (el seco baja ~2,5 dB). **El botón Kaks se apagaba solo:** si el Oxi ya sonaba al arrancar la Freon o al enchufarlo, la Freon no veía su Play; el Kaks iba en modo de emergencia y se apagaba al pasar 3 s sin notas. Ahora el audio da el Oxi por en marcha si llegan reloj y notas de sus pistas y no ha habido Stop (también vale para los breaks).
- [x] Más ajustes de Jorge (7-12, más tarde): octavas **menos a menudo** (y al menos 2 frases sin), en **ráfagas rítmicas** de 2 o 4 compases al final de la frase (saltos a semicorcheas y corcheas; la altura sube compás a compás o se queda en 1-2 octavas). **Más voces**: sin batería ni break, una cada 1-4 compases; ahora también con batería, una cada 3-8. El botón Kaks se veía apagado al cambiar de pestaña (lo apagaba la web, el Kaks seguía): arreglado.
- [x] Jorge (8-12): **fuera las octavas** de Kaks (Moog y Phatty).
- [x] Jorge (9-12): los **combos del máster se quedan fijos**: cargar una memoria o el Home ya no los cambia (antes, el Home del 6-12 le devolvió unos combos viejos; los suyos salieron del estado guardado en la toma del 8-12).
- [x] Jorge (9-12): **la voz no pasa por los efectos del máster**: entra después de ellos, antes del compresor, el volumen y el limitador. Sus envíos (reverb, delay) vuelven por el máster como siempre.
- [x] Jorge (9-12): **clicks de la puerta de la voz** al hablar alto: ahora se abre en el umbral y no se cierra hasta 6 dB por debajo, espera 80 ms y abre en ~5 ms sin esquinas.
- [ ] Ganancia de la Scarlett en la Freon (9-12, aparcado por Jorge): en Linux el controlador no se entera de los knobs de ganancia (lee la posición solo al conectar; los botones como 48V sí avisan). Se probó y se quitó: con el valor viejo, cargar una memoria habría movido la ganancia sin querer. Alternativa si vuelve: mover la ganancia desde la Freon.
- [x] Jorge (9-12): **clap y toms, +2,5 dB de fábrica** en todos los kits (los tenía con Level al máximo y drive en los toms para que se oyeran). Su Level guardado baja al 75 % (estado v19) y suenan igual; ahora les queda recorrido. El drive que puso se queda.
- [x] Jorge (10-12): **batería: el Level va después del drive** (el drive es color y el Level, volumen; antes el drive ponía tope a la salida y el Level dejaba de subir). Toms y cowbell/metal, +2,5 dB de fábrica; «Drums rest» −4 dB por dentro (su trim, de −4 a 0). Estado v20 convierte Level y Drive: el Home suena igual (toms y cowbell pasan del 100 % al 75 %). El clap de 808/909 recibe siempre su nivel de fábrica y el Level actúa fuera.
- [x] Jorge (10-12): **el Volume de cada motor vuelve al 75 %** en todos los presets y pistas; lo que el preset tenía de más o de menos va por dentro (dB): `pre.*.N.pg` en cada preset y `tN.pg.<motor>` en cada pista (se guarda con el estado y las memorias; al cargar un preset se copia el suyo). Así el Volume siempre tiene recorrido. El Game Boy no cambia (su nivel es un entero). Estado v21: suena igual.
- [x] Jorge (10-12): **presets igualados a oído** contra su Home (Juno, DX7, 303, Game Boy y Phatty): sus dB están en `kPreEar` (freon-machine.cpp) y se suman al volumen interno de cada preset (`pre.*.N.pg`). Lo que tenía el knob «Preset level» se pasó a los presets (estado v22); el knob se queda (Jorge, 10-12) para seguir ajustando, desde 0. Batería: desde el estado v23 cada kit guarda sus ajustes (`dk.<kit>.lN.*`); Jorge los repasa kit a kit.
- [x] Jorge (10-12): **preset favorito por pista y motor** (botón Fav, `tN.fav.<motor>`): al cambiar de motor en la pista suena ese preset. Al cargar una memoria no salta (la memoria manda).
- [ ] Ajustarlo de oído en un ensayo (cada cuánto, cuánto mueve). Lo que hace Kaks automático no queda en el `live.freon` (sí en el audio grabado).

## Web: el elegido, siempre con el punto rojo (7-12-2026)
- [x] Presets: el elegido enciende su punto rojo (antes, recuadro blanco; el rojo marcaba los User). Efectos del máster: el que ves, punto rojo; los que suenan, ámbar. Pads del sampler: el elegido, punto rojo. MIDI Learn: punto rojo como los demás.

## Phatty: Overload (7-12-2026)
- [x] No se oía al moverlo (Jorge): saturaba ×1..×10 antes del filtro con el nivel compensado y a partir del 25 % ya no cambiaba. Ahora como el circuito: ×1..×3 antes del filtro, recorte algo distinto en cada mitad y saturación después del filtro. Cambia en todo el recorrido; el GRINDMYBASS suena 0,6 dB más y con Overload a 0 (DEEP AND DARK) es idéntico. Falta oírlo.
- [ ] Clonar el Phatty de Jorge mando a mando: plan en `ESTUDIO-PHATTY.md` (pendiente de que Jorge lo conecte).

## Batería 808 y velocidad (7-12-2026)
- [x] La 808 vuelve a responder a la velocidad (Jorge, 7-12-2026). Un golpe de 75 suena exactamente como antes (comprobado: niveles idénticos); 127 suena +5,3 dB, 40 suena −4,5 dB, 1 suena −8,7 dB, y además con más o menos golpe (el acento de Plaits). Los hi-hats también.
- [x] Icono de la web en el móvil (al añadirla a la pantalla de inicio): el logo de Fuga de Freón en rojo sobre negro (`ui/icon-*.png`, `ui/manifest.json`).

## Ensayo en red (3-12-2026): Jorge (mezcla y secuencia) y Kaks (sintes, pads, efectos del máster y breaks)
- [x] Fase 1: enlace entre dos Freon (`src/sala.h`): estado al unirse, cambios, notas y reloj de la anfitriona. Probado en el Mac con dos Freon.
- [x] Probar Mac ↔ Pi con sonido (3-12-2026: funciona en los dos sentidos).
- [ ] Fase 2: reloj compartido y notas a tiempo (compensar el retardo de internet).
- [ ] Fase 3: entre casas con Tailscale. Hecho el paquete para Kaks (`deploy/paquete-mac.sh` → DMG, macOS 10.15+). Falta: Tailscale en la Pi (Jorge, con sudo), compartirla con Kaks (su Mac necesita macOS 12+ para Tailscale) y la prueba real.
- [ ] Fase 4: roles (quién controla qué).
- [ ] La voz de Jorge por la red (es audio: necesita su propio canal).

## Pantalla más simple (5-12-2026, pedido de Jorge)
- [x] Ocultos y apagados (para borrarlos más adelante si no se echan de menos): distorsión, limitador y sidechain por canal; envíos C y D. El motor los deja fijos en «apagado» con `rangeOf` (vale para memorias, snapshots, MIDI y la sala).
- [x] Variation: un solo mando para toda la batería, con «Kick too».
- [x] Sin resets por sonido en la batería (queda Reset kit).
- [x] Canales que se pueden ocultar en el mezclador («☰ Channels»; `ui.mixHide`, no viaja en la sala).
- [x] Textos de ayuda plegados en «ⓘ More info».
- [x] Home → «↺ Start point», a la derecha junto a MIDI Learn y Rec (la memoria se sigue llamando «Home»).
- [x] Settings por grupos: Audio and system · Session · MIDI and controllers · Visuals · Tools. En System, lo técnico (buffer, bloques, frecuencia, núcleos, salidas, red) va en «Advanced».
- [ ] Más adelante: borrar de verdad lo oculto (código del motor incluido) si Jorge no lo echa de menos.

## Baterías más IDM (5-12-2026)
- [x] **Variation** por sonido (fila extra, todos los kits): cada golpe varía al azar afinación, caída, timbre, filtro y nivel.
- [ ] Que Jorge lo pruebe con el Oxi (ratchets, probabilidad, pistas de distinta longitud) y diga si quiere más o menos recorrido.
- [ ] Ideas si hace falta más: **Roll** (redobles que suben o bajan de tono, el «drill») y glitch solo para la batería (repeat, bitcrush, reverse).

## MIDI Learn (3-12-2026)
- [x] Botón MIDI Learn: tocar un knob o botón de la pantalla y mover un control lo asigna (encima del mapa fijo; los knobs de los sintes por posición). Lista en Ajustes con mínimo, máximo y borrar. Archivo `freon-midilearn.json`.
- [x] Probado con una controladora de verdad (Jorge, 3-12-2026).

## Batería 808: notas de Jorge (15-11-2026), hechas el 16-11-2026 (falta que las escuche)
- [x] Sin **Sweep**, sin **filtro** (Filter/Reso) y sin **Velocity**: cada golpe suena igual (como uno de 110, el nivel medido).
- [x] **Clap:** Pitch mueve su tono; Snap = fuerza de las manos frente a la sala (y de 2 a 5 palmadas). Decay: la cola es la sala en banda estrecha (antes era siseo y sonaba a hi-hat, 16-11), de 8 ms a 0,3 s.
- [x] **Hi-hats:** Pitch mueve también el filtro (ahora cambia el tono); Decay hasta unos 0,5 s cerrado y 3 s abierto (a la mitad, como antes).
- [x] **Un solo hi-hat:** cerrado y abierto son el mismo sonido con sus 2 notas; un solo Decay, y el abierto suena como si estuviera un 30 % más arriba (16-11).
- [x] **Snap:** por debajo del 30 % sigue ablandando el golpe (entrada de hasta 8 ms) en bombo, caja, rim y tom.
- [ ] Escucharlo con Jorge.

## Hecho el 5-11-2026 (tras la primera prueba de Jorge)
- [x] Pickup: el knob ya no se suelta al girar rápido; cada controladora lleva su posición. Relativo: si la controladora manda absoluto, se ignora y avisa.
- [x] Mutes de la batería quitados (web y CC 102–109). Orden de knobs igual en todos los kits: Level, Pitch, Decay, timbre, ataque, Sweep, forma, Velocity.
- [x] Hi-hats 808/909 y ride 909 con voz propia, claps rehechos (palmadas + cola). Kit FM con parámetros claros: FM, Ratio, Sweep, FM decay, Noise.
- [x] Tempo del Oxi estable: ventana de hasta 8 tiempos y reacción a cambios en medio tiempo.
- [x] 8 combinaciones de efectos de máster.
- [x] Sub (y sintes): se sueltan las notas con Stop del Oxi y al perder el foco la ventana.
- [x] Filter y Reso contiguos en todos los kits (knobs 7 y 8). Regla fija.
- [x] DX7 bajado 5 dB, medido contra el Juno.
- [x] Tabla PWM del Wavetable: estaba entera rota (NaN) y dejaba mudos sus sonidos.
- [ ] Revisar niveles entre presets: Modal Bell, Marimba y Bowed plate salen muy altos; Juno Bass y Pluck, bajos. Pendiente de que Jorge decida.
- [x] Mezclador de partida limpio: envíos bajados, sin grupos, todo al máster, sin distorsión, EQ ni sidechain.
- [x] Combinaciones editables en vivo; crossfader corto Dry–Wet (CC 95). Las escenas A/B se han quitado (decisión del 5-11-2026: el crossfader va de seco a efecto).
- [x] Tempo del Oxi: medido el reloj real (pulsos de 0,1 a 39 ms) y cambiado el cálculo a una recta sobre hasta 8 tiempos; antes un pulso pegado borraba la medida y parecía que no leía.
- [x] Instrumentos para el Oxi (.oxiindef y CSV) generados desde el código; CC 9 motor o kit, CC 10 preset; el Oxi siempre en absoluto.
- [ ] Comprobar que la OXI App importa los instrumentos y que los nombres caben en su pantalla.
- [x] 303: al arrancar, los parámetros en su valor por defecto (accent, resonancia, env, decay...) no llegaban a Open303 hasta mover el knob. Corregido y en la Pi.
- [ ] 303: tras esa corrección suena más brillante. Escucharlo.
- [x] Pi 3: se frenaba por temperatura (79,5 °C, throttled=0x20000). Los ayudantes esperan en bajo consumo y sueltan los núcleos tras los envíos; reverbs más ligeras.
- [ ] Pi 3: con Juno, 303, Moog y 4 envíos va al 54–68 %. Un solo motor no se puede repartir entre núcleos: si hace falta, limitar voces del Juno.
- [x] Igualados motores y presets de fábrica a −22 dB medidos (`--niveles`); los presets de usuario no se tocan. Los sonidos muy cortos quedan por debajo, porque Volume no pasa de 1.
- [x] Limitador del máster con 1,5 ms de anticipación. Fuzz con antiderivada: 10–14 dB menos de aliasing.
- [x] De la auditoría: guardado cada 10 s como máximo con CC continuos, clave dañada no impide arrancar, limpieza completa tras un NaN, rejilla ancha en ráfagas MIDI, Moog sin cálculos repetidos.
- [x] MC-24: fila de arriba = 7 primeros knobs de la capa y crossfader. Motor y preset pasan de CC 9/10 a CC 3/4 (chocaban con el MC-24); hay que reimportar los instrumentos del Oxi.
- [x] MC-24: cada fila controla un sinte (T2, T3, T4); Freon traduce por el nombre del puerto.
- [x] Web: cargar un preset ya no lanza una nota de prueba.
- [x] CPU en la Pi 3 (Oxi tocando): Juno 18 puntos, Summing 5, sidechain 2, kit FM 2, entradas 2, envíos 1–2. Juno apagado sin voces y 4 voces en la Pi 3; Summing a 0 y entradas 1-2 en mute.
- [x] Un LFO del Oxi manda ~150 CC/s: la web recibe solo el último valor cada 40 ms y el estado se guarda como mucho cada minuto.
- [ ] El contador de cortes no ve los fallos: el audio está abierto sin aviso de xrun.
- [x] Pi 3: buffer mínimo 256. Con 64 y 128 hubo cortes y el USB de la Clarett se bloqueó en el sistema (estado D en `usb_kill_urb`), que ni `kill -9` puede romper.
- [ ] Probar con buffer 256 mucho rato; si se repite el bloqueo, subir el mínimo a 512.
- [x] Batería igualada entre kits (`--niveles`): bombo −13, caja −15, clap −17, rim −20, tom −15, HH cerrado −21, HH abierto −18, perc −20 dB (ventana de 100 ms, ponderación K).
- [x] Prueba del cable USB de la Clarett (7-11-2026, Pi 3, buffer 512): desenchufada unos segundos, el audio se reabrió solo sin colgarse.
- [x] Prueba del cable USB del Oxi: Freon sigue viva, el audio no se para, y al volver regresan MIDI y reloj. El MC-24 ya no recibe MIDI de Freon, que lo atascaba.
- [x] Punto de partida: la mezcla de Jorge (7-11-2026): faders a 0 dB, nivel base de motores y Sub bajado, caja −3,7 dB, resto −7,5 dB, limitador −1,5, Summing a 0. Kit Chip −6 dB. Lo guardado conserva su sonido, salvo Game Boy (no tiene Volume, baja 6 dB) y el kit Chip.
- [x] Volume de partida por pista a oído: T2 DX 60, Wavetable 81, Supersaw 85; T3 Wavetable 80; T4 DX 63. Juno y Modal quedan bajos en mono, a propósito.
- [ ] Modal: Jorge probablemente lo quite; falta su valor en T2.
- [x] Sidechain por golpe: baja y sube en línea recta aunque el bombo siga sonando.
- [x] Sub: modo que sigue la nota grave de una pista, o su canal.
- [x] Mixer: faders y vúmetros a la misma altura, nombre debajo de cada fader.
- [ ] Configurar mejor las combinaciones de efectos de máster (pedido 7-11-2026).
- [ ] Arranque de la Pi más rápido (hoy unos 40 s) y wifi propia con ajustes sin terminal.
- [ ] Sub colgado: Jorge tiene que confirmar qué pasó exactamente y si vuelve a ocurrir.
- [ ] Saber qué controladoras usa Jorge, para elegir el modo de knobs por defecto.

## Probar con Jorge (4-11-2026, tercer paquete)
- [ ] Escuchar las reverbs y delays nuevos, los efectos de máster, Comb, Sweep, combinaciones y Summing. Probado por medidas, no a oído.
- [x] Probado en Pi 3 Model B v1.2 (Raspberry Pi OS Lite 64 bits, 5-11-2026): compila sin avisos en unos 5,5 min, 4 núcleos con tiempo real y arranque automático. Render típico: 45 % con 1 núcleo, 22 % con 4, idéntico bit a bit.
- [ ] Pi 3, peor caso (18 voces de Juno y todo moviéndose): 117 % de media con 4 núcleos, no cabe. Hay que limitar voces en ella; la prueba va bloque tras bloque y el freno de tiempo real del sistema la distorsiona, así que sus picos no valen.
- [x] Linux: Freon abría sus propios puertos MIDI y se multiplicaban sin parar (memoria y CPU). Corregido; el jack de la Pi se abre en estéreo; los cortes de audio quedan en el registro.
- [x] Sonido sucio tipo bitcrusher en la Pi 3: desapareció al corregir lo anterior (Jorge lo confirmó el 5-11-2026). No se aisló si venía de los puertos MIDI o de los 8 canales.
- [ ] Pi 3: seguir tocándola con el Oxi, probar una interfaz USB y ajustar el buffer (hoy 512).
- [ ] Pi 3: 69 °C sin tocar. Vigilar en sesiones largas; poner disipador o reducir la espera activa de los núcleos si sube.
- [ ] Decidir el modo de los faders: el crossfader Dry–Wet por CC 95 usa recogida, como los knobs. Puede que un fader físico pida ir directo.

## Por revisar con Jorge
- [ ] Tabla A–D de los 10 motores (al final de LEEME.md y en cada motor de la web): confirmar o cambiar.
- [ ] Mapa MIDI de controladoras (LEEME.md, «Controladoras»): está pensado para 16 knobs por instrumento y un mezclador en el canal 16; ajustarlo al hardware que se elija.
- [ ] Batería en la controladora: hoy son 64 CC (8 knobs × 8 sonidos). Con una controladora de 16 knobs harían falta páginas (por ejemplo, 2 parámetros por sonido y página); decidir cuando haya hardware.
- [ ] Niveles entre motores: igualados midiendo una nota sostenida. Escuchar si algún motor queda alto o bajo en la práctica.

## Hardware de control
- [x] Decidido (3-12-2026): en principio, BCR32 + LPD8 + Launch Control XL 3 (la de cambio, sin fecha). Ver CONTROLADORAS.md. Lo de abajo queda como historia.
- [ ] Plan de Jorge: 4 controladoras de 16 knobs (batería y las 3 pistas de sinte), 1 para sampler, granular, voz y efectos de máster, y 1 de mezclador con 3–4 knobs por canal más faders.
- [ ] Opciones barajadas: Launch Control (comercial, un LED por knob), Intech Grid (EN16, BU16, PBF4, EF44: modulares, sin soldar, un LED RGB por encoder, programables) o construcción propia (Raspberry Pi Pico + encoders con anillo de LEDs y placa propia encargada montada).
- [ ] Siguiente paso propuesto: probar un solo EN16 de Intech, o un prototipo de 4 encoders con anillo en protoboard, antes de comprar el resto.

## Página 1 de los sintes sin huecos (pedido 4-11-2026; hecho salvo Modal, que solo tiene 12 parámetros)
- [ ] Regla: ningún knob vacío en la página 1. Si un motor no tiene el equivalente de un hueco (filtro, envolvente…), se rellena con otro parámetro suyo, aunque rompa el orden común.
- [ ] Game Boy: hoy tiene 7 huecos (Reso, Env y casi todas las envolventes). Rellenar con duty, wavetable, sweep, arpegio, velocidad del arpegio, pan…
- [ ] West Coast: quitar un parámetro y meter todos los demás en la página 1 (17 → 16). Candidato a quitar: Mod fine (por confirmar).
- [ ] Modal: todo en la página 1 (12 parámetros, incluidos Model y Exciter).
- [ ] DX: capa propia de FM (opción 2, elegida por Jorge). Arriba: Ratio 1–4, Level 2–4 y Feedback. Abajo: Mod A/D/S, Volume y Amp A/D/S/R. Página 2: Detune y Velocity. Algoritmo en los botones.
- [ ] Reparto de las Launch Control 3 de la sección de instrumentos: ver CONTROLADORAS.md (propuesta pendiente de revisar con Jorge).

## Sintes
- [x] Motor **Phatty** (Slim Phatty) con el preset 5 de fábrica, GRINDMYBASS, sacado de su SysEx; nivel igualado al Moog (16-11-2026).
- [x] Jorge grabó DEEP AND DARK y GRINDMYBASS en su Slim Phatty (5-12-2026): el real tiene 12–30 dB más armónicos (250 Hz–4 kHz). Los dos presets piden el mismo arreglo, Cutoff ×4 (+2 octavas): la conversión del SysEx salía baja. Corregidos los 8 presets y su nivel igualado de nuevo.
- [x] Phatty (6-12): click en los ataques de DEEP AND DARK (la envolvente hacía esquina al empezar cada nota): las envolventes pasan por un suavizado de ~1 ms. GRINDMYBASS a 6 dB y con la mitad de corte: encaja con el real.
- [x] Phatty (6-12, tercera toma de Jorge con GRINDMYBASS): la cuadrada iba invertida respecto a la sierra y al mezclarlas se anulaban impares (sonaba hueco); y en el aparato la sierra está hacia 0,38 del mando y la cuadrada hacia 0,69, no en 1/3 y 2/3. Corregido: las tres tomas encajan a ~2,5 dB por banda.
- [ ] Phatty: GRINDMYBASS encaja con un polo menos de lo que dice su SysEx. ¿Se leen los polos desplazados en todos? Para saberlo, grabar un preset con polos 0 (UNRULY LEAD o ANALOG DRUM) en el aparato.
- [x] Phatty clonado del Slim Phatty de Jorge, medido mando a mando (8-12-2026, ver ESTUDIO-PHATTY.md). Presets 00-07 como en su aparato (07 MINOR SLIDER sustituye a ELECTRO SITAR). En la Pi el 8-12. Pendiente de decidir: Velocity (en el real abre/cierra el filtro y no baja el volumen).
- [ ] Phatty: la resonancia y el Overload, compararlos también con su aparato (las tomas de barrido de reso están en grabaciones/2026-12-05 23-43-42 y 23-45-20).
- [x] Presets impares 1–15 del Slim Phatty en el Phatty (16-11). SYNC SEQ, SQUAREZ y COLD LEAD quedan 12–18 dB bajos: su filtro se cierra y el Volume ya está a tope.
- [x] Presets pares del Slim Phatty legibles (16-11): empiezan a mitad de byte y cada grupo de 18 bits va como [byte][byte][2 bits] en vez de [byte][2 bits][byte]. Comprobado con los 150 pares de los tres bancos. Huecos: presets 1–7 y 15 (fuera SYNC SEQ, SQUAREZ y COLD LEAD). DEEP AND DARK queda ~12 dB bajo (filtro muy cerrado, Volume a tope).
- [ ] Comprobar si en el Slim Phatty Mod Amount actúa sin rueda (aquí, con Mod wheel a 0, no hay modulación).

## Ideas de Jorge para más adelante
- [x] Compresor de bus en el máster (7-11-2026). Siguen: graves limpios y EQ de máster.
- [ ] (Aparcado: el 3-12-2026 Jorge no ve que haga falta; lo de sonido lo retomará él.) Sonido final más cercano a un máster (decidido por Jorge el 7-11-2026). Muy importantes: compresor de bus en el máster, graves limpios (corte bajo 40 Hz, mono bajo 120 Hz, corte de graves en envíos) y EQ de máster sutil. Después: reverb que cede con el bombo, limitador con 1–2 dB de reducción y medidor LUFS. Sin saturación de cinta en el máster.
- [x] Summing quitado (7-11-2026).
- [x] Pantalla «System» en Settings: audio, buffer, frecuencia, núcleos, salidas, MIDI, apagar y reiniciar, con vuelta atrás (6-11-2026). Faltan red y latencia de cada interfaz.
- [x] Web: el scroll con dos dedos mueve la página; los knobs solo cambian arrastrando, o con ⌥ + scroll (5-11-2026).
- [x] Mixer: knob Volume del instrumento en Sub y sintes, aparte del fader. Game Boy no tiene Volume.
- [x] Sidechain rehecho: bombeo real, con subida lineal en Release (hasta 1 s). Antes solo bajaba 3,8 dB al 100 %.
- [x] Mixer: Volume junto al Limiter, enlazado con Instruments, y Trim en las tiras de batería.

## Ideas para más adelante (de la auditoría)
- [ ] CC de 14 bits o NRPN para cutoff y niveles (más resolución que 128 pasos).
- [ ] Parámetros con nombre en vez de número dentro del estado guardado (añadir o reordenar parámetros sin perder nada).
- [ ] Probar en la Pi 5 real: consumo, latencia con la interfaz elegida y arranque automático.

## Sonido (en marcha)
- [x] Juno, Moog y 303 con núcleos probados (KR-106 en modo Juno-6, Huovilainen y Open303). Pendiente: que Jorge los compare a ciegas con sus aparatos.
- [x] Batería: 808 y 909 con Plaits, kit FM al estilo Model:Cycles (Color, Shape, Sweep, Contour), Chip y Experimental.
- [x] Fuera West Coast y Organ.
- [x] DX7 de verdad (MSFA): biblioteca con 8 sonidos de serie y bancos .syx de la carpeta dx7/, 16 knobs que retocan el sonido.
- [x] Efectos de máster al estilo Octatrack: varios parámetros por efecto, Comb, Sweep, 8 combinaciones y crossfader Dry–Wet.
- [x] Suma analógica (knob Summing).
- [x] Reverbs (Dattorro y FDN con difusión) y delays estéreo.
- [ ] Modal → Rings / Elements de Mutable (pendiente de que Jorge decida si se queda).
- [ ] Batería muestreada de la DRM de Jorge (más adelante).
- [ ] Saturación (Airwindows), Wavetable y Supersaw (Surge XT).
- [ ] Mezcla más sencilla: quitar el sidechain y lo que no se use.
- [x] CPU: reparto entre núcleos (`src/par.h`, `--nucleos`, `--estres`). Falta medirlo en la Pi.
- [ ] Juno: mostrar el Cutoff en Hz (curva del Juno-6) en la pantalla del controlador.

## Resuelto (4-11-2026, segundo paquete)
- [x] Nombre nuevo: Freon Machine (recoge sola el estado del groovebox de la carpeta de al lado).
- [x] Mute del bombo que se quedaba fijo: los botones ahora funcionan igual si la controladora los manda como interruptor (127 y luego 0) o como pulsador. Pulsación corta = se queda; mantener = solo mientras se mantiene. Además, se ignora lo que vuelve por un bucle MIDI.
- [x] Solos en modo latch (se suman) o X-OR (exclusivo): botón en Mixer y nota 62 del canal del mezclador.
- [x] 303: Tune continuo de −3 a +3 octavas.
- [x] Juno: HPF continuo, como el deslizador del Juno-6.
- [x] Continuos: Pitch de la batería, Ratio 1–4 del DX, Mod ratio del West Coast, Tune de breaks y granular, Bits de sampler y breaks.
- [x] Pantalla en el orden de la controladora: capa de 16 knobs en dos filas de 8 con su CC, luego la segunda página y los botones. Batería: columnas por CC en el orden de la pantalla.
- [x] Sub como módulo aparte con su propio canal MIDI (9 por defecto) para la nota grave del secuenciador de acordes del Oxi.
- [x] EQ del mezclador en orden High, Mid, Low.

## Resuelto (4-11-2026, tras la auditoría)
- [x] Sin pantalla: todo se controla por MIDI (motor, kit, presets y su guardado con shift, snapshots, pad, grabación, breaks, granular, voz, efectos de máster, mutes, solos, cue, grupos, apagado).
- [x] MIDI de vuelta a las controladoras: valores, botones y luces de estado; todo al conectar una controladora; al Oxi no se le devuelve nada; sin eco hacia el potenciómetro que se está moviendo; máximo ~3000 mensajes/s.
- [x] Knobs en modo recogida (pickup), relativo (dos variantes) o absoluto.
- [x] Capa de 16 knobs en los 10 motores (arriba Cutoff, Reso, Env, A–D, Volume; abajo ADSR de filtro y de amplitud); el resto en CC 40–63.
- [x] Batería: Pitch, Decay, Snap, Filter (paso bajo / paso alto), Reso, Sweep, Level, Velocity y Pan; sin Drive ni Tone. Kit FM con Ratio, FM amount, FM decay, Feedback y Noise.
- [x] Velocidad: unos 20 dB entre tocar flojo y fuerte; abre el filtro en los motores que lo tienen; knob propio en el 303; en la batería cambia volumen, golpe, brillo y caída de tono.
- [x] Cambio de motor: sin sonido de prueba; las notas del motor anterior se apagan en 10 ms y no resucitan.
- [x] Repeat del máster: Amount = mezcla seco/repetición; segundo knob = tamaño (1 compás a 1/32); sin clic en cada vuelta.
- [x] Críticos de la auditoría: MIDI que vuelve tras desconectar un cable; valores imposibles rechazados (probado con 60 000 mensajes al azar); guardado seguro con copia .bak; un móvil dormido ya no bloquea nada; el audio se reabre solo si la interfaz se cae.
- [x] Interfaz de audio por nombre (`--audio "Scarlett"`), espera al arrancar (`--esperar-audio`), prioridad de tiempo real y memoria bloqueada en la Pi, servicio de arranque e instalación (`deploy/`).
- [x] Clics: faders, pan y envíos con rampa; redisparo de la batería y robo de voces del sampler con fundido; filtro DJ al cruzar el centro; delays de cinta que se deslizan al cambiar el tiempo.
- [x] Reloj MIDI exacto tras Start y Song Position; notas MIDI colocadas en su muestra exacta dentro del búfer.
- [x] Menos consumo: envolventes de la batería sin exp() por muestra, Modal y Voz más ligeros.
- [x] El kit DRM ya no aparece (confirmado en el código; lo que se veía era el programa anterior, que seguía abierto).

## Home y uso (16-11-2026)
- [x] **Home:** tu punto de partida, la memoria «Home». Se guarda desde la web y se vuelve a ella con ⌂ Home (arriba, también en el móvil) o sin pantalla con el LPD8 (CC, pads 1 y 8 mantenidos 2 s, con luces). Probado en el Mac; en la Pi está pendiente, porque no respondía.
- [x] **Contador de uso** por parámetro (Settings › Most touched, `usos.json`), para elegir la primera vista de las controladoras.
- [x] (Ya existía) Batería en 3 canales (Kick, Snare, Drums rest) y entradas Input 1-4 como canales: el monotron va por una de ellas.
- [x] Grabación de lives, fase 1 (estéreo, «lo último», marcas, descarga): ver GRABACION.md. Probada en el Mac; falta 1 hora en la Pi.
- [x] Grabación: registro de la interpretación (live.freon), entradas y multipista (17-11). Ver GRABACION.md.
- [ ] Grabación: regenerar desde live.freon y exportar MIDI (Pro Tools/Ableton); streaming.

## Filtro ladder de código abierto (17-11-2026)
- [x] **Ladder «Improved»** (D'Angelo y Välimäki, ICASSP 2013; código de MoogLadders, licencia tipo ISC) como opción en el Moog y el Phatty (parámetro Ladder, grupo Filter). Classic sigue por defecto, así que nada cambia hasta elegirlo.
  - El original se desafina por encima de ~3 kHz a 96 kHz (integrador explícito). Ahora da 2 pasos por muestra y lleva una corrección de corte medida: autooscila en la nota pedida, con error < 1 % hasta 9,5 kHz; por encima se queda en ~10 kHz. Estable en un barrido forzado de 10 s.
  - Mismo nivel que Classic en todos los presets (±0,1 dB). La diferencia de sonido crece con la resonancia.
  - CPU en el Mac: ~2,8 % de un núcleo por voz (Classic ~1 %). **Pendiente medirlo en la Pi.**
- [ ] Que Jorge compare Classic e Improved a oído, sobre todo con resonancia alta; si gana Improved, pasa a ser el de fábrica.
- [ ] Calibrar las curvas del Phatty (corte, envolventes, resonancia) grabando su Slim Phatty real.

## Scarlett 4i4 (3.ª gen.) en la Pi (23-11-2026)
- [x] La Pi la reconoce como tarjeta de sonido nada más enchufarla (no hizo falta quitar «Easy Start»). Freon: máster en salidas 1-2, pre-escucha en 3-4, Input 1-4 = entradas 1-4 (la 4i4 da 6 canales de entrada: 4 físicos y 2 de loopback). Buffer 256 (5,3 ms), 48 kHz.
- [x] Prueba de 46 s con notas en las 4 pistas y multipista: 0 cortes, CPU media 5,3 % (pico 6,3 %), 40 °C.
- [ ] Jorge: comprobar qué oye por los auriculares de la 4i4 al pulsar cue (si siguen a 3-4 o a 1-2) y probar voz y monotron por las entradas.
- [ ] Probar buffer 128 (2,7 ms) con un live completo si hace falta menos latencia.

## Visuales: la nevera dentro de la Freon (23-11-2026)
Hecho (falta probarlo en la Pi con el proyector):
- [x] `ui/nevera.html` (la nevera v26 → v27), servida por la propia Freon en `http://<ip>:8080/nevera.html`. Se abre en cualquier navegador conectado a la Freon (el Mac por la wifi `Freon-Machine`, de momento) y va al proyector por HDMI. La página solo escucha: no manda órdenes.
- [x] La Freon le manda 60 veces por segundo el espectro del máster, calculado igual que lo medía el navegador (así el «oído» de la nevera, calibrado con lives reales, sirve tal cual y no hace falta tarjeta en el Mac), los golpes de batería y sampler, el reloj del Oxi y cada knob. Solo trabaja mientras hay una nevera conectada, y el hilo de audio solo copia el máster a un anillo (`src/vis.h`).
- [x] Arranque: el show lo da Jorge con Mayús+S desde el ordenador (le gusta que la nevera empiece a escribir antes del play). Con `?auto` la página se salta el formulario y deja la pantalla de espera; si se recarga a mitad, sigue en el mismo minuto.
- [x] Final automático: la subida de tempo del final (≥ 30 % sobre el tempo habitual o > 190 bpm, subiendo, pasado el 60 % del show) lanza el estrobo de despedida; el Stop del Oxi, el negro, el logo y el R.I.P. Un Stop sin subida no acaba nada: Jorge usa mucho el Stop como recurso.
- [x] Momentos grandes automáticos, siempre en el 1 del compás del Oxi: FU-GA-DE-FRE-ÓN, cantad conmigo, logo con estrobo (8 compases), logo de gas y cartelas SOMOS / FUGA / DE / FREÓN. Llegan tras los drops y, con la energía arriba, al empezar frases de 8 compases; cada vez más a menudo, sin repetir el mismo dos veces seguidas, y los que llevan el nombre solo después de que la nevera cuente de dónde sale. El coro automático del clímax ya no es una sola vez por show.
- [x] Mandos que se ven siempre (con o sin Oxi en marcha, desde MIDI o desde la web): el filtro de T1-T3 que suenan abre y cierra la imagen (cerrado, 45 % de brillo; abierto, 130 %) y la reso la hace vibrar; cada giro suelta gas o escarcha. Máster: paso bajo oscurece, paso alto deja líneas sueltas, Riser sube vapor y hace temblar, Space deja neblina, Delay dibuja un eco, Repeat tartamudea, Gater es estrobo, Drive sube el contraste. La tecla D enseña los mandos que llegan (23-11-2026: antes casi no se notaban y el cutoff de frecuencia se leía mal).
- [x] v29 (24-11-2026): de comedido a descontrol. Una curva de intensidad gobierna todas las reacciones nuevas (empieza al 10 % y crece hasta el 100 %): latido del fondo, zoom del bombo (de casi nada a 10 veces más), carámbanos (pocos y pequeños al principio), saltos de las letras, temblor del Riser, vibración de la reso, estrobo del Gater, chispas. Los momentos grandes y las escenas son cada vez más seguidos. En el último 15 % (DESCONTROL): fallos y fugas nuevas en cada compás, momentos cada 4 compases, las escenas se mezclan con cuchillos y cubitos. En el final (subida de tempo), el ASCII se ve detrás de las cartelas y se desmadra con el tempo: explosiones, cuchillos y cubitos en cada tiempo.
- [x] v30 (24-11-2026): arranque limpio. Mayús+S ya no enseña los atajos (siguen en H). Lo de John Cage no se mete en mitad del texto de terminal del arranque, y la primera frase de verdad limpia ese texto. «Eso ha sido intenso» y las demás frases de después del clímax solo salen tras un clímax de verdad (acto 2 o más, con la energía arriba), no tras un momento del director. Las frases de los actos, en `FRASES-ACTOS.md`, para que Jorge las edite.
- [x] Frases: Jorge editó `FRASES-ACTOS.md` (v32) y votó las 597 sueltas en una página aparte (v33: 29 fuera, 14 cambiadas).
- [x] v34-v35 (25/26-11-2026): cara de buena a demonio; escenas nuevas (la nevera hablando, mapa hasta Buitrago siempre en el acto 1, rueda de reconocimiento, el cuchillazo, cinta de peligro, ojos gigantes, grietas); 4 pruebas nuevas (salida 76, el manual, el ensayo en Buitrago, El club de la lucha); logo sólido en la despedida; cortes y destellos; cada efecto del máster con su imagen; final automático solo por encima de 180 BPM y botón para apagarlo.
- [x] Efectos de envío (25-11-2026): con el envío al 100 % el efecto sale tan fuerte como lo que entra (medido; antes, de 0,5 a 9 dB por debajo).
- [x] Breaks (25-11-2026): se paran con el Stop del Oxi y esperan al Play; si se desenchufa el aparato del reloj, vuelven a ir solos.
- [x] v36 (27-11-2026): todas las escenas salen en cada show (programa por actos); nada las interrumpe y, si se cortan, siguen donde iban; golpes a pantalla completa (ojos con tres maneras de mirar, boca, cuchillazo, nombres, termómetro).
- [x] v37 (27-11-2026): capa sólida (textos grandes, bocadillos, rótulos del mapa, peligro, FUGA DE FREÓN, nombres, termómetro y cuchillo, lisos en el color del show); la nevera sin boca (solo ojos); fuera el golpe de la boca; la nevera de fondo casi desaparece en las escenas; frases sobre los hackeos a neveras de supermercados en Francia y Bruselas (octubre-noviembre de 2026).
- [x] v38 (27-11-2026): todas las escenas en sólido (sin ASCII); bocadillo de una pieza; logos (estrobo y logo de gas) en sólido; mapa de cerca como un mapa de verdad (A-1, sierra, embalses, Rascafría, flecha a Madrid); fuera la nevera de fondo en el mapa y en el cuchillazo; las letras del terminal ya no caen encima de las escenas; MODO DEMO (Shift+D o botón Demo en Settings › Visuals) que enseña todo, una cosa detrás de otra, con su título.
- [x] v39 (27-11-2026): fuera todo el ASCII. El fondo (nevera que respira, gas, fugas, nieve, cubitos, cuchillos, logo de gas) se pinta liso a resolución de pantalla en el color del show; la escarcha y el humo son niebla; el final (gas rojo y logo) también. Los efectos del máster siguen (Repeat, Lo-Fi, Comb, ecos, temblor, glitch por franjas). La v37 sigue en `ui/nevera-v37.html`; el prototipo Chimera, aparcado en `ui/nevera-chimera.html`.
- [x] v40 (27-11-2026): ESTILO MAPA. Todo lo que se dibuja pasa a polígono como el borde de la Comunidad de Madrid: curvas hechas de tramos rectos, rectas con un quiebro irregular fijo (no tiembla), esquinas en chaflán y trazos de final recto. `?suave` lo apaga para comparar. Mismo gasto que sin él.
- [x] v41 (27-11-2026): estilo mapa marcado. Sin quiebro de boceto: rectas limpias, círculos de 6-7 lados algo irregulares, chaflanes marcados. Gas en polígonos con contorno, humo que sube en capas como curvas de nivel, escarcha en mosaico de triángulos y el final (gas rojo y logo) en mosaico de triángulos.
- [x] 27-11-2026: vuelta a la v37 como nevera principal (mucho ASCII y algunas cosas en sólido); el estilo de las v38-v41 no convenció. La v41 queda en `ui/nevera-v41.html` (de ahí se pueden rescatar: modo demo, mapa con bordes reales, bocadillo de una pieza, logos sólidos, sin nevera de fondo en las escenas, Mayús+D en la espera, demo adelante/atrás).
- [x] v42 (27-11-2026): la v37 (ASCII) más lo bueno de la v38: modo demo (Mayús+D, también en la espera; ← →; botones en la web), mapa liso con los bordes reales de la Comunidad de Madrid y del término de Buitrago, bocadillo de una pieza con el texto encajado, logos sólidos (estrobo y logo de gas), escenas limpias (sin el recuerdo de fondo ni cubitos, cuchillos o carámbanos por delante), sin las fotos de Berlín y del club de la lucha.
- [x] v43 (27-11-2026): ojos gigantes en sólido con párpados (la pupila no se aplasta y se cierran del todo); la nevera con ojos grandes y la grieta en la puerta; FUGA DE FREÓN y PELIGRO centrados; el cuchillo de Phibs con el filo abajo; rueda con triángulo selector sobre cada uno (el señalado, relleno y saltando); fuera el cuchillo que corta la pantalla; cuchillos contra cubitos en sólido y con cuchillos más grandes; una grieta que crece y echa ramas; termómetro de punta recta y sin salirse.
- [x] v44 (27-11-2026): rueda de reconocimiento y cuchillos contra cubitos otra vez en ASCII; prueba de la nevera sin cara (sin ojos ni cuernos; `FACE_ON` en nevera.html la vuelve a poner). Los ojos gigantes siguen.
- [x] v45 (27-11-2026): la lluvia de neveras llena la pantalla (columnas que se apilan; 1, 2 y 3 por tiempo).
- [x] Limpieza (27-11-2026): la Pi no tenía el último cambio de código (breaks al desenchufar el reloj): subido y compilado. Cero avisos con el GCC de la Pi (13 de sangría engañosa arreglados, sin cambiar lo que hace). Restos movidos a `~/archivo-freon` (copias viejas de estado, paquete antiguo, ejecutable anterior, registro de compilación). Documentos de la Pi al día. Render 1 vs 4 núcleos idéntico, sin NaN, ASan/UBSan y TSan limpios, web sin errores. Sin avisos ni cortes en el registro de 24 h.
- [x] v46 (28-11-2026): con una escena en pantalla no sale nunca la nevera de fondo (ni en la tormenta de gas, que se quedaba debajo del bocadillo) y el gas de la tormenta se aparta; el Riser (ruido) suelta gas a chorros por las fugas y espesa el gas, más cuanto más abierto.
- [x] v47 (28-11-2026): más brillo de base; el Riser suelta mucho más gas; filtro del máster radical (paso bajo: la pantalla se cierra desde arriba y abajo y ondula bajo el agua; paso alto: líneas finas entrelazadas y desplazadas, más brillo); cada sinte con su efecto mientras suena: T1 filtro = ancho, reso = ondas; T2 filtro = alto, reso = saltos; T3 filtro = brillo, reso = glitches.
- [x] v48 (28-11-2026): con una escena en pantalla no entra ningún recuerdo (breakdown o frase del terminal metían una nevera al lado del cuchillazo); los pads del sampler sacan su palabra (el nombre del archivo, sin número) en grande en ASCII; la reso del filtro del máster enciende y hace vibrar el borde de la persiana y lo hace temblar todo.
- [x] Juno (28-11-2026): con la reso a tope y el corte alto (≥0,75) el filtro del KR-106 se volvía caótico (ruido de banda ancha, «digital»; medido en una toma de Jorge). Realimentación limitada a 4,6 (sigue autooscilando limpio). Corte y reso se deslizan (~15 ms, en trozos de 32 muestras) en vez de saltar en pasos de 0,01.
- [x] Máster (28-11-2026): el LPF y el HPF usan la reso del filtro del máster.
- [x] Presets igualados (28-11-2026): todos los presets de todos los motores a −29 dB (ponderación K, medido con --niveles y calibrado en bucle). El Juno sube 10,8 dB por motor (sobraba margen: el Volume estaba a tope en el Home). Estado v17: el trim del canal de cada pista (y de las fotos de mezcla) baja lo que subió su motor, así el Home suena igual; presets de fábrica guardados, a sus valores nuevos; los del usuario no se tocan. Copia previa en ~/archivo-freon/antes-igualar-presets de la Pi.
- [ ] Seguir desde la v48.
- [x] Scarlett (28-11-2026): su mezclador interno («Direct Monitor») mandaba las entradas 1-2 al 84 % a las salidas, y los auriculares salían de esa misma mezcla (la pre-escucha de la Freon no llegaba). Ahora cada salida va directa de la Freon (PCM 1-4 → salidas 1-4), y la Freon lo fija cada vez que abre la tarjeta (`scarlettDirect`, solo en Linux).
- [x] Comprobado con los cascos: la pre-escucha llega por las salidas 3-4.
- [x] Audio desbocado (28-11-2026): si la interfaz desaparece del USB un instante (pasó al sacar los cascos de la Scarlett), RtAudio sigue llamando miles de veces por segundo con error y el vigilante de «parado» no lo veía: la Freon se quedaba muda y al 350 % de CPU hasta reiniciarla. Ahora, más de 6 veces el ritmo normal de llamadas = se ha ido, y la reabre (si aún no ha vuelto, el plan de siempre).
- [x] Causa de la desconexión de la Scarlett al sacar los cascos: es del aparato (solo con la ruedita de cascos alta; pasa también en el Mac). En marcha con soporte de Focusrite: falta el vídeo y la prueba con hub alimentado.
- [x] Cascos (28-11-2026): si ningún canal está en cue, por los cascos suena el máster (al nivel de la pre-escucha); al pulsar o soltar un cue, fundido de 30 ms.
- [ ] Reducir el glitch horizontal.
- [ ] Probar la v38 con música en la tele y ajustar cuánto salen las escenas, los golpes, los cortes y los destellos.
  - Arreglos: durante una escena ya no se gastan frases ni salen fotos; las frases de la historia no se rompen hasta la venganza; la lluvia de neveras sale desde el acto 3.
- [x] v28 (24-11-2026), tras la revisión con Jorge:
  - La reso ya no hace vibrar la pantalla por estar alta (la 303 y el Moog suelen ir así): vibra al *moverla*. El filtro de T1-T3 cambia el brillo entre 70 % y 125 %, y moverlo da un destello.
  - Las frases largas se encogen hasta caber (antes se cortaba su parte de arriba, p. ej. «Todavía tengo la cicatriz…» en el acto 4).
  - Letras vivas: la frase del Terminal salta con el bombo, ondula al mover la reso, tiembla y sube con el Riser, se descuelga con el Tape stop, se congela con el Freeze y cambia letras en los fallos; la caja arranca letras sueltas (actos 3-4). En los actos 3 y 4, en un drop o con la energía arriba, la frase se rompe y cae al llegar la siguiente.
  - Escenas sin Terminal (8 compases, a tempo; las lanza el director o la tecla V): lluvia de neveras que se apilan y se abren con el bombo; FUGA DE FREÓN en letras gigantes que caen sílaba a sílaba; cuchillos contra cubitos con marcador; y, en la venganza, la nevera persiguiendo a la banda (KAKS, JASJ, PHIBS, MOX, MIKI) a saltos y tirando cuchillos.
  - Más MIDI: cada nota de T1-T3 es un carámbano (o un cuchillo, tras la puñalada) en su altura, de grave a agudo; los toms hacen ondas; rim y perc, chispas (desde el 9-12-2026: los dos toms, ondas; el Metal, chispas); cada corte del break desplaza una franja; cada grano del granular, una chispa; el bombo da un golpe de zoom; si se tocan muchos mandos, chispas y algún comentario. La Freon manda ahora la última nota de cada sinte (hace falta reiniciarla una vez).
- [x] ASCII a tempo: cuchillos y copos aparecen en los tiempos, cubitos y gas en corcheas, el fondo y la nevera grande laten en cada tiempo, la escarcha brilla con los charles, cada 4 compases la imagen falla un instante y cada 16 cambian las fugas.
- [x] Reacciones: bombo y caja reales (no adivinados), cutoff y reso de los sintes (sobre todo la 303) abren la fuga de gas, Freeze y granular congelado congelan la imagen, Tape stop la frena, Riser cuenta como subida, Repeat hace fallar la imagen a tempo, Gater es un estrobo a semicorcheas, el filtro del máster apaga la imagen, los saltos del break la hacen fallar y el sampler suelta cubitos. La nevera comenta los cambios de motor y de kit, mutes y solos, y el Stop y el Start del Oxi.
- [ ] Probar en la Pi y con el proyector, y que Jorge la vea con un live grabado (reproducir `live.freon` mueve la nevera igual que en directo).
- [ ] Los datos del evento (sala, ciudad, nombres del público) se escriben en la pantalla de inicio de la nevera. Para una pantalla sin teclado, pasarlos a la web de la Freon.
- [ ] Voz: de momento sin reacción (Jorge no lo ve claro).

Ideas para más adelante (de Jorge, 23-11-2026):
- [x] **Dibujar en la propia Pi** (24-11-2026, nevera v31): Chromium en quiosco (cage) por el HDMI de la Pi, servicio `freon-nevera` (`deploy/instalar-nevera-hdmi.sh`), prioridad baja y sin audio. Medido a 1080p: 62 fps (40 con `--estres` a la vez), pico de cálculo del audio 41 % → 44 %, 0 bloques fuera de tiempo, 0 cortes en la Freon real, 55 °C máx. Se maneja desde Settings › Visuals (la web manda «nev …», la nevera contesta «nevst {…}»). Falta probarlo con un proyector de verdad.
- **Que la nevera suene, como un canal más del mezclador.** Por plantear: su voz (síntesis de voz sin internet en la Pi, tipo espeak o Piper, leyendo sus frases), el zumbido del compresor, el tecleo del Terminal, o pitidos de electrodoméstico afinados a la tonalidad. Iría por su propio canal, con fader y mute.
- **Hablarle a la nevera** por un micro (una entrada de la Scarlett). Reconocer palabras sin internet en la Pi gasta mucha CPU (whisper.cpp): habría que medirlo, o limitarlo a unas pocas palabras clave.
