# Pokémon Shiny Hunting Automation

A C++ and Arduino-based automation system for Pokémon games running on Nintendo DS hardware. The project combines computer vision, Windows API window capture, serial communication, and physical button control to automate roaming Pokémon encounters and identify shiny Pokémon.

## Features

- **Computer Vision:** Uses OpenCV to analyze captured gameplay, identify game states, and detect roaming Pokémon and shiny encounters.
- **Automated Input:** Uses an Arduino Uno R3 to interface with physical console controls and execute predefined button sequences.
- **Serial Communication:** Coordinates the PC application and Arduino firmware through a serial command protocol.
- **Position Recovery:** Uses image analysis to estimate the player's position and determine movement needed to return to the hunting route.
- **Encounter Management:** Tracks encountered roaming Pokémon and handles repel usage, encounter progression, and recovery.

## System Architecture

The system is divided into two main components: a PC application responsible for visual analysis and overall decision-making, and Arduino firmware responsible for physical input and game execution.

### PC Application — C++, OpenCV, Win32 API

The PC application captures the game window and processes gameplay images using OpenCV.

Responsibilities include:

- Locating and capturing the game window.
- Detecting game events through image analysis.
- Identifying roaming Pokémon using template matching.
- Checking encounters for shiny indicators.
- Estimating player position and calculating return directions.
- Sending commands to the Arduino over serial communication.

### Arduino Firmware — Arduino Uno R3

The Arduino controls the simulated button presses on the Nintendo DS.

Responsibilities include:

- Executing predefined game and movement sequences.
- Controlling physical button inputs.
- Managing repel usage and encounter progression.
- Responding to PC commands through serial communication.
- Recovering the player's position when normal movement detection fails.

## Communication Flow

The PC application and Arduino communicate through a serial command protocol at 9600 baud.

The Arduino primarily manages game execution and physical inputs, while the PC application handles visual analysis and decision-making.

```mermaid
sequenceDiagram
    autonumber
    participant PC as PC Application
    participant Arduino
    participant Game as Nintendo DS

    Note over PC,Arduino: Arduino begins the roamer setup sequence

    Arduino->>Game: Execute setup and movement
    Arduino->>PC: INTERRUPT
    Note over PC: Begin monitoring captured game window

    loop Monitor for game events
        PC->>PC: Capture window and detect interrupt

        alt Repel expiration detected
            PC->>Arduino: REPEL
            Arduino->>Arduino: Increment repel counter

            alt Repel limit reached
                Arduino->>PC: END_INTERRUPT
                Arduino->>Game: Reset DS
            else Repel still available
                Arduino->>Game: Reapply Repel
                Arduino->>PC: GET_DIST
                PC->>PC: Calculate return direction and tile
                PC->>Arduino: FORWARD_<tile> / BACKWARD_<tile>
                Arduino->>Game: Execute return movement
                Arduino->>PC: RESTART_INTERRUPT
            end

        else Wild roamer encounter detected
            PC->>Arduino: ENCOUNTER
            Arduino->>Game: Wait for encounter screen
            Arduino->>PC: START_DETECTION

            PC->>PC: Capture fresh frame
            PC->>PC: Identify roamer and check shiny status
            PC->>Arduino: RAIKOU_SHINY / ENTEI_NORMAL

            alt Shiny confirmed
                Arduino->>Game: Turn on LED
                Arduino->>PC: SHINY_FOUND
                Note over Arduino,PC: Automation stops
            else No shiny
                Arduino->>Arduino: Update encountered species

                alt Detection timed out or both species seen
                    Arduino->>PC: END_INTERRUPT
                    Arduino->>Game: Reset DS
                else Continue hunting
                    Arduino->>Game: Knock out roamer
                    Arduino->>PC: GET_DIST
                    PC->>PC: Calculate return direction and tile
                    PC->>Arduino: FORWARD_<tile> / BACKWARD_<tile>

                    alt Lost position (tile = -1)
                        Arduino->>Game: Execute lost-position recovery
                    else Position identified
                        Arduino->>Game: Execute return movement
                    end

                    Arduino->>PC: RESTART_INTERRUPT
                end
            end
        end
    end
```

## Technologies

| Technology | Purpose |
|---|---|
| C++ | PC-side application and image processing |
| OpenCV | Image analysis, template matching, and game-state detection |
| Win32 API | Window enumeration and screen capture |
| Arduino C++ | Firmware and physical button control |
| Arduino Uno R3 | Hardware interface |
| Serial Communication | PC-to-Arduino command exchange |
| CMake | PC application build configuration |

## Project Structure

```text
shiny_roamer/
├── Detection/
│   ├── Detection.cpp
│   └── Detection.h
├── SerialHandler/
│   ├── SerialHandler.cpp
│   └── SerialHandler.h
├── WindowHandler/
│   ├── WindowHandler.cpp
│   └── WindowHandler.h
├── serial_arduino/
│   ├── serial_arduino.ino
│   ├── Detection.cpp
│   ├── Detection.h
│   ├── GameSequence.cpp
│   ├── GameSequence.h
│   ├── InputController.cpp
│   └── InputController.h
├── main.cpp
└── CMakeLists.txt
```

## Hardware Setup

The project uses an Arduino Uno R3 connected to a physical button interface for controlling the Nintendo DS.

**Hardware components:**
- Arduino Uno R3
- Nintendo DS
- Physical button interface connected to the Arduino
- PC with the game window available for capture

<!-- Add a photograph of the Arduino and physical button interface here. -->

## Demonstration

<!-- Add a link to a demonstration video here. -->

Demonstration video coming soon! Will show:
1. The game window and Arduino hardware.
2. The PC detecting a roaming Pokémon encounter.
3. The Arduino executing the corresponding button sequence.
4. The PC identifying the Pokémon and returning its shiny-status decision.

This is a clip of the bot finding and detecting a shiny roamer! Enjoy!
https://github.com/user-attachments/assets/4e5cbf27-130f-4b42-beae-722ae1b029f4

## Building and Running

### PC Application

The PC application uses CMake and requires OpenCV.

<!-- Add your CMake configuration and build instructions here. -->

### Arduino Firmware

The Arduino firmware is located in `serial_arduino/serial_arduino.ino`.

<!-- Add Arduino IDE setup instructions, board selection, and upload steps here. -->

## Future Improvements

- Improve serial communication reliability and error handling.
- Expand automated testing for image detection.
- Improve recovery behavior when the player's position cannot be identified.
- Refine the separation of application state management and event handling.
