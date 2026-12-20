# NIZHAN — Intelligent Motorcycle Safety, Diagnostics and Incident Recording System

**NIZHAN** is a retrofit motorcycle safety system designed to detect possible crashes, verify them using multiple signals, give the rider time to cancel a false alert, send an emergency SMS with GPS location, and preserve incident data. It also monitors selected vehicle-condition parameters.

This repository contains the **software foundation and simulator** for the system. The physical ESP32-S3 prototype is documented separately in the project submission and has undergone bench testing. The Node.js simulator in this repository sends telemetry to the backend using the HTTP contract intended for future ESP32 firmware integration. Do not confuse simulator-generated alerts with real SMS delivery from the physical prototype.

> **Current validation status:** The physical prototype has demonstrated a 3.14 g impact detection, a 10-second countdown, and an SOS SMS containing a GPS location link during bench testing. On-vehicle validation has not yet been completed.

## Contents

- [Problem and motivation](#problem-and-motivation)
- [Solution overview](#solution-overview)
- [System architecture](#system-architecture)
- [Hardware prototype](#hardware-prototype)
- [Software stack](#software-stack)
- [How it works](#how-it-works)
- [Prototype results and testing](#prototype-results-and-testing)
- [Cost and bill of materials](#cost-and-bill-of-materials)
- [Setup and installation](#setup-and-installation)
- [Run the software system](#run-the-software-system)
- [Demo scenarios](#demo-scenarios)
- [API and real-time events](#api-and-real-time-events)
- [Evidence integrity](#evidence-integrity)
- [Known limitations and future work](#known-limitations-and-future-work)
- [Team](#team)
- [Demo and presentation links](#demo-and-presentation-links)
- [Project structure](#project-structure)

## Problem and motivation

When a motorcycle or scooter crashes, an injured or unconscious rider may be unable to call for help. This is especially concerning on isolated roads or at night. After an incident, the rider may also lack an objective record of the motion and location data surrounding the event.

NIZHAN is intended to address three related gaps:

1. **Post-crash response:** detect a likely crash and notify saved contacts with the rider's location without depending on the rider's phone.
2. **Incident recording:** preserve timestamped motion, location and selected condition data for later review.
3. **Vehicle-condition visibility:** monitor selected temperature, voltage and current-related parameters to help owners identify issues that may need a mechanic's attention.

### Intended users

- Motorcycle and scooter commuters.
- Delivery and gig workers who spend long hours on the road.
- Owners of older two-wheelers without accessible onboard diagnostics.
- Rental and delivery fleet operators.
- Families and emergency contacts of riders.

## Solution overview

NIZHAN combines multi-signal crash detection, GPS, independent cellular communication, rider cancellation, incident recording and vehicle-condition sensing in a retrofit unit intended for existing two-wheelers.

The intended physical workflow is:

1. Sensors continuously collect motion, GPS and selected vehicle-condition readings.
2. An impact or unusual motion event is checked against additional signals such as tilt, speed loss and post-impact movement.
3. If a crash is suspected, the rider is warned using the display and buzzer.
4. A 10-second cancellation window gives the rider an opportunity to stop a false alert.
5. If the countdown is not cancelled, the unit uses its onboard cellular connection to send an SMS containing a GPS map link to saved contacts.
6. Event data from before and during the incident are recorded on a microSD card.

The software repository provides a live dashboard, backend APIs, a telemetry simulator, accident-state handling and a local tamper-evident evidence ledger.

## System architecture

### Physical prototype path

```text
Motion / Condition Sensors + GPS
              |
              v
          ESP32-S3
              |
       Crash verification
              |
       Rider warning
       (display + buzzer)
              |
       10-second countdown
              |
       +------+------+
       |             |
    Cancel        Not cancelled
       |             |
 Resume normal       v
 monitoring      A7670C 4G LTE
                     |
                     v
             SMS with GPS link
                     |
                     v
              Saved contacts

Event data -----------------> microSD card
```

### Software repository path

```text
Node.js Telemetry Simulator
           |
           | HTTP telemetry / accident requests
           v
     Express Backend
       |         |
       |         +------> Socket.IO real-time events
       |
       +----------------> Neon PostgreSQL / Prisma
       |
       +----------------> Local evidence hash-chain ledger
                              |
                              v
                     SHA-256 verification

React + Vite Dashboard <----- Socket.IO / REST API
```

The simulator is a software test source. It does not physically read sensors or send SMS messages through an A7670C module.

## Hardware prototype

The bench prototype described in the project submission uses the following components:

| Component | Purpose | Implementation status |
|---|---|---|
| ESP32-S3 microcontroller | Main controller for sensing and response logic | Integrated in bench prototype |
| Accelerometer and gyroscope (inertial sensor) | Measure impact and motion / rotation | Integrated in bench prototype |
| GPS receiver | Obtain location for emergency messages and event records | Integrated in bench prototype |
| A7670C 4G LTE module | Send emergency SMS independently of a phone | Live SOS SMS demonstrated in bench test |
| Temperature sensor | Monitor temperature-related vehicle condition | Integrated in bench prototype |
| Current sensor | Monitor electrical current draw | Integrated in bench prototype |
| microSD card | Store timestamped incident and sensor data | Logging demonstrated |
| TFT status display | Show rider alerts and system status | Included in prototype |
| Buzzer | Provide an audible rider warning | Included in prototype |
| Cancel button | Allow the rider to cancel a suspected crash alert | Included in prototype |
| Zero-PCB build and 3D-printed enclosure | Prototype assembly and housing | Used in bench prototype |

A compact PCB, weather-sealed enclosure, motorcycle-supply voltage-spike protection and vibration-resistant mounting are planned improvements.

## Software stack

### Frontend

- React
- Vite
- Tailwind CSS
- Lucide React
- Recharts
- React Leaflet and Leaflet

### Backend

- Node.js
- Express
- Socket.IO
- Neon PostgreSQL
- Prisma
- dotenv
- CORS

### Simulator

- Node.js `fetch` client

## How it works

### Physical crash-detection concept

The current prototype setting uses an impact trigger of **3.1 g**. An impact is checked against other indicators, including tilt, speed loss and post-impact motion, rather than relying on one threshold alone.

When a crash is considered likely:

- The display and buzzer warn the rider.
- A 10-second countdown begins.
- Pressing the cancel button stops the alert and resumes monitoring.
- If the countdown is not cancelled, the A7670C cellular module sends an SMS with a GPS map link to saved contacts.
- Timestamped event data are saved to the microSD card.

### Software detector

In this repository, backend telemetry is evaluated using configurable impact, rotation, speed-drop, lean and stationary thresholds in:

```text
backend/src/config/accidentDetection.js
```

One detected signal produces a `SUSPECTED` state. At least three corroborating signals within the configured confirmation window produce a `CONFIRMED` state and start a 10-second rider countdown in the dashboard.

### Emergency APIs

- `POST /api/emergency/manual-sos` with `{ "deviceId": "BBX-SIM-001" }`
- `POST /api/emergency/sos` to persist an automatic SOS
- `POST /api/emergency/cancel` to persist a cancelled alert
- `GET /api/emergency?deviceId=BBX-SIM-001`

The repository represents the A7670C integration through `sendEmergencySOS()`. In simulator mode it logs:

```text
[A7670C SIMULATION] SOS would be sent
```

**Simulator mode does not send SMS messages or place calls.** The real SMS result described in the prototype results section was obtained from the physical bench prototype.

## Prototype results and testing

### Physical bench-test evidence

The project submission reports the following bench-test result:

| Test | Observed result | Test environment |
|---|---|---|
| Impact detection | 3.14 g impact detected | Bench test |
| Rider warning countdown | 10-second countdown ran | Bench test |
| Emergency communication | SOS SMS sent with GPS location link | Physical prototype bench test |
| Acceleration recording | Sample acceleration logs captured on the memory card, with the impact spike visible above normal vibration | Bench test |

These results demonstrate a bench prototype capability. They do **not** establish crash-detection accuracy or reliability on a moving motorcycle.

### Software test scenarios

The repository includes simulator controls and backend test requests for the following scenarios. Record the actual outcome when each test is run in your environment.

| Test scenario | Expected behaviour | Actual result |
|---|---|---|
| Normal telemetry | Dashboard receives and displays telemetry | Not recorded in this README |
| Suspected accident signal | Accident state changes to `SUSPECTED` | Not recorded in this README |
| Multiple corroborating signals | Accident state changes to `CONFIRMED` | Not recorded in this README |
| Rider cancels countdown | Alert is stored as cancelled | Not recorded in this README |
| Countdown expires | Automatic SOS workflow is triggered in the software | Not recorded in this README |
| Manual SOS | Manual emergency event is created | Not recorded in this README |
| GPS loss and restoration | Simulator changes GPS status and dashboard reflects the update | Not recorded in this README |
| Neon unavailable | Bounded in-memory telemetry and accident buffer keeps the simulator/dashboard usable | Not recorded in this README |
| Evidence verification | Evidence hash verification endpoint returns its verification result | Not recorded in this README |

### Further validation measurements

The following measurements are planned and should be added after controlled testing:

- Crash-detection sensitivity: correctly detected staged falls and impacts.
- False-trigger rate: alerts per 100 km of normal riding, including speed breakers, potholes, hard braking and parking knocks.
- Detection-to-SMS time: time from logged detection to SMS receipt under different network conditions.
- GPS location accuracy: error against known reference points.
- Record retrieval: proportion of event records recovered completely after test impacts and sudden power loss.
- Condition-sensing reliability: agreement of temperature, voltage and current readings with calibrated instruments.
- Behaviour without network: whether event recording continues and alerts are retried during cellular dropouts.

No on-road validation results, numerical sensitivity targets or false-trigger measurements are claimed at this stage.

## Cost and bill of materials

### Prototype and product cost

The following itemised estimate is taken from the project cost table.

| S.No. | Component / activity | Estimated cost (₹) |
|---:|---|---:|
| 1 | ESP32-S3 Development Board | 800 |
| 2 | MPU6050 – Accelerometer & Gyroscope | 250 |
| 3 | A7670C 4G GSM Module | 2,000 |
| 4 | GPS Module / GPS Antenna | 600 |
| 5 | Vehicle Condition Monitoring Sensors | 700 |
| 6 | Power Supply & Voltage Regulation Circuit | 700 |
| 7 | Buzzer, Push Button & Indicator LEDs | 300 |
| 8 | SIM, Connectors & Wiring | 450 |
| 9 | 3D Printed Enclosure & Mounting | 1,000 |
| 10 | Software Development & Licensing Tools | 1,500 |
| 11 | Prototype Assembly & Integration | 1,000 |
| 12 | Testing, Calibration & Validation | 1,500 |
| 13 | Miscellaneous & Contingency | 1,500 |
| | **Total stated in the image** | **₹12,000** |

> **Cost check:** The 13 listed amounts add up to **₹12,300**, whereas the image states a total of **₹12,000**. This leaves a **₹300 discrepancy**. The itemised amounts and stated total have been retained as shown; confirm the correct figure before using this estimate in a final budget or submission.

| Additional cost reference | Amount | Notes |
|---|---|---|
| Target retrofit-unit price at volume | ₹7,000–₹12,000 | Development target, not a confirmed selling price |
| Proposed validation project budget | ₹50,000 | Budget estimate, separate from the prototype cost estimate |

### Proposed validation budget

| Activity | Estimated budget (₹) |
|---|---:|
| R&D / design studies | 2,500 |
| Market research (letters of intent and rider survey) | 1,800 |
| Material studies (component evaluation) | 6,400 |
| Fabrication (proof of concept and prototype assembly) | 16,400 |
| Testing and validation | 8,200 |
| Feasibility studies | 1,600 |
| IPR / freedom-to-operate search and filing | 6,200 |
| Other itemised supporting costs | 6,900 |
| **Total** | **50,000** |

The prototype component and activity costs are itemised in the table above. The separate validation budget is retained as provided.

## Setup and installation

### Prerequisites

- Node.js 18 or later.
- A Neon PostgreSQL project (the free tier can be used).
- The Neon connection string from **Project → Connection Details**.

### Install

Run these commands from the project root.

```bash
cd backend
copy .env.example .env
# Edit .env and set DATABASE_URL to your Neon connection string.
npm install
npm run prisma:generate
npm run prisma:push

cd ../frontend
copy .env.example .env
npm install

cd ../simulator
copy .env.example .env
npm install

cd ..
npm install
```

On macOS or Linux, use `cp .env.example .env` instead of `copy`.

## Run the software system

### Start all services

From the project root:

```bash
npm start
```

The services use these local addresses:

| Service | Address |
|---|---|
| Backend | `http://localhost:4000` |
| Frontend dashboard | `http://localhost:5173` |
| Simulator control API | `http://localhost:4100` |

### Run the backend separately

```bash
cd backend
npm run dev
```

Backend: `http://localhost:4000`

### Run the frontend separately

```bash
cd frontend
npm run dev
```

Dashboard: `http://localhost:5173`

### Run the simulator separately

Keep the backend running, then:

```bash
cd simulator
npm start
```

The simulator sends telemetry every second from configured Chennai coordinates. Its control API is available at `http://localhost:4100`.

```powershell
Invoke-RestMethod -Method POST http://localhost:4100/control/start
Invoke-RestMethod -Method POST http://localhost:4100/control/stop
Invoke-RestMethod -Method POST http://localhost:4100/control/accident
Invoke-RestMethod -Method POST http://localhost:4100/control/gps-lost
Invoke-RestMethod -Method POST http://localhost:4100/control/gps-restore
Invoke-RestMethod http://localhost:4100/control/status
```

The dashboard also exposes these controls in its Demo Control panel.

When Neon is unavailable, the backend keeps a bounded in-memory telemetry and accident buffer so the simulator and real-time dashboard remain usable. Neon is used automatically when reachable again; connectivity is checked every five seconds while it is down.

## Demo scenarios

1. Start the backend, frontend and simulator.
2. Open the dashboard at `http://localhost:5173`.
3. Use **Accident** in the Demo Control panel to trigger the simulator accident flow.
4. Cancel the countdown to create a `CANCELLED` state, or allow it to expire to create an `SOS_TRIGGERED` state in the software.
5. Use **Manual SOS** to test the manual emergency workflow.
6. Open Accident History and use **Verify Evidence** to inspect the evidence verification result.

To send a one-shot simulated accident alert:

```bash
cd simulator
npm run accident
```

Remember: the simulator's SOS is logged as a simulation and does not send a real SMS.

## Test backend

### Health and status

A `503` health response is expected if Neon is unreachable.

```bash
curl http://localhost:4000/api/health
curl http://localhost:4000/api/status
```

### Post telemetry

```bash
curl -X POST http://localhost:4000/api/telemetry \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"BBX-SIM-001\",\"speed\":32.4,\"acceleration\":{\"x\":0.2,\"y\":0.1,\"z\":9.8},\"gyroscope\":{\"x\":0.4,\"y\":-0.2,\"z\":0.1},\"leanAngle\":7.5,\"temperature\":36.2,\"current\":1.8,\"gps\":{\"latitude\":12.9716,\"longitude\":77.5946,\"speed\":32.1,\"course\":90,\"status\":\"fix\"},\"networkStatus\":\"online\",\"accidentStatus\":\"normal\"}"
```

### Read telemetry

```bash
curl "http://localhost:4000/api/telemetry?deviceId=BBX-SIM-001&limit=5"
curl "http://localhost:4000/api/telemetry/latest?deviceId=BBX-SIM-001"
```

### Create and read an accident record

```bash
curl -X POST http://localhost:4000/api/accidents \
  -H "Content-Type: application/json" \
  -d "{\"deviceId\":\"BBX-SIM-001\",\"speed\":11,\"leanAngle\":54,\"severity\":\"high\",\"gps\":{\"latitude\":12.9716,\"longitude\":77.5946,\"status\":\"fix\"},\"source\":\"simulator\"}"
```

```bash
curl "http://localhost:4000/api/accidents?deviceId=BBX-SIM-001"
```

### PowerShell equivalents

```powershell
Invoke-RestMethod http://localhost:4000/api/health
Invoke-RestMethod http://localhost:4000/api/status
Invoke-RestMethod -Method POST http://localhost:4000/api/telemetry -ContentType "application/json" -Body '{"deviceId":"BBX-SIM-001","speed":32.4,"acceleration":{"x":0.2,"y":0.1,"z":9.8},"gyroscope":{"x":0.4,"y":-0.2,"z":0.1},"leanAngle":7.5,"temperature":36.2,"current":1.8,"gps":{"latitude":12.9716,"longitude":77.5946,"speed":32.1,"course":90,"status":"fix"},"networkStatus":"online","accidentStatus":"normal"}'
Invoke-RestMethod "http://localhost:4000/api/telemetry?deviceId=BBX-SIM-001&limit=5"
```

## API and real-time events

### ESP32 integration contract

The intended future ESP32 firmware can replace the simulator and send JSON requests to:

- `POST /api/telemetry`
- `POST /api/accidents`

### Socket.IO events

- `telemetry:update`
- `accident:suspected`
- `accident:confirmed`
- `accident:countdown`
- `accident:cancelled`
- `emergency:sos`
- `emergency:manual`

## Evidence integrity

When an accident is confirmed and persisted, the backend creates an allowlisted evidence snapshot, generates a deterministic SHA-256 hash, and records that hash plus minimal metadata in a local append-only JSONL hash chain:

```text
Accident
   |
   v
Evidence Snapshot
   |
   v
SHA-256 Hash
   |
   v
Append-only Hash Chain
   |
   v
Verification
```

Raw GPS coordinates, raw telemetry, personal information and emergency contact information are not written to the ledger. Detailed accident evidence remains in the existing application storage and memory fallback.

Evidence recording and verification are isolated from accident detection, the rider countdown, cancellation and SOS dispatch. Those workflows continue if the ledger is unavailable. Failed recordings are marked unavailable and retried asynchronously without blocking the accident API.

The dashboard exposes evidence verification through:

- `GET /api/accidents/:id/blockchain`
- `POST /api/accidents/:id/blockchain/verify`
- `GET /api/blockchain/status`

The current software prototype uses a **local append-only hash-chain ledger**. It is not currently an on-chain Polygon/EVM deployment. The architecture is designed to allow a future blockchain adapter.

## Known limitations and future work

### Current limitations

- The software simulator does not read physical sensors.
- Simulator SOS events do not send SMS messages or place calls.
- The physical prototype has been bench-tested; on-road validation has not yet been completed.
- Crash-detection sensitivity and false-trigger rate have not yet been measured on public roads.
- Individual component prices have not been itemised in the available cost estimate.
- The physical prototype's proposed tamper-evident logging and the software repository's local hash-chain ledger are distinct implementation details; further integration and validation are required.
- GPS reception may be temporarily unavailable in tunnels, under bridges, inside covered parking areas or other locations with poor satellite visibility. During a GPS outage, the system may be unable to provide the rider's current position; an emergency message could otherwise contain only an older location fix.

### Planned work

- Refine and calibrate the crash-verification algorithm to reduce false triggers.
- Replace the zero-PCB build with a compact PCB.
- Develop a weather-sealed enclosure and vibration-resistant mounting.
- Add protection against voltage spikes from the motorcycle power supply.
- Conduct electrical, environmental and industry-standard testing.
- Validate data integrity, encryption and tamper-evident logging.
- Conduct controlled crash/fall tests and a small on-road field evaluation.
- Improve handling of temporary GPS outages: retain the last valid GPS coordinates with their timestamp, clearly identify them as the last known location in an emergency message, and refresh the location automatically when a valid GPS fix returns.
- Evaluate short GPS-gap position estimation using inertial measurement unit (IMU) data from the accelerometer and gyroscope. Treat this as an estimate rather than a verified GPS position, and validate its drift before relying on it for emergency location reporting.
- Evaluate fleet dashboard support and over-the-air firmware updates.
- Complete prior-art and freedom-to-operate research.

## Team

**Team IBEX — Chennai Institute of Technology**

| Team member | Role / contribution |
|---|---|
| A. Darius | Team lead |Project planning, system architecture, research, prototype design, testing and performance evaluation.
| Revati S | Software & CyberSecurity Lead|Backend development, API integration, dashboard functionality, database integration and evidence integrity.
| Roshini K | Embedded Systems & Hardware Lead |ESP32-S3 integration, sensor interfacing, GPS and GSM integration, crash detection and hardware testing.
| Siddiksha Vatsalya Nacciar K | IoT & Data Intelligence Lead | IoT telemetry, sensor data collection, GPS tracking, real-time monitoring and accident data analysis. |

The project submission identifies the team members but does not provide a verified individual task breakdown. Update the contribution column with each member's actual work before final submission.

## Demo and presentation links

- **GitHub repository and source code:** [Blackbox — GitHub](https://github.com/monishakrishnamoorthy7/Blackbox)
- **Product and dashboard demo:** [Open the demo folder on Google Drive](https://drive.google.com/drive/folders/1hzz1bhG8EmnItD9HE5xpGrAAYuW1f-hp?usp=share_link)
- **Pitch presentation:** To be added, if available.
- **Live dashboard:** To be added, if a public deployment is available.

Do not leave placeholder links in a final public submission.

## Project structure

```text
bike-black-box/
├── frontend/
├── backend/
│   └── src/
│       ├── config/
│       ├── controllers/
│       ├── middleware/
│       ├── models/
│       ├── routes/
│       ├── services/
│       ├── sockets/
│       └── utils/
├── simulator/
└── README.md
```

---

**Project status:** NIZHAN has a working physical bench prototype and a software dashboard/backend/simulator foundation. The bench prototype has demonstrated impact detection and live SOS SMS with GPS location. Further controlled testing and on-vehicle validation are required before making claims about real-world crash-detection performance.
