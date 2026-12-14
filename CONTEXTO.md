# Handoff: Proyecto "Pescadito de Luz" (contexto completo)

Documento para otro agente Claude. Idioma del usuario: español (México, Chihuahua). Usa la app móvil, así que prefiere respuestas cortas, sin repetir recapitulaciones, con links de compra cuando se pidan. Responde en español.

## 1. Idea del proyecto

- Iluminar con luces solares un pescado (contorno) en el Cerro del Pescadito, junto al Periférico de la Juventud, en la ciudad de Chihuahua.
- Unas 47 cajas de luz RGB, inalámbricas, que duren toda la noche y se comuniquen con una central.
- Los usuarios pagan en un sitio o app para elegir colores o patrones. Lo recaudado se destina a reforestación.
- Pedidos del usuario a lo largo del chat: viabilidad, permisos, costos y patrocinadores, investigación de proyectos parecidos, antirrobo, modelos 3D, sitio demo, materiales más baratos, esquema de caracteres por color, prototipo, links de compra con envío rápido a México y checklist de demo.

## 2. Diseño técnico vigente

### Radio y comunicación
- ESP-NOW entre central y luces. Es gratis (2.4 GHz). El único costo real es el internet de la central (WiFi de casa) y la luz.
- Modo ESP-NOW Long Range (LR) con `esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR)`.
- Alcance estimado: 220 a 400 m con línea de vista en ESP-NOW normal, unos 500 m en LR. Por probar.
- La central manda los 47 colores unas 20 veces por segundo. Cada luz es "tonta": solo recibe su color.
- Horario: encendido de 19:00 a 23:00, deep sleep el resto.

### Luz (una caja)
- Microcontrolador: ESP32-C3 SuperMini (el usuario ya tiene uno).
- LEDs: tira WS2812B de 8 LEDs.
- Energía: panel solar 6 V 2 W (unos 136×110 mm). El usuario preguntó si 1.92 W servía; la conclusión fue que sí, con batería de 2 a 3 noches de autonomía.
- Batería: 18650 de 3000 mAh, con TP4056 con protección (DW01 + FS8205). Carga a 1 A máximo.
- Boost 3.7 V → 5 V: NO está en la lista de compras todavía. Es necesario. Se acordó recomendarlo y el usuario aún no confirma si lo agrega.
- IRLZ44N como interruptor de bajo lado (corta el GND de la tira de día).
- Resistencia de 330 Ω en la línea de datos, capacitor de 470 µF en la alimentación de la tira.
- Divisor de 100k/100k en la batería, leído por GPIO4 para medir voltaje.

### Pines propuestos (ESP32-C3 SuperMini)
- GPIO10: datos a la tira (vía 330 Ω).
- GPIO3: gate del IRLZ44N (con 100k a GND para que arranque apagado).
- GPIO4: lectura del divisor de batería (ADC).
- Evitar GPIO2, GPIO8 y GPIO9 porque son pines de arranque.

### Conexiones en protoboard (lista usada en el chat)
1. Panel + → TP4056 IN+. Panel − → TP4056 IN−.
2. TP4056 OUT+ → entrada + del boost. TP4056 OUT− → entrada − del boost.
3. Batería + → TP4056 B+. Batería − → TP4056 B−.
4. Salida del boost (5 V) → riel +5 V. Salida − del boost → riel GND.
5. 5V del ESP32 → riel +5 V. GND del ESP32 → riel GND.
6. Capacitor 470 µF: + a 5 V, − al GND de la tira.
7. GPIO10 → 330 Ω → DIN de la tira.
8. Tira: VDD → +5 V. GND → drenaje (D) del IRLZ44N.
9. IRLZ44N: fuente (S) → riel GND. Gate (G) → GPIO3. 100k de G a GND.
10. Divisor: batería + → 100k → punto medio → 100k → GND. Punto medio → GPIO4.

### Pruebas antes de conectar el ESP32
- Panel al sol: unos 6 V.
- TP4056 cargando: salida unos 4.2 V.
- Boost sin carga: 5.0 V.
- Después, ESP32 y tira.

### Diagramas hechos en el chat
- Diagrama de bloques (con potencia, datos y GND).
- Diagrama de conexiones reales con colores por señal. Tiene algunos cruces sin unión y no dibuja el GND del capacitor ni del divisor.

## 3. Caja (enclosure)

Requisitos: panel de 2 W dentro, impermeable, resistente a nieve, lluvia y granizo, rango de -20 a 60 °C (la especificación de la TXPRO).

Opciones investigadas, con precios aproximados en MXN:
- TXPRO TXG-01-5, 160×160×90 mm, IP65, tapa transparente, Syscom: unos 257 a 329 por unidad. Es cara para 47. Syscom no publica precio, hay que cotizar por teléfono: +52 614 415-2525 (sucursal Chihuahua).
- Caja de acrílico 15×15×20 cm, importada de China (Mercado Libre): unos 151 por unidad. Sin sellar; hay que poner silicón. Opción para demo.
- Capelo de acrílico 15 cm (nacional): unos 315 por unidad.
- Acrílico 15×15×15 nacional: 550. Descartada.
- Cajas de acetato: muy delgadas, descartadas.
- Tóper hermético: unos 12 por unidad, solo para demo (dura uno o dos años al sol).
- Caja estanca IP65 opaca genérica 100×100×70 mm ABS (Mercado Libre): unos 49 por unidad, pack de 5 a 243.58. Opción barata con panel encima.
- Tubo PVC sanitario de 4" con tapa: alternativa barata.
- Frascos Mason: unos 66 por unidad. Descartados por precio.
- Truco recomendado: instalar la caja de cabeza (tapa hacia abajo) sobre una base sellada.

Diseño ambiental acordado: pintura blanca, batería lejos de la tapa, silica gel dentro, membrana transpirable para ventilar, recubrimiento conformal en la placa, no cargar bajo 0 °C, tapa de policarbonato en la versión final por granizo, sensor de temperatura interna del ESP32-C3 para registrar.

Clima de referencia de Chihuahua: heladas y nieve ocasionales, rachas de viento de 55 a 75 km/h, granizo en tormentas, de -4 °C en la ciudad a un récord histórico de -30 °C.

Antirrobo acordado: unidades de bajo valor, epóxico, tornillos de seguridad, latido "sigo viva" a la central, unidades de repuesto, base de concreto con J-bolts.

El usuario pidió en el último turno cajas genéricas transparentes con las medidas, de plástico, para modificarlas él mismo. No se cerró una opción.

## 4. Documentos y artefactos existentes

- Sitio demo publicado: artefacto "Pescadito de Luz", slug 7d096591-7396-45f9-a591-e33abe9e6e48. Contiene un SVG con 47 puntos, constructor de patrones, simulación de pago y cola. Archivos locales: /home/claude/demo/index.html, cerro.jpg, pts.json.
- Documento "Proyecto Pescadito de Luz" (doc id efb59dd2-47d5-4c24-a33e-73544f335822). Está desactualizado respecto al diseño actual.
- Hoja "Checklist demo Pescadito de Luz": artefacto slug 994301cd-22c0-438a-8b7a-ad7345094511, nodo c8c7a974-792f. Hoja "Checklist" con zona zona de tabla A4:I25, encabezados en la fila 4: Listo, Artículo, Grupo, Cant., Precio c/u, Subtotal, Dónde, Link, Para qué / notas. Columna C con lista desplegable: Cada luz (×2), Central, Consumibles, Herramientas, Software. C1 suma los subtotales (último valor leído: 1,792 MXN). C2 cuenta los artículos marcados. Zona horaria America/Chihuahua, idioma es-MX. Al leer la hoja de nuevo, revisa la revisión actual porque el usuario la editó.
- Precios en la hoja: varios son estimados y están marcados como "Precio estimado". El usuario debe reemplazarlos por los reales al comprar.
- Artículos principales de la hoja: caja TXPRO (2 unidades, estimada en 200 c/u), panel 6 V 2 W (estimado 120, link https://uelectronics.com/producto/6v-paneles-solares/), ESP32-C3 SuperMini (85), tira WS2812 8 LEDs (17), TP4056 (9), 18650 3000 mAh (80), holder 18650 (15), IRLZ44N (15), capacitor 470 µF (2), kit de 600 resistencias (48), vinilo/lija, cinta Santul 5701, ESP32 DevKitC V4 32U (145, central), antena IPEX (32), cargador USB, protoboard MB-102 (ya lo tiene), cables Dupont, kit de soldadura 60 W con multímetro (450 estimado), Arduino IDE (gratis).
- Falta en la hoja: boost 3.7 → 5 V; silica gel; membrana de ventilación; recubrimiento conformal; difusor de acrílico opalino; la caja elegida para la demo (pendiente).

## 5. Estado y pendientes

Pendiente de decisión del usuario:
- Elegir la caja para la demo: acrílico 15×15×20 (unos 151) o caja opaca genérica (unos 49). La última pregunta del asistente fue: "¿Pruebo con una de acrílico para la demo y la agrego a la hoja?". Sin respuesta.
- ¿Agregar el boost 3.7 → 5 V a la hoja? Preguntado, sin respuesta.
- Actualizar la hoja con silica gel, membrana de ventilación, recubrimiento conformal y difusor. Ofrecido, sin confirmar.

No hecho todavía:
- Firmware: receptor ESP-NOW para la luz (driver WS2812, horario, deep sleep) y emisor LR en la central. Ofrecido como guía para principiantes, no aceptado.
- Actualizar el documento del proyecto y el sitio demo al diseño nuevo (no pedido aún).
- Compra real de componentes. Cada precio está pendiente de cotización o compra.

## 6. Preferencias del usuario

- Respuestas cortas en el móvil: lo que se pide primero, sin preámbulos.
- Quiere opciones baratas y genéricas antes que marcas caras.
- Quiere links de compra y envío rápido a México.
- Prefiere que el trabajo se entregue en la hoja o en artefactos, no solo en texto largo.
- Ya no quiere recapitulaciones de lo que se discutió.
- Responde con cortesías breves. Usa "no no no" cuando algo no le gusta; ajusta sin discutir.
- Quiere objetividad técnica: "100% objetivo", "lo más eficiente en costo y funcionamiento".
- El usuario mencionó (en mensaje anterior) que le interesa que cada caja se pueda elegir en color por el usuario final, y un sistema de caracteres por color: columnas de ritmo (Fijo, Lento, Rápido, Doble, Respirar, Destello) y filas de color (Rojo, Amarillo, Verde, Cian, Azul, Magenta, Blanco).

## 7. Decisiones técnicas ya tomadas (no rehacer)

- Central: ESP32 DevKitC V4 32U con antena IPEX externa.
- Luces: ESP32-C3 SuperMini + WS2812B de 8 LEDs (en vez de nRF52840, descartado por costo en la demo; el nRF52840 tiene mejor consumo en RX, pero el ESP32-C3 es más barato y fácil).
- Comunicación por ESP-NOW (y LR si hace falta distancia). Sin cables externos.
- Panel 6 V 2 W es suficiente.
- Caja de demo: transparente de acrílico o tóper (pendiente de decidir). Caja final: por decidir, con tapa de policarbonato si se busca resistir granizo.

## 8. Puntos de atención técnica

- Interruptor de bajo lado con IRLZ44N: puede dejar un leve brillo o comportamiento extraño de la tira cuando está apagada, porque la línea de datos alimenta por las protecciones internas. Para la demo se acepta; para producción valorar otro esquema.
- El boost consume algo en reposo; en producción se corta con un MOSFET.
- Revisar que el TP4056 con protección no limite la carga del boost de forma inesperada.
- Los precios son aproximados y varían. El usuario debe cotizar Syscom por teléfono.
- No hay información confirmada de disponibilidad en México para algunos módulos; los links citados son de Mercado Libre y uelectronics.

## 9. Lo que no se debe hacer sin confirmar

- No compres ni pagues nada: el usuario decide y compra.
- No cambies la hoja de costos sin leerla primero (la revisión actual puede ser distinta).
- No publiques nada nuevo para el público sin permiso.
