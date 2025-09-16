# HTML and Arduino Project

This project contains an HTML UI and two Arduino sketches used for controlling and communicating with an Arduino-based MCU.

Repository structure

- `index.html` — Simple web UI for interacting with the Arduino (served locally or opened in a browser).
- `arduinoCode/arduinoCode.ino` — Main Arduino sketch for the project.
- `modeMcu/modeMcu.ino` — Alternate Arduino sketch (mode MCU) for different behaviour or testing.

Overview

This repository provides a lightweight front-end (`index.html`) and two Arduino sketches. The web UI can be used to send/receive commands if you pair it with a suitable serial-to-web bridge (e.g., Web Serial API or a small local server that proxies serial over WebSockets).

Prerequisites

- Arduino IDE (or PlatformIO) for compiling and uploading `.ino` sketches.
- A supported Arduino board (e.g., Arduino Uno, Nano, Leonardo, or compatible ESP boards with appropriate settings).
- A USB cable to connect your Arduino to the host machine.
- A modern browser (Chrome, Edge) that supports the Web Serial API if you plan to use a browser-serial connection.

Setup

1. Open the Arduino sketch you want to use in the Arduino IDE:
   - `arduinoCode/arduinoCode.ino` or `modeMcu/modeMcu.ino`.
2. Select the correct board and port in the Arduino IDE.
3. Click Upload to program the board.

Run the web UI

- Open `index.html` in your browser by double-clicking the file or by serving the folder from a simple HTTP server (recommended for Web APIs).

  Example (Python 3):

  ```powershell
  cd "c:\Users\Vinay Verma\Desktop\arm\htmlandArduino"
  python -m http.server 8000
  ```

  Then open `http://localhost:8000` in your browser.

Wiring

- Connect the Arduino to your PC via USB.
- If your project uses external sensors or actuators, follow the wiring instructions inside the specific `.ino` file comments (check `arduinoCode.ino` and `modeMcu.ino` for pin mappings).

Troubleshooting

- If upload fails, verify the board and port settings in the Arduino IDE.
- If the web UI cannot talk to the board directly, consider using a serial bridge tool or ensure your browser supports the Web Serial API and you served the files over HTTP.

Contributing

- Feel free to open issues or submit pull requests to improve the README, sketches, or add features.

License

- This project is provided under the MIT license unless otherwise specified in the individual files.
