# Pruebas antes de producción

Todo lo que hay que comprobar antes de comprar y armar las 47 luces. Hazlas en orden: cada etapa evita gastar dinero o dañar piezas en la siguiente.

**Estados:** ✅ aprobada · 🟡 a medias · ⬜ pendiente · 💻 falta escribir código

Los límites marcados con * son propuestas nuestras, no normas. Ajústenlos con los primeros resultados y anoten el cambio.

## Resumen

| # | Prueba | Estado | Necesita |
|---|---|---|---|
| **A** | **Radio** | | |
| A1 | Central → luz en la mesa | ✅ | USB |
| A2 | Luz → central en la mesa | ✅ | USB |
| A3 | Alcance con vista despejada | 🟡 | Batería USB |
| A4 | Alcance real: central ↔ cerro | ⬜ | Batería USB |
| A5 | Obstáculos y caja cerrada | 🟡 | Caja |
| A6 | Varias luces a la vez | ⬜ 💻 | 2 o más C3 |
| A7 | Pérdida y regreso de la señal | ⬜ 💻 | Tira LED |
| A8 | 24 horas sin fallas | ⬜ | USB |
| **B** | **Electricidad en la mesa** | | |
| B1 | Soldaduras y cortos | ⬜ | Cautín, multímetro |
| B2 | Baterías | ⬜ | Multímetro |
| B3 | Panel solar | ⬜ | Multímetro, sol |
| B4 | Cargador TP4056 | ⬜ | Multímetro |
| B5 | Tira LED con USB | ⬜ 💻 | Cautín |
| B6 | Tira y C3 directo de la batería | ⬜ 💻 | B1 a B5 |
| B7 | Apagado de la tira (MOSFET) | ⬜ 💻 | B6 |
| B8 | Lectura de batería | ⬜ 💻 | B6 |
| B9 | Consumo real | ⬜ 💻 | B6 |
| **C** | **Energía** | | |
| C1 | Duración de la batería | ⬜ 💻 | Etapa B |
| C2 | Carga y gasto al sol | ⬜ 💻 | Etapa B |
| C3 | Días nublados y batería vacía | ⬜ 💻 | C2 |
| **D** | **Visibilidad de noche** | | |
| D1 | Cuánta luz hace falta | ⬜ 💻 | B5 |
| D2 | Hacia dónde apuntar | ⬜ | D1 |
| D3 | Colores, patrones y separación | ⬜ 💻 | 2 luces |
| **E** | **Caja y clima** | | |
| E1 | Agua | ⬜ | Caja |
| E2 | Calor | ⬜ | Caja |
| E3 | Frío | ⬜ | Caja |
| E4 | Viento, granizo y robo | ⬜ | Caja y base |
| **F** | **Programa** | | |
| F1 | Número de cada luz | ⬜ 💻 | 2 C3 |
| F2 | Horario y sueño | ⬜ 💻 | B7 |
| F3 | Reinicios | ⬜ 💻 | F2 |
| F4 | Central con WiFi | ⬜ 💻 | Router |
| F5 | Mensajes falsos | ⬜ 💻 | 1 ESP32 extra |
| F6 | Página, turnos y pagos | ⬜ 💻 | F4 |
| **G** | **Piloto de 3 a 5 cajas** | ⬜ | Todo lo anterior |

**Lo más urgente es A4 y D1.** Deciden dónde va la central y cuánta luz, panel y batería necesita cada caja. Si el resultado cambia el diseño, conviene saberlo antes de comprar.

## Reglas de seguridad

1. **Nunca conectes USB y batería al mismo tiempo.** En muchas SuperMini el pin 5V está unido al USB, y los 5 V podrían llegar a la batería. Desconecta la batería antes de cargar un programa.
2. **Revisa la polaridad con el multímetro** antes de conectar batería, cargador o panel. Los colores de los cables pueden engañar.
3. **Nunca midas corriente (A) tocando directo los dos polos de una batería.** Eso es un corto. La corriente se mide *en serie*, y la punta roja debe regresar a la entrada de voltaje al terminar.
4. **No sueldes directo sobre la 18650.** Usa el portapila, y suelda siempre sin batería puesta.
5. **Desecha la batería** si está golpeada, hinchada, huele raro o se calienta sin uso.
6. No dejes la primera carga sin vigilancia. Hazla sobre una superficie que no se queme.
7. No cargues la batería a menos de 0 °C ni a más de 45 °C.
8. Cambia una sola cosa a la vez, y haz los cambios con todo desconectado.

---

## A. Radio

### A1. Central → luz en la mesa ✅

**Resultado (13 dic 2026):** 0% de pérdida en modo normal y LR, con señal de -15 dBm. El LED azul del C3 quedó fijo.

### A2. Luz → central en la mesa ✅

**Resultado (13 dic 2026):** primero falló. La central no recibía ninguna respuesta, así que se compararon dos potencias:

| Potencia del C3 | Enviados | Recibidos |
|---|---:|---:|
| Máxima | unos 100 | 0 |
| 8.5 dBm | unos 100 | todos |

Se dejó en 8.5 dBm y el enlace quedó en 0% de pérdida. **Falta confirmarlo con el segundo C3**, porque puede variar entre placas.

### A3. Alcance con vista despejada 🟡

**Resultado parcial:** buen alcance, con parpadeo al tapar la antena. No se anotó la distancia ni se guardó el registro. Hay que repetirla midiendo.

**Pasos**
1. Central fija y en alto, conectada a la laptop. En la terminal:
   ```
   ~/.platformio/penv/bin/pio device monitor -e central
   ```
2. C3 con batería USB, lejos del cuerpo y del celular.
3. Detente 20 segundos a 25, 50, 100, 200, 300 y 400 m. Anota hora, distancia y LED.
4. Sigue hasta que solo haya destellos cortos.

**Aprueba si:** a la distancia que se necesita, al menos un modo pierde 10% o menos* y la señal promedio es de -85 dBm o mejor*. El margen es para lluvia, vegetación y placas menos buenas.

### A4. Alcance real: central ↔ cerro ⬜

Es la que decide si la central puede estar en una casa.

**Pasos**
1. Mide en Google Earth la distancia de cada posible ubicación de la central a la luz **más lejana** del pescado.
2. Pon la central en ese lugar, en alto y sin paredes enfrente.
3. Lleva el C3 a los dos extremos del pescado, al centro y al punto más escondido. Colócalo a la altura que tendrá la caja.
4. Quédate 2 minutos en cada punto, sin taparlo.

**Aprueba si:** los cuatro puntos cumplen lo mismo que A3.

**Si falla:** subir la central, cambiar su antena, ponerla en el cerro con su propio panel e internet, o hacer que algunas luces repitan el mensaje.

### A5. Obstáculos y caja cerrada 🟡

**Resultado parcial:** tapar la antena hace parpadear el LED. Es normal.

**Pasos**
1. A una distancia donde la señal sea estable, mide el C3 solo durante 1 minuto.
2. Repite con el C3 dentro de la caja cerrada, con panel, batería y cables en su lugar final.
3. Repite con la caja mojada.

**Aprueba si:** la caja armada pierde menos de 6 dB* contra el C3 solo. Si no, aleja la antena del panel, la batería y los cables.

### A6. Varias luces a la vez ⬜ 💻

**Pasos**
1. Enciende todas las luces disponibles y déjalas 30 minutos.
2. Revisa que cada una aparezca con su propia clave en la central.
3. Repítelo en el piloto con 3 a 5 luces.

**Aprueba si:** todas pierden 1% o menos* en la mesa y los cambios de color se ven al mismo tiempo.

**Código pendiente:** la central solo vigila 8 luces. Hay que subirlo a 47 más repuestos.

### A7. Pérdida y regreso de la señal ⬜ 💻

**Pasos**
1. Con un patrón encendido, apaga la central 10 segundos y vuelve a encenderla.
2. Repite con 5 minutos.
3. Repite alejando la luz hasta perder la señal y regresando.

**Aprueba si:** la luz conserva su último color en cortes breves, pasa a un color seguro en cortes largos y regresa sola en menos de 5 segundos* al volver la señal.

### A8. 24 horas sin fallas ⬜

Deja la central y las luces con USB y el monitor abierto por 24 horas.

**Aprueba si:** no hay reinicios (`rst:` en el registro), ni líneas `ERROR`, ni luces "sin reportes".

---

## B. Electricidad en la mesa

### B1. Soldaduras y cortos ⬜

Sin batería, panel ni USB conectados.

1. Revisa con lupa que no haya puentes de estaño ni hilos sueltos.
2. En modo continuidad, mide entre positivo y GND en la entrada y salida del TP4056, la tira y el C3. **No debe quedarse pitando.** Un pitido breve puede ser el capacitor cargándose.
3. Comprueba que cada cable sí conecte de punta a punta.
4. Confirma que la franja del capacitor (negativo) vaya hacia GND.

**Aprueba si:** no hay cortos y todas las uniones aguantan un jalón suave.

### B2. Baterías ⬜

1. Mide el voltaje de cada batería nueva.
2. Cárgala por completo, déjala 24 horas sin usar y vuelve a medir.

**Aprueba si:** llega entre 3.0 y 4.2 V, y después de cargarla se mantiene en 4.1 V o más*. No uses una que llegue a menos de 2.5 V.

La capacidad real se mide en C1: las baterías baratas suelen tener menos de lo que dice la etiqueta.

### B3. Panel solar ⬜

Al mediodía, con cielo despejado y el panel hacia el sol.

1. Mide el voltaje sin nada conectado.
2. Mide la corriente con el multímetro directo entre sus dos cables. En un panel de este tamaño es seguro; **en una batería no**.
3. Repite detrás de la tapa transparente y, por último, acostado como iría en la caja.

| Medición | Esperado | Medido |
|---|---|---|
| Voltaje sin carga | 6 V o un poco más, **menos de 8 V** | |
| Corriente al sol directo | cerca de 320 mA | |
| Corriente detrás de la tapa | al menos 85%* de la anterior | |
| Corriente en posición final | | |

**Si pasa de 8 V**, no lo conectes: es el máximo del TP4056.

### B4. Cargador TP4056 ⬜

1. Pon la batería en el portapila y confirma la polaridad con el multímetro. Después conéctala a B+ y B−.
2. Carga primero con un cargador USB normal en el TP4056, sin panel ni C3. Vigila la temperatura.
3. Al terminar, mide la batería.
4. Desconecta el USB, conecta el panel a IN+ e IN− y confirma que encienda la luz de carga.

**Aprueba si:** la carga termina entre 4.15 y 4.25 V, la batería no pasa de tibia y el panel también carga. El chip del cargador sí puede calentarse bastante con USB.

> En OUT no siempre hay 4.2 V: es el voltaje de la batería, entre unos 3 y 4.2 V.

### B5. Tira LED con USB ⬜ 💻

Sin batería. Datos en GPIO10 con la resistencia de 330 Ω, y la tira a 5V y GND.

1. Cuenta los LEDs de cada tira.
2. Confirma que el cable de datos entre por **DIN**, siguiendo la flecha de la tira.
3. Enciende primero un LED con poco brillo y después todos.
4. Prueba rojo, verde, azul y blanco.

**Aprueba si:** los colores son correctos y no hay parpadeos en 10 minutos.

**Si parpadea o cambia de color solo:** el C3 manda 3.3 V y la tira a 5 V espera unos 3.5 V. Debería mejorar en B6.

### B6. Tira y C3 directo de la batería ⬜ 💻

Decide si nos ahorramos 47 elevadores de 5 V. **USB desconectado.** OUT+ del TP4056 va al pin 5V del C3 y a la tira.

1. Con la batería llena, muestra cada color y el blanco durante 5 minutos.
2. Deja que se gaste y repite cerca de 3.9, 3.7, 3.5 y 3.3 V.
3. En cada punto revisa color, parpadeos, reinicios y reportes a la central.

| Batería | Colores bien | Azul y blanco bien | Sin reinicios | Radio bien |
|---|---|---|---|---|
| 4.2 V | | | | |
| 3.9 V | | | | |
| 3.7 V | | | | |
| 3.5 V | | | | |
| 3.3 V | | | | |

**Aprueba si:** funciona sin parpadeos ni reinicios hasta 3.5 V*. Ese sería el punto para apagar la tira.

**Si falla:** agregar el elevador y repetir B6 y B9 con él.

### B7. Apagado de la tira (MOSFET) ⬜ 💻

1. Con los pines de CONTEXTO.md, enciende y apaga la tira 20 veces.
2. Apágala y mírala a oscuras.
3. Mide la corriente de la tira apagada.
4. Toca el MOSFET tras 10 minutos en blanco.

**Aprueba si:** queda totalmente oscura, arranca apagada al reiniciar y el MOSFET no se calienta.

### B8. Lectura de batería ⬜ 💻

Compara el voltaje que reporta la luz con el del multímetro en cinco puntos, de 4.2 a 3.3 V.

**Aprueba si:** la diferencia es de 0.05 V o menos* después de calibrar.

### B9. Consumo real ⬜ 💻

Multímetro **en serie** entre OUT+ del TP4056 y el circuito. Empieza en la escala más alta, normalmente 10 A.

| Estado | Estimado | Medido |
|---|---:|---:|
| Dormida | menos de 2 mA | |
| Solo radio, tira apagada | unos 100 mA | |
| Un color, brillo medio | unos 180 mA | |
| Un color, brillo completo | unos 260 mA | |
| Blanco, brillo completo | unos 580 mA | |

**Gasto por noche** = corriente × 4 horas. Con esto se corrige el tamaño del panel y la batería.

**Si dormida gasta más de 2 mA:** revisa el LED rojo de encendido de la placa, el cargador y el MOSFET.

---

## C. Energía

### C1. Duración de la batería ⬜ 💻

1. Carga la batería por completo y desconecta el panel.
2. Deja un color a brillo completo hasta que se apague sola.
3. Anota las horas y el voltaje cada hora.

**Capacidad real** ≈ corriente medida en B9 × horas.

**Aprueba si:** da al menos 2,400 mAh* y, con el patrón normal, alcanza para 2 noches de 4 horas sin sol.

### C2. Carga y gasto al sol ⬜ 💻

Es la prueba de energía más importante. Caja armada afuera, en la posición final y con el horario normal, mínimo **7 días**.

Anota cada día el voltaje antes de encender, al apagar y el clima. Midan siempre a la misma hora.

**Aprueba si:** el voltaje de antes de encender no baja a lo largo de la semana.

Hagan una parte en **diciembre o enero**, cuando hay menos sol. Aprobar en verano no demuestra que funcione en invierno. Con el panel actual estimamos que entran unos 900 mAh en un día soleado de invierno: un color a brillo completo gasta un poco más que eso, y a brillo medio sobra.

### C3. Días nublados y batería vacía ⬜ 💻

1. Tapa el panel por 3 días con el horario normal.
2. Confirma que baje el brillo y después se apague al llegar al límite.
3. Destapa el panel y no toques nada más.

**Aprueba si:** se apaga sin reiniciarse una y otra vez, no baja de 3.0 V y vuelve sola a funcionar con el sol.

---

## D. Visibilidad de noche

### D1. Cuánta luz hace falta ⬜ 💻

Puede hacerse con la tira por USB, antes de tener la caja.

1. Elige de 3 a 5 lugares desde donde la gente vería el pescado. Mide su distancia.
2. Con permiso para estar ahí, lleva la luz al cerro o a un lugar oscuro a la misma distancia.
3. Prueba 1, 4 y 8 LEDs a 25, 50 y 100% de brillo, en rojo, verde, azul y blanco.
4. Pide a 5 personas que digan qué color ven, sin decirles cuál es.
5. Repite con luna llena o con las luces normales de la ciudad.

| Lugar | Distancia | LEDs | Brillo | Color | Lo ven (de 5) | Aciertan color (de 5) |
|---|---|---|---|---|---|---|
| | | | | | | |

**Aprueba si:** al menos 4 de 5 ven la luz a simple vista y aciertan el color* desde los lugares principales, con un brillo que la energía de C2 sí soporte.

**Si falla:** probar el LED de 3 W con lente del plan original. Necesitaría más panel y batería, así que hay que repetir B y C.

No usen fotos para decidir: la cámara capta más luz que el ojo.

### D2. Hacia dónde apuntar ⬜

En `prototipo.jpg` los LEDs miran al cielo, pero el público está a un lado.

Compara desde el mismo lugar: hacia arriba, hacia la ciudad y hacia la ciudad con difusor.

**Aprueba si:** la opción elegida se ve bien desde todos los lugares principales y no deslumbra a senderistas, vecinos ni conductores.

### D3. Colores, patrones y separación ⬜ 💻

1. Separa dos luces a la distancia que tendrían en el pescado. ¿Se ven como dos puntos?
2. Muestra los 7 colores y anota cuáles se confunden.
3. Muestra los 6 ritmos: fijo, lento, rápido, doble, respirar y destello.

**Aprueba si:** las personas distinguen los puntos, los colores y los ritmos que se van a vender. Los que se confundan se quitan o se cambian. Eviten destellos rápidos de más de 3 por segundo, porque pueden afectar a personas con epilepsia fotosensible.

---

## E. Caja y clima

### E1. Agua ⬜

**Sin electrónica.** Pon papel seco dentro de la caja cerrada.

1. Riégala con manguera por todos lados durante 10 minutos.
2. Déjala una noche afuera y revisa el papel y la condensación.
3. Repite después de E2, E3 y E4: el calor, el frío y los golpes pueden abrir los sellos.

**Aprueba si:** el papel sigue completamente seco las dos veces.

### E2. Calor ⬜

Una caja transparente y cerrada al sol se calienta como un coche. Esto puede dañar la batería.

1. **Sin batería**, pon un termómetro donde iría y deja la caja al sol un día completo.
2. Anota la temperatura interior y exterior cada hora.
3. Calcula la diferencia y súmala a la temperatura máxima de verano.

**Aprueba si:** el lugar de la batería se quedaría a 45 °C o menos en verano.

**Si falla:** pintura blanca, batería abajo y a la sombra, espacio de aire bajo el panel, ventilación con membrana o batería fuera de la caja. Otra opción es detener la carga cuando haya calor, pero eso requiere otro cargador o piezas extra.

### E3. Frío ⬜

1. Deja la caja armada afuera en una noche bajo cero.
2. Revisa que encienda, responda y mantenga sus colores.
3. Mide cuánto menos dura la batería.
4. Al amanecer, revisa la temperatura de la batería cuando el panel empieza a cargar.

**Aprueba si:** funciona toda la noche. El TP4056 común **no evita** cargar bajo 0 °C: si ocurre, hay que resolverlo antes de producir.

### E4. Viento, granizo y robo ⬜

1. **Viento:** instala una base completa y jálala desde arriba en las cuatro direcciones. Déjala afuera durante una temporada de viento; aquí hay rachas de 55 a 75 km/h.
2. **Golpes:** sin electrónica, suelta sobre la tapa una bola de acero o piedra de unos 2.5 cm desde 2 m, cinco veces. Usa lentes de protección.
3. **Robo:** dale a alguien herramientas comunes y mide cuánto tarda en quitar la caja.

**Aprueba si:** la base no se mueve, la tapa no se rompe, E1 se vuelve a aprobar y quitar la caja toma más de 5 minutos*.

---

## F. Programa

### F1. Número de cada luz ⬜ 💻

Hoy todas las luces usan el primer color.

Asigna números distintos a dos luces, manda un color a cada una, apágalas y vuelve a encenderlas.

**Aprueba si:** cada luz muestra solo su color y recuerda su número. Cambiar una luz dañada debe tomar menos de 5 minutos*.

### F2. Horario y sueño ⬜ 💻

1. Prueba un horario corto: 2 minutos encendida y 5 dormida, 20 veces.
2. Prueba el horario real de 19:00 a 23:00 durante 3 noches.

**Aprueba si:** todas encienden y apagan con menos de 10 segundos* de diferencia, sin que ninguna se quede dormida.

### F3. Reinicios ⬜ 💻

Corta la energía de la luz, la central y el router, uno por uno y después juntos. Hazlo dentro y fuera de horario.

**Aprueba si:** todo se recupera solo, sin ir al cerro.

### F4. Central con WiFi ⬜ 💻

El ESP32 tiene un solo radio: las luces deben usar el mismo canal que el router.

1. Conecta la central a internet y repite A1 y A2.
2. Cambia el canal del router o reinícialo.
3. Desconecta el internet por 10 minutos.

**Aprueba si:** la pérdida no pasa de 5%*, las luces encuentran el canal nuevo solas y hay un patrón de respaldo sin internet.

### F5. Mensajes falsos ⬜ 💻

Hoy cualquiera con un ESP32 cerca podría controlar las luces. Debe resolverse antes de instalar en público.

1. Con otro ESP32, manda colores sin la clave correcta.
2. Graba un mensaje válido y vuelve a mandarlo después.

**Aprueba si:** las luces ignoran los dos.

### F6. Página, turnos y pagos ⬜ 💻

Usa siempre el **modo de prueba** de Mercado Pago o Stripe.

| Caso | Debe pasar |
|---|---|
| Pago aprobado | Se aparta el turno una sola vez |
| Pago rechazado o abandonado | No se aparta y el horario se libera |
| Dos personas eligen el mismo turno | Solo una lo obtiene |
| El aviso de pago llega dos veces | No se duplica |
| La central está desconectada | Se avisa y se reprograma o reembolsa |
| Dedicatoria ofensiva | No se publica sin revisión |

**Aprueba si:** todos los casos funcionan y el patrón mostrado es el que se vio en la vista previa.

---

## G. Piloto de 3 a 5 cajas

Cajas con el **diseño final**, no versiones de mesa. Instálenlas afuera, de preferencia en el cerro y con permiso, mínimo **30 días**.

Incluyan los puntos más difíciles: el más lejano, el de más sombra y el más expuesto.

**Aprueba si, durante los 30 días:**
- [ ] Encienden al menos 98%* de las noches programadas.
- [ ] Ninguna batería baja de 3.3 V* ni muestra una caída semana tras semana.
- [ ] No entra agua ni se sueltan piezas.
- [ ] No hace falta reiniciar nada a mano.
- [ ] Se ven bien desde los lugares elegidos.
- [ ] Se sabe cuánto tarda armar, instalar y cambiar una caja.

Si cambia una pieza importante (batería, panel, LEDs, caja o cargador), repitan sus pruebas y reinicien los 30 días.

---

## Decisión final: ¿compramos las 47?

Solo si todo está marcado:

- [ ] Permiso por escrito del dueño del terreno y del municipio.
- [ ] Número de luces confirmado con la medida real del pescado.
- [ ] Ubicación de la central elegida con A4.
- [ ] Cantidad de LEDs, brillo y dirección elegidos con D1 a D3.
- [ ] Panel y batería elegidos con mediciones, no estimaciones.
- [ ] Piloto aprobado.
- [ ] Mensajes protegidos (F5).
- [ ] Lista de partes y costo por caja actualizados con cotizaciones.
- [ ] Al menos 5 cajas de repuesto* en el presupuesto.
- [ ] Alguien responsable del mantenimiento.

**Al recibir el lote**, prueben cada caja antes de subirla: color, radio, carga, batería y sello. Las piezas baratas varían, y cambiarlas en la mesa es mucho más fácil que en el cerro.

## Registro de resultados

Agreguen una fila por cada intento, también cuando falle.

| Fecha | Prueba | Luz | Quién | Resultado | Números y notas |
|---|---|---|---|---|---|
| 13 dic 2026 | A1 | 4030A0 | | ✅ | 0% de pérdida, -15 dBm |
| 13 dic 2026 | A2 | 4030A0 | | ❌ | 0 respuestas a potencia máxima |
| 13 dic 2026 | A2 | 4030A0 | | ✅ | 0% de pérdida a 8.5 dBm |
| 13 dic 2026 | A3 | 4030A0 | | 🟡 | Buen alcance; faltó medir distancia y guardar registro |
| | | | | | |
