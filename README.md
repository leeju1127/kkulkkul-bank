# Kkulkkul Bank (꿀꿀뱅크)

**A piggy bank that turns invisible savings back into something you can hold.**

When money lands in your savings account, the pig on your desk reacts with a new face, a sound and an updated balance. Kkulkkul Bank connects a real bank account to a physical piggy bank.

- **Web app:** https://leeju1127.github.io/kkulkkul-bank/
- **Course:** 2026-2 Physical Computing, Chung-Ang University
- **Team Oksuyeomcha:** Yunseo Kang, Chaea Hong, Juye Lee, Chaeeun Lim

---

## How it works

```
Bank app push alert
      │
      ▼
iPhone Shortcut ("Kkulkkul Send")   reads the balance from the alert
      │  PATCH
      ▼
Firebase Realtime Database          devices/<pig code>/now/balance
      │  GET every 2 s
      ▼
Arduino Nano ESP32                  compares the balance with the goal
      │
      ├─ 1.28" round TFT  → pig face (4 stages)
      ├─ 0.91" OLED       → balance / goal
      └─ DFPlayer Mini    → coin sound and fanfare
```

1. You put money into your savings account, and the bank app sends a deposit alert.
2. An iPhone Shortcuts automation reads the new balance from the alert.
3. The Shortcut saves the balance to Firebase under your pig's 12-character code.
4. The pig checks the server every 2 seconds over Wi-Fi.
5. When the balance goes up, it calculates how close you are to the goal and plays a reaction.

---

## Repository contents

| File | What it is |
|---|---|
| `kkulkkul_bank.ino` | Firmware for the Arduino Nano ESP32 inside the pig |
| `index.html` | **Kkulkkul Bank** web app: log in, link your pig, see the balance, put in or take out money, set a goal, link deposit alerts |
| `maker.html` | **Pig registration** page for makers: creates a new 12-character pig code and the QR sticker that goes on the bottom of the pig |

---

## Hardware

| Part | Role |
|---|---|
| Arduino Nano ESP32 | Main board, Wi-Fi |
| 1.28" round TFT (GC9A01A, 240×240, SPI) | The pig's face |
| 0.91" OLED (SSD1306, 128×32, I2C) | Balance and goal, setup messages |
| DFPlayer Mini + 3W 8Ω speaker + microSD | Sound effects |
| 470µF capacitor | Keeps the 5V supply stable |
| Breadboard, jumper wires, USB-C cable | Wiring and power |

### Wiring

| Module | Module pin | Nano ESP32 |
|---|---|---|
| Round TFT | SCL / SDA | D13 / D11 |
| | CS / DC / RST | D10 / D9 / D8 |
| | VCC / GND | 3.3V / GND |
| OLED | SDA / SCL | A4 / A5 |
| | VCC / GND | 3.3V / GND |
| DFPlayer Mini | RX | TX (D1) |
| | TX | RX (D0) |
| | BUSY | D2 |
| | VCC / GND | VBUS (5V) / GND |
| | SPK1 / SPK2 | Speaker |

The 470µF capacitor sits across the 5V rail near the DFPlayer.

---

## Firmware (`kkulkkul_bank.ino`)

### Build

1. Arduino IDE → Board Manager → install **Arduino ESP32 Boards** and select **Arduino Nano ESP32**.
2. Tools → Pin Numbering → **By Arduino pin (default)**.
3. Install these libraries from the Library Manager:
   - Adafruit GFX Library
   - Adafruit GC9A01A
   - Adafruit SSD1306
   - DFRobotDFPlayerMini
4. Upload.

### Sound files

Copy these to an `mp3` folder on the microSD card:

| File | When it plays |
|---|---|
| `mp3/0001.mp3` | Deposit at stage 1 (short "oink") |
| `mp3/0002.mp3` | Deposit at stage 2 ("oink oink!") |
| `mp3/0003.mp3` | Deposit at stage 3 (upbeat melody) |
| `mp3/0004.mp3` | Goal reached (fanfare) |

### Faces

The face is drawn from small pixel sprites, and only the eyes are redrawn when the pig blinks.

| Stage | Progress | Idle face | When money comes in |
|---|---|---|---|
| 1 | 0–30% | Sleepy eyes, "Zzz" | Eyes pop open, "O" mouth |
| 2 | 31–70% | Round eyes, small smile, blinks and eye-smiles | Big eyes, wide grin |
| 3 | 71–99% | Smiling eyes, grin, small sparkles | Star eyes, sparkles |
| Goal | 100% | Heart eyes, "100% GOAL!" | Same face, fanfare |

A reaction lasts about 4 seconds (6 seconds at the goal), then the pig goes back to its idle face.

### Wi-Fi setup (no code changes needed)

Wi-Fi names and passwords are **not** written in the code.

- If the pig has no saved Wi-Fi, or can't connect, it opens its own network named `KKULKKUL-xxxx`.
- Join it on a phone, and a setup page opens automatically (or go to `192.168.4.1`).
- Pick a Wi-Fi network, enter the password and the pig's 12-character code, and save.
- The pig connects right away without rebooting, checks the code with the server, and shows the result on the OLED (`CONNECTED / PIG OK`, `WIFI FAILED`, `CODE NOT FOUND`).
- It remembers up to 5 networks. After it connects, the setup network stays on, so you can switch to another pig or add a new network at any time.

### Serial monitor (115200 baud)

| Key | Action |
|---|---|
| `1`–`4` | Play the sound for that stage |
| `w` | Open the Wi-Fi setup page |

### Settings at the top of the file

| Setting | Default | Meaning |
|---|---|---|
| `STAGE2_FROM` / `STAGE3_FROM` | 31 / 71 | Where stages 2 and 3 start (%) |
| `VOLUME` | 25 | Sound volume (0–30) |
| `MAX_NETS` | 5 | How many Wi-Fi networks to remember |
| `PORTAL_MS` | 180000 | How long setup mode waits for input when the pig can't connect (ms) |
| `SWAP_RB` | 0 | Set to 1 if the TFT shows pink as blue |
| `DEFAULT_PIG` | | Pig code to use before one is set on the setup page |

---

## Web app (`index.html`)

A single HTML file that runs on GitHub Pages and uses Firebase Authentication and Realtime Database.

- **Log in or sign up** with email and password.
- **Link a pig** by scanning the QR sticker on its bottom (`?pig=<code>` in the URL) or typing the code. One pig belongs to one account.
- **Balance and progress:** current balance, progress toward the goal and a pig that changes mood, updated in real time.
- **Put in / Take out:** move money by hand to test the pig without a real deposit.
- **Goal:** change the savings goal.
- **Kkulkkul passbook:** the last 10 deposits and withdrawals.
- **Link deposit alerts:** choose your bank, copy your pig code and add the **Kkulkkul Send** shortcut.

## Pig registration (`maker.html`)

For makers only. Each pig needs one code.

1. Open `maker.html` and tap **Create new code** (12 lowercase letters and numbers).
2. Print the QR sticker and put it on the bottom of the pig. The QR opens the web app with that pig's code.
3. Give the code to the pig through its Wi-Fi setup page.

---

## Data structure (Firebase Realtime Database)

```
devices/
  <pig code>/
    owner: <user uid>
    now/
      balance: 10000
      goal: 10000
    log/
      20261218132600123: 10000      # yyyyMMddHHmmss(SSS) → balance after the change
users/
  <user uid>/
    pig: <pig code>
```

## Limitations

- Deposit alerts are read on iPhone only, through Shortcuts.
- If a bank changes the format of its alerts, the balance can't be read until the Shortcut is updated.
- A deposit passes through the bank, the alert, the Shortcut and the server, so the pig can take a few seconds to react.

## References

- Raghubir, P., & Srivastava, J. (2008). Monopoly money: The effect of payment coupling and form on spending behavior. *Journal of Experimental Psychology: Applied, 14*(3), 213–225.
- Bank of Korea (2025). *2024 Survey on Payment Methods and Mobile Financial Service Usage.*
