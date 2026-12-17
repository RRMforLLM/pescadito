# Pescadito de Luz

Un pescado dibujado con unas 47 luces solares RGB en el Cerro del Pescadito, en Chihuahua. La gente paga por elegir su color o patrón y lo recaudado se destina a reforestación.

- [CONTEXTO.md](CONTEXTO.md): diseño técnico, decisiones y pendientes.
- [PROYECTO.pdf](PROYECTO.pdf): plan original por fases.
- [docs/PARTES.md](docs/PARTES.md): qué hay comprado y qué falta.
- [docs/PRUEBAS.md](docs/PRUEBAS.md): pruebas por aprobar antes de comprar las 47 luces.

## Qué hace el código hoy

- **Central** (ESP32 DevKitC 32U): crea su propia red WiFi con una página para elegir patrón, color y brillo. Manda los 47 colores 20 veces por segundo y alterna modo normal y largo alcance (LR) cada segundo.
- **Luz** (ESP32-C3 SuperMini): muestra su color en la tira, mide la calidad de la señal y la reporta a la central cada 2 segundos. Sin señal, conserva el último color.

Todavía no hay número por luz (en la caja todas usan el primer color), lectura de batería, horario ni pagos.

## Controlar las luces

1. Conecta el celular al WiFi **Pescadito**, clave `pescadito47`. Dirá que no tiene internet: es normal, quédate conectado.
2. Abre `http://192.168.4.1`. Si no carga, apaga los datos móviles.

La clave es solo para la demo, porque este repositorio es público.

Sin celular: abre el monitor de `central` y escribe un patrón (`onda`) o un color (`rojo`) y Enter.

## Programas

| Programa | Para qué |
|---|---|
| `central` | DevKitC |
| `light` | C3 en la caja: tira en GPIO10 y MOSFET en GPIO3 |
| `light_bench` | C3 en la protoboard chica: tira en GPIO0. Cada LED representa una parte distinta del pescado |
| `strip_test` | Solo prueba la tira, sin radio |

## Cargar el programa

Necesitas VS Code con la extensión PlatformIO IDE y un cable USB **de datos**. Usa solo USB, sin batería ni panel.

1. Abre esta carpeta en VS Code.
2. Atornilla la antena a su cable y conéctalo al DevKitC **antes** de darle corriente.
3. Conecta **solo el DevKitC**. En el panel de PlatformIO elige `central` → **Upload**.
4. Desconéctalo, conecta **solo el C3** y elige `light` → **Upload**. Repite con cada luz.

Conectar una placa a la vez evita cargar el programa en la equivocada.

Si el C3 no aparece o falla la carga: mantén presionado **BOOT**, presiona y suelta **RESET**, suelta **BOOT** y vuelve a intentar. Al terminar, presiona **RESET**.

## Probar en la mesa

Conecta ambas placas y abre **Monitor** en `central`. Cada luz imprime dos líneas cada 2 segundos, por ejemplo:

```
segundos,luz,modo,recibidos,esperados,perdida_%,rssi_dbm
12,A1B2C3,normal,20,20,0,-41
12,A1B2C3,LR,20,20,0,-42
```

`luz` es el final de la MAC de la placa. En `rssi_dbm`, más cerca de 0 es mejor señal: -40 es excelente y -90 es muy débil.

El LED azul del C3 muestra lo mismo sin computadora:

| LED | Significado |
|---|---|
| Fijo | Los dos modos llegan bien (10% de pérdida o menos) |
| Parpadeo | Solo un modo llega bien |
| Destello corto cada 2 s | Ninguno llega bien |
| Apagado por completo | No tiene corriente o falló el radio |

## Prueba de alcance

Objetivo: saber si la central puede estar en una casa o tiene que ir en el cerro.

1. Deja la central fija, en alto y con vista despejada, conectada a una laptop con el monitor abierto. La sesión se guarda sola en un archivo `platformio-device-monitor-*.log`.
2. Conecta el C3 a una batería USB y aléjate. Algunas se apagan solas porque el C3 gasta muy poco: revisa que el LED siga encendido.
3. Detente unos 20 segundos en cada punto. Anota la hora y la ubicación en el celular.
4. Sigue hasta que el LED solo dé destellos cortos. Después cruza tus horas con las del archivo.

Haz la prueba también con el C3 a la altura y en la posición que tendrá la caja. El cuerpo, el suelo y los árboles quitan mucho alcance.

Si la central deja de recibir reportes pero el LED sigue fijo o parpadeando, la luz sí escucha: lo que no llega es su respuesta. Para controlar las luces, lo que cuenta es el LED.

## Estructura

| Ruta | Contenido |
|---|---|
| `src/central/`, `src/light/` | Un programa por tipo de placa |
| `lib/pescadito/` | Formato de mensajes, estadísticas y radio, compartidos |
| `test/` | Pruebas que corren en la computadora: `pio test -e native` |

Si cambia `protocol.h`, hay que volver a cargar **todas** las placas.

## Pendiente del radio

- Las luces transmiten a 8.5 dBm a propósito. A potencia máxima, la central no recibió ninguna respuesta del C3 SuperMini; a 8.5 dBm llegaron todas. Esto no afecta qué tan lejos escuchan a la central.
- Los mensajes no van firmados: cualquiera con un ESP32 cerca podría mandar colores. Hay que resolverlo antes de instalar en público.
- Al conectar la central a un WiFi, las luces tendrán que usar el mismo canal que ese router.
