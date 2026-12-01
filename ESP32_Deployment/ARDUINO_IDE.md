# PotatoIoT — Arduino IDE 2.x

Open **`PotatoIoT_ESP32/PotatoIoT_ESP32.ino`**. Keep all supporting headers in
that same sketch folder. The current sketch receives CAM JPEG frames over UART;
the camera sensor itself remains controlled by the ESP32-CAM. No PlatformIO files are used.

## Interface web locale PotatoIoT

Le S3 tente maintenant de rejoindre le Wi-Fi **40dollars** sans attendre la
connexion pour démarrer la réception caméra. Sur ce réseau, ouvrez l'adresse
annoncée dans le moniteur série : `PotatoIoT WEB connected to ...: http://.../`.
L'adresse est attribuée par votre routeur ; elle peut changer. Le téléphone ou
l'ordinateur doit être sur le même réseau. Les identifiants locaux sont dans
`PotatoIoT_ESP32/PotatoIoT_wifi_config.h`, exclu de Git. Le S3 utilise uniquement
le mode station : il ne crée plus de réseau Wi-Fi PotatoIoT.

Après téléversement de la version web sur le S3 :

1. Connectez votre téléphone ou ordinateur au Wi-Fi **40dollars**.
2. Relevez l'adresse IP du S3 dans le moniteur série à 115200 bauds.
3. Ouvrez cette adresse dans le navigateur, par exemple `http://10.59.41.106/`
   si le routeur lui attribue encore cette IP.

En cas de coupure du Wi-Fi, le S3 tente de se reconnecter au même réseau.
La page sera de nouveau accessible après reconnexion. Aucun point d'accès
de secours n'est créé.

La page affiche la dernière photo reçue de l'ESP32-CAM, les trois scores,
la classe prédite, le temps d'inférence et l'âge de l'analyse. Elle interroge
le S3 toutes les deux secondes. La caméra conserve son rythme d'environ une
photo par minute ; **Actualiser** relit le résultat disponible sans déclencher
de prise de vue. Le réseau Wi-Fi local doit être disponible ; Internet n'est pas nécessaire.
Le compte à rebours **Prochaine photo estimée** utilise un intervalle de 60 secondes
depuis la dernière analyse. Il se met à jour chaque seconde, se recale sur l'âge
fourni par le S3 et reste sur « En attente de la prochaine photo… » une fois arrivé
à zéro. Il indique la réception ou l'analyse en cours et suspend l'estimation
si la connexion est perdue. Le délai reste approximatif : le sommeil et la capture
sont gérés par la caméra, dont le firmware n'a pas été modifié.
Au démarrage, la page attend une vraie photo CAM : l'image de test intégrée
n'est jamais présentée comme une capture de la caméra.

Le modèle, son ordre de classes et le firmware de la caméra restent inchangés.
Le serveur HTTP tourne sur le cœur 0 ; réception UART et inférence restent
sur le cœur 1. Deux tampons PSRAM de 60 KiB permettent de publier puis
d'envoyer une photo sans bloquer la réception pendant le transfert HTTP.
Un identifiant de démarrage et un numéro de version associent chaque photo
à ses scores. En cas d'erreur, le dernier résultat valide reste affiché avec
un état d'erreur ou de déconnexion ; son âge continue d'avancer.

Fichiers de l'interface :

- `web/index.html` : page autonome, sans ressources externes.
- `generate_potatoiot_web_page.py` : régénère le fichier embarqué avec
  `python ESP32_Deployment/generate_potatoiot_web_page.py` depuis la racine.
- `PotatoIoT_ESP32/PotatoIoT_web_page.h` : page embarquée en flash.
- `PotatoIoT_ESP32/PotatoIoT_web_server.h` : connexion au Wi-Fi et serveur HTTP.
- `PotatoIoT_ESP32/PotatoIoT_dashboard_state.h` : publication photo/résultat.
- `backups/PotatoIoT_ESP32_uart_only.ino` : sauvegarde du sketch avant le web.

WiFi et WebServer sont fournis par le cœur Arduino ESP32 : aucune nouvelle
bibliothèque à installer. Les paramètres de carte ci-dessous restent valides.
Le journal de la compilation web est `PotatoIoT_web_build.log`.
La connexion Wi-Fi, la mémoire disponible et les photos réelles devront être
vérifiées sur la carte après téléversement ; les tests sur ordinateur ne
remplacent pas cette vérification matérielle.

Diagnostic caméra dans le moniteur série : `received_bytes=0` signifie
qu'aucun octet UART n'a été lu depuis le démarrage. Si ce compteur augmente
sans photo reconnue, vérifier le protocole et la vitesse de transmission.
Les messages CRC, JPEG ou timeout indiquent une trame reçue puis rejetée.
Le flash de la caméra ne prouve pas qu'une image valide a été envoyée : son
propre journal peut signaler une capture invalide ou une photo trop volumineuse.

## Previous UART-only build

Camera-enabled build: **SUCCESS** with ESP32 core **4.0.0** and Chirale **2.0.0**.
The final firmware uses **462,141 bytes** of program storage and **25,612 bytes**
of static RAM. PSRAM buffers/arena are allocated separately at runtime. The cached
build is in `../.arduino-build/`; it has not been uploaded. Exact settings, hashes
and test status are in `PotatoIoT_camera_build_info.json`.

The fixed-image deployment was verified on the user's ESP32-S3: desktop output
bytes matched exactly, inference took 165.242 ms and the arena used 47,028 bytes.
Those observations refer to the fixed image, not to live camera accuracy.

The S3 sketch now receives the supplied ESP32-CAM protocol:

| Connection/parameter | Value |
|---|---|
| CAM TX GPIO14 | S3 RX GPIO18 |
| S3 TX GPIO17 | CAM RX GPIO13 (optional; no ACK is sent) |
| Ground | Common GND, UART logic 3.3 V |
| UART | UART1, 460800 baud, 8N1 |
| Signature | `AA 55 C3 3C` |
| Header after signature | Sequence uint32 LE, JPEG length uint32 LE |
| Payload | JPEG, maximum 61,440 bytes |
| Trailer | JPEG CRC32 uint32 LE, polynomial 0xEDB88320, initial/final XOR 0xFFFFFFFF |
| Expected photo | 320x240, JPEG, approximately once per minute |

Keep the CAM firmware and wiring unchanged. The S3 enables an RX pull-up while
the CAM sleeps. It allocates a 60 KiB JPEG buffer and a 230,400-byte RGB buffer
in PSRAM in addition to the inference arena. It validates lengths and CRC before
bounded JPEG decode, and rejects images with dimensions other than 320x240.
Incomplete packets expire after two seconds without bytes or five seconds total.
The parser then searches for the next signature.

At startup, the original fixed test still runs once, then the sketch listens for
CAM frames. Lowercase `r` repeats the fixed test when reception is idle; it no
longer repeats every ten seconds. Camera results are labeled `PotatoIoT CAM` and
do not claim a known ground truth or desktop match. An idle status appears every
15 seconds. Wait at least one CAM wake-up cycle before diagnosing missing photos.

Resize uses TensorFlow's half-pixel bilinear coordinates, RGB channel order,
division by 255, the model's actual input scale/zero point, ties-to-even rounding
and INT8 clipping. Shared C++ tests match TensorFlow exactly on the 11 tested
decoded-RGB cases. This does not guarantee identical decoded RGB across different
JPEG implementations. The firmware uses Espressif's bounded decoder with RGB888,
no decoder downscaling and no channel swap. See the [Espressif JPEG component](https://github.com/espressif/idf-extra-components/tree/master/esp_jpeg).

The pre-UART sketch is saved at `backups/PotatoIoT_ESP32_fixed_image.ino`.
`PotatoIoT_camera_host_tests.json` contains parser/preprocessing verification.
`PotatoIoT_camera_build.log` records the camera-enabled build. The historical
Step 2 build information below refers to the earlier fixed-image version.

To run the host checks again from `TinyML` (requires the installed host `g++`):
` .\.venv\Scripts\python.exe ESP32_Deployment/tests/test_potatoiot_camera.py `.

**Local build: SUCCESS**, using Arduino IDE's bundled Arduino CLI 1.5.1,
ESP32 core 3.3.12 and Chirale_TensorFLowLite 2.0.0. Program storage is
439,140 bytes; static RAM is 24,752 bytes. The runtime arena is allocated
separately. See `PotatoIoT_build.log` and `PotatoIoT_build_info.json`.
No upload was performed; device prediction and timing are pending.

## Install the board package and library

1. In Arduino IDE **File > Preferences > Additional boards manager URLs**, add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json` if absent.
2. In **Tools > Board > Boards Manager**, install **esp32 by Espressif Systems**,
   version **4.0.0**, which is currently installed on this computer. The older
   fixed-image build below used 3.3.12; no downgrade is required for this update.
3. In **Sketch > Include Library > Manage Libraries**, search for
   **Chirale_TensorFLowLite**, select **2.0.0**, and install it. It is already
   installed on this computer by this step. The header name is
   `Chirale_TensorFlowLite.h`. ArduTFLite and the old Arduino_TensorFlowLite
   library are not needed for this sketch.

The [library's metadata](https://github.com/spaziochirale/Chirale_TensorFlowLite/blob/main/library.properties)
declares ESP32 support. The [maintainer's compatibility list](https://github.com/spaziochirale/Chirale_TensorFlowLite#compatibility)
includes Arduino Nano ESP32; other boards require testing. A local compile checks
this sketch against ESP32-S3 and core 3.3.12; device execution is a separate check.

## Exact Tools settings

For **ESP32-S3-N16R8**, use:

| Arduino IDE setting | Value |
|---|---|
| Board | esp32 > ESP32S3 Dev Module |
| CPU Frequency | 240MHz (WiFi) |
| Flash Mode | QIO 80MHz |
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB Mode | Hardware CDC and JTAG |
| USB CDC On Boot | Enabled |
| Upload Mode | UART0 / Hardware CDC |
| USB DFU On Boot | Disabled |
| USB Firmware MSC On Boot | Disabled |
| Upload Speed | 115200 |
| Core Debug Level | None |
| Arduino Runs On | Core 1 |
| Events Run On | Core 1 |
| Erase All Flash Before Sketch Upload | Disabled |
| Port | The board's actual USB serial COM port |

These USB settings assume the board's **native ESP32-S3 USB connector**.
If using a separate USB-to-UART connector instead, set **USB CDC On Boot to
Disabled** so `Serial` uses UART0, select that connector's COM port, and Verify
again before uploading. Do not select OPI flash: N16R8 uses QIO flash and OPI
PSRAM. Espressif documents the [Tools options](https://docs.espressif.com/projects/arduino-esp32/en/latest/guides/tools_menu.html).

## Verify, upload and view the result

1. Open `PotatoIoT_ESP32/PotatoIoT_ESP32.ino` in Arduino IDE.
2. Apply the settings above and click **Verify** (check mark).
3. Connect the board through a data-capable USB cable and select its port.
4. Click **Upload** (right arrow).
5. Open **Tools > Serial Monitor**, select **115200 baud**, and press RESET if
   needed. Wait for CAM frames; send lowercase **r** to repeat the fixed test.
6. If upload cannot enter download mode, hold BOOT, press and release RESET,
   release BOOT, then retry Upload. Re-select the port if USB reconnects.

The first Verify can take several minutes while Arduino scans and compiles the
TensorFlow Lite Micro library and the ESP32 core. Subsequent builds reuse cached
objects. Leave Verify running unless it reports an error.

This task does not upload or erase your board automatically.

## Fixed image and desktop reference

`export_potatoiot_test_image.py` selects the **first test entry** in the frozen
manifest before inference. It verifies the image, model and split checksums and
checks that the image's duplicate group is absent from training/validation.

The actual class order comes from `V2/artifacts/split_manifest.json`:

| Index | Training label |
|---|---|
| 0 | Healthy |
| 1 | Early_Blight |
| 2 | Late_Blight |

Selected image:
`dataset/Healthy/0be9d721-82f5-42c3-b535-7494afe01dbe___RS_HL 1814.JPG`.
It is genuinely held out, with ground-truth class **Healthy**.

Desktop INT8 reference, computed with TensorFlow 2.16.2's reference interpreter:

| Class | Raw INT8 output | Dequantized probability |
|---|---:|---:|
| Healthy | 127 | 0.99609375 |
| Early_Blight | -128 | 0 |
| Late_Blight | -128 | 0 |

The 12,288-byte input header contains exact RGB JPEG decode, TensorFlow bilinear
resize to 64×64, float32 division by 255, then
`clip(np.rint(x/scale + zero_point), -128, 127).astype(int8)`.
No random input or augmentation is used. Firmware copies these already quantized
bytes directly into the input tensor. It does not preprocess them a second time.
Probabilities are quantized scores and may not sum to exactly one.

See `PotatoIoT_test_reference.json` for image provenance, class mapping, tensor
quantization, input checksum and the desktop prediction. The original Step 1
model header is preserved; the sketch folder contains an identical local copy
so the sketch can be opened and built directly in Arduino IDE.

## Firmware behavior

The model array stays constant in flash. Only **Conv2D, DepthwiseConv2D,
FullyConnected, Mean and Softmax** are registered. A 16-byte-aligned **256 KiB**
arena is allocated in PSRAM when available, with an internal-RAM fallback.
This reservation is a starting capacity; the actual TFLM arena use is printed
after allocation and inference. Model file size is not arena size.

The sketch checks schema, INT8 types, tensor ranks, dimensions, byte lengths,
scales and zero points. Allocation or inference failures halt with a diagnostic.
Serial reports each class score and raw output, predicted and true labels,
desktop label comparison, output byte differences, Invoke-only timing,
arena usage, free internal RAM and free PSRAM. Flash/PSRAM totals are printed
at startup; expected hardware totals are 16,777,216 and 8,388,608 bytes.

`desktop class comparison: MATCH` and `output bytes: EXACT MATCH` are runtime
results, not claims made by compiling the sketch. Kernel rounding differences
can affect output bytes; compare the reported maximum difference and class.
No ESP32 prediction, timing or runtime memory measurement is claimed until the
board runs the sketch. A single image checks deployment consistency, not accuracy
across the full test set.

## Regenerate the supporting headers

From `TinyML`, with the existing Python environment:

```powershell
.\.venv\Scripts\python.exe ESP32_Deployment/export_potatoiot_test_image.py
```

This refreshes the test header and the sketch's model-header copy without
changing training sources, model weights or dataset partitions.
