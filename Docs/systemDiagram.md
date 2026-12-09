# Coffee Roaster System Architecture Diagram

This document provides a visual representation of the embedded firmware system architecture for the ST-Drum coffee roaster.

## High-Level System Architecture

```mermaid
graph TB
    subgraph "STM32F4xx MCU"
        Main[main.c<br/>HAL Init]
        Kiosk[Kiosk<br/>Main Controller]
        
        Main --> Kiosk
    end
    
    subgraph "Core Systems"
        StateMachine[State Machine<br/>Subsystem]
        TempControl[Temperature Control<br/>Subsystem]
        MotorControl[Motor Control<br/>Subsystem]
        BeanHandling[Bean Handling<br/>Subsystem]
        SafetyMonitor[Safety & Monitoring<br/>Subsystem]
        Communication[Communication<br/>Subsystem]
        DataMgmt[Data Management<br/>Subsystem]
    end
    
    Kiosk --> StateMachine
    Kiosk --> TempControl
    Kiosk --> MotorControl
    Kiosk --> BeanHandling
    Kiosk --> SafetyMonitor
    Kiosk --> Communication
    Kiosk --> DataMgmt
    
    StateMachine --> TempControl
    StateMachine --> MotorControl
    StateMachine --> BeanHandling
    SafetyMonitor --> MotorControl
    SafetyMonitor --> TempControl
    TempControl --> MotorControl
    
    style Kiosk fill:#ff9999
    style StateMachine fill:#99ccff
    style TempControl fill:#99ff99
    style MotorControl fill:#ffcc99
    style SafetyMonitor fill:#ff99cc
    style Communication fill:#ccccff
    style DataMgmt fill:#ffff99
```

---

## Subsystem Details

### 1. State Machine Subsystem

```mermaid
graph TB
    subgraph "State Machine Subsystem"
        Kiosk[Kiosk<br/>State Manager]
        EventMgr[EventManager<br/>Event Queue]
        
        subgraph "State Machines"
            ST_RESET[ST_RESET<br/>State Machine]
            ST_STANDBY[ST_STANDBY<br/>State Machine]
            ST_INIT[ST_INITIALIZE<br/>State Machine]
            ST_READY[ST_READY<br/>State Machine]
            ST_PREHEAT[ST_PREHEAT<br/>State Machine]
            ST_ROAST[ST_ROAST<br/>State Machine]
            ST_COOL[ST_COOL<br/>State Machine]
            ST_PURGE[ST_PURGE<br/>State Machine]
        end
        
        Kiosk --> EventMgr
        EventMgr --> ST_RESET
        EventMgr --> ST_STANDBY
        EventMgr --> ST_INIT
        EventMgr --> ST_READY
        EventMgr --> ST_PREHEAT
        EventMgr --> ST_ROAST
        EventMgr --> ST_COOL
        EventMgr --> ST_PURGE
        
        ST_RESET --> ST_INIT
        ST_INIT --> ST_STANDBY
        ST_STANDBY --> ST_READY
        ST_READY --> ST_PREHEAT
        ST_PREHEAT --> ST_ROAST
        ST_ROAST --> ST_COOL
        ST_COOL --> ST_READY
        ST_COOL --> ST_PURGE
        ST_PURGE --> ST_READY
        ST_READY --> ST_STANDBY
        
        ST_ROAST --> AutoCtrl[AutoControl<br/>Roast Profile]
        ST_PREHEAT --> Roaster[Roaster<br/>Preheat Logic]
    end
    
    style Kiosk fill:#ff9999
    style EventMgr fill:#99ccff
```

### 2. Motor Control Subsystem

```mermaid
graph TB
    subgraph "Motor Control Subsystem"
        Kiosk[Kiosk<br/>Motor Coordinator]
        TIM7[TIM7<br/>50us Interrupt]
        
        subgraph "BLDC Motors"
            MainBlower[Main Blower<br/>MCT8329a Driver<br/>via I2C2]
            CoolerBlower1[Cooler Blower 1<br/>MCT8329a Driver<br/>via I2C2]
            CoolerBlower2[Cooler Blower 2<br/>MCT8329a Driver<br/>via I2C2]
            
            MainStarter[MCT8329a StateMachine<br/>Main Blower]
            CoolerStarter1[MCT8329a StateMachine<br/>Cooler 1]
            CoolerStarter2[MCT8329a StateMachine<br/>Cooler 2]
        end
        
        subgraph "Stepper Motors"
            DrumAgitator[Drum Agitator<br/>DRV8711 Driver<br/>via SPI3]
            BeanLoad[Bean Load<br/>DRV8462 Driver<br/>via SPI3]
            BeanSlide[Bean Slide<br/>DRV8462 Driver<br/>via SPI3]
            BypassStepper[Bypass Stepper<br/>DRV8462/Tic Driver<br/>via SPI3/SPI4]
            CoolingTray[Cooling Tray<br/>DRV8462 Driver<br/>via SPI4]
        end
        
        subgraph "Gate Controllers"
            BeanLoadGate[BeanLoadStepperGate]
            BeanSlideGate[BeanSlideStepperGate]
            BypassGate[HeaterBypassStepperGate]
            CoolingTrayGate[BluCoolingTray]
            DrumAgitatorGate[DrumAgitatorStepper]
        end
        
        subgraph "PWM Timers"
            TIM3[TIM3<br/>Main Blower PWM]
            TIM9[TIM9<br/>Cooler PWM]
            TIM13[TIM13<br/>Drum Agitator PWM]
        end
        
        Kiosk --> MainBlower
        Kiosk --> DrumAgitator
        Kiosk --> BeanLoad
        Kiosk --> BeanSlide
        Kiosk --> BypassStepper
        Kiosk --> CoolingTray
        Kiosk --> CoolerBlower1
        Kiosk --> CoolerBlower2
        
        TIM7 --> MainBlower
        TIM7 --> DrumAgitator
        TIM7 --> BeanLoad
        TIM7 --> BeanSlide
        TIM7 --> BypassStepper
        TIM7 --> CoolingTray
        
        MainBlower --> MainStarter
        CoolerBlower1 --> CoolerStarter1
        CoolerBlower2 --> CoolerStarter2
        
        BeanLoad --> BeanLoadGate
        BeanSlide --> BeanSlideGate
        BypassStepper --> BypassGate
        CoolingTray --> CoolingTrayGate
        DrumAgitator --> DrumAgitatorGate
        
        TIM3 --> MainBlower
        TIM9 --> CoolerBlower1
        TIM9 --> CoolerBlower2
        TIM13 --> DrumAgitator
    end
    
    style Kiosk fill:#ff9999
    style TIM7 fill:#ffcc99
    style MainBlower fill:#99ff99
    style DrumAgitator fill:#99ff99
```

### 3. Temperature Control Subsystem

```mermaid
graph TB
    subgraph "Temperature Control Subsystem"
        Kiosk[Kiosk<br/>Temperature Manager]
        
        subgraph "Temperature Sensors"
            TCBoard1[TC Board I2C1<br/>Thermocouples<br/>- Inlet TC<br/>- Bean Front TC<br/>- Heater Out TC<br/>- Bypass TC<br/>- Drum Bottom TC]
            TCBoard2[TC Board I2C3<br/>Thermocouples<br/>- Additional Sensors]
            MCP960x[MCP960x<br/>Temp Sensors<br/>via I2C]
        end
        
        subgraph "PID Controllers"
            AirController[Air Controller<br/>PID Loop]
            InletController[Inlet Controller<br/>PID Loop]
            RoastLimiter[Roast Limiter<br/>PID Loop]
            BlowerLimiter[Blower Limiter<br/>PID Loop]
        end
        
        subgraph "Heat Actuators"
            AirHeater[Air Heater<br/>SwPwm Control]
            AuxHeater[Aux Heater<br/>HwPwm TIM4]
            MainBlowerSpeed[Main Blower<br/>Speed Control]
        end
        
        subgraph "Control Logic"
            Roaster[Roaster<br/>Roast Curve<br/>Feed-Forward]
            DeltaAvg[DeltaAverage<br/>Rate Calculation]
            AutoCtrl[AutoControl<br/>Automatic Control]
        end
        
        TCBoard1 --> AirController
        TCBoard1 --> InletController
        TCBoard1 --> RoastLimiter
        TCBoard1 --> BlowerLimiter
        
        TCBoard2 --> AirController
        TCBoard2 --> InletController
        
        MCP960x --> AirController
        
        AirController --> AirHeater
        InletController --> MainBlowerSpeed
        RoastLimiter --> AuxHeater
        BlowerLimiter --> MainBlowerSpeed
        
        Roaster --> AirController
        Roaster --> InletController
        DeltaAvg --> AirController
        DeltaAvg --> InletController
        
        Kiosk --> AutoCtrl
        AutoCtrl --> AirController
        AutoCtrl --> InletController
        
        Kiosk --> Roaster
    end
    
    style Kiosk fill:#ff9999
    style AirController fill:#9999ff
    style InletController fill:#9999ff
    style RoastLimiter fill:#9999ff
    style BlowerLimiter fill:#9999ff
    style AirHeater fill:#ffcc99
    style AuxHeater fill:#ffcc99
```

### 4. Bean Handling Subsystem

```mermaid
graph TB
    subgraph "Bean Handling Subsystem"
        Kiosk[Kiosk<br/>Bean Coordinator]
        
        subgraph "Bean Gates"
            BeanLoad[BeanLoad<br/>Gate Control<br/>Stepper Motor]
            BeanDrop[BeanDrop<br/>Solenoid Valve<br/>Digital Output]
            BeanExit[BeanExit<br/>Gate Control<br/>HwPwm]
        end
        
        subgraph "Cooling System"
            CoolingTray[BluCoolingTray<br/>Tray Control<br/>DRV8462 Stepper]
            CoolerBlower1[Cooler Blower 1<br/>Airflow]
            CoolerBlower2[Cooler Blower 2<br/>Airflow]
        end
        
        subgraph "Position Sensors"
            TrayPresent[Opto: Tray Present]
            BucketPresent[Opto: Bucket Present]
            ChaffCanPresent[Opto: Chaff Can Present]
            BeanExitSensor[Bean Exit<br/>Position Sensor]
        end
        
        subgraph "BluLoader"
            BluLoaderControl[BluLoader Control<br/>Bean Loader<br/>UART7]
            BluSerial[Serial Port<br/>UART7]
        end
        
        Kiosk --> BeanLoad
        Kiosk --> BeanDrop
        Kiosk --> BeanExit
        Kiosk --> CoolingTray
        Kiosk --> BluLoaderControl
        
        BeanLoad --> TrayPresent
        BeanDrop --> BeanExitSensor
        BeanExit --> BucketPresent
        CoolingTray --> TrayPresent
        CoolingTray --> ChaffCanPresent
        
        CoolingTray --> CoolerBlower1
        CoolingTray --> CoolerBlower2
        
        BluLoaderControl --> BluSerial
    end
    
    style Kiosk fill:#ff9999
    style BeanLoad fill:#99ff99
    style BeanDrop fill:#99ff99
    style BeanExit fill:#99ff99
    style CoolingTray fill:#99ff99
```

### 5. Safety & Monitoring Subsystem

```mermaid
graph TB
    subgraph "Safety & Monitoring Subsystem"
        Kiosk[Kiosk<br/>Safety Coordinator]
        
        subgraph "Monitoring"
            SysMon[SystemMonitor<br/>Event Handling<br/>Alarm Cache]
            InterruptLog[InterruptLog<br/>ISR Monitoring]
            HealthCheck[Health Check<br/>Periodic Tests]
        end
        
        subgraph "Safety Systems"
            Interlock[Interlock<br/>Safety Interlocks<br/>- Heater Interlock<br/>- Drum Interlock<br/>- Blower Interlock]
            ErrorHandler[ErrorHandler<br/>Fault Recovery]
            Watchdog[IWDG<br/>Watchdog Timer]
        end
        
        subgraph "Self Test"
            SelfTest[SelfTest<br/>Test Framework]
            POST[POST<br/>Power-On Self Test]
            AST[AST<br/>Always Self Test]
            BIST[BIST<br/>Built-In Self Test]
        end
        
        subgraph "Event Actions"
            AlertDispatch[Alert Dispatch<br/>Warning Actions]
            FailedDispatch[Failed Dispatch<br/>Critical Actions]
            PassedDispatch[Passed Dispatch<br/>Clear Actions]
        end
        
        subgraph "Event Storage"
            AlarmCache[AlarmCache<br/>Event Storage]
            NvStore[NvStore<br/>Persistent Storage]
        end
        
        Kiosk --> SysMon
        Kiosk --> Interlock
        Kiosk --> SelfTest
        Kiosk --> ErrorHandler
        Kiosk --> Watchdog
        
        SysMon --> AlarmCache
        AlarmCache --> NvStore
        SysMon --> AlertDispatch
        SysMon --> FailedDispatch
        SysMon --> PassedDispatch
        
        AlertDispatch --> Interlock
        FailedDispatch --> Interlock
        PassedDispatch --> Interlock
        
        SelfTest --> POST
        SelfTest --> AST
        SelfTest --> BIST
        
        SysMon --> InterruptLog
        Kiosk --> HealthCheck
        HealthCheck --> SysMon
    end
    
    style Kiosk fill:#ff9999
    style SysMon fill:#99ff99
    style Interlock fill:#ff99cc
    style SelfTest fill:#ffcc99
    style ErrorHandler fill:#ff6666
```

### 6. Communication Subsystem

```mermaid
graph TB
    subgraph "Communication Subsystem"
        Kiosk[Kiosk<br/>Comm Coordinator]
        
        subgraph "UART Interfaces"
            UART_Debug[UART2<br/>Debug Serial<br/>115200 baud]
            UART_Host[UART3<br/>Host Interface<br/>115200 baud]
            UART_BLU[UART7<br/>BLU Loader<br/>9600 baud]
        end
        
        subgraph "I2C Buses"
            I2C1[I2C1 Bus<br/>TC Board 1<br/>Temperature Sensors]
            I2C2[I2C2 Bus<br/>+ I2C Multiplexer<br/>MCT8329a BLDC Drivers]
            I2C3[I2C3 Bus<br/>TC Board 2<br/>Temperature Sensors]
        end
        
        subgraph "SPI Interfaces"
            SPI1[SPI1<br/>General Purpose]
            SPI2[SPI2<br/>General Purpose]
            SPI3[SPI3<br/>Motor Drivers<br/>DRV8711, DRV8462]
            SPI4[SPI4<br/>Motor Drivers<br/>DRV8462 Rev C+]
        end
        
        subgraph "Serial Protocol"
            CmdParser[CmdParser<br/>Command Parsing]
            ResponseWriter[ResponseWriter<br/>Response Generation]
            CmdQueue[CmdQueue<br/>Command Queue]
            FifoParser[FifoParser<br/>FIFO Parsing]
        end
        
        subgraph "Modbus Protocol"
            Modbus[Modbus<br/>RTU Protocol]
            MbComms[Modbus Comms<br/>VFD Communication]
            AdComms[Adam Comms<br/>I/O Module]
            Watlow[Watlow Controller<br/>Limiter]
        end
        
        Kiosk --> UART_Debug
        Kiosk --> UART_Host
        Kiosk --> UART_BLU
        Kiosk --> I2C1
        Kiosk --> I2C2
        Kiosk --> I2C3
        Kiosk --> SPI1
        Kiosk --> SPI2
        Kiosk --> SPI3
        Kiosk --> SPI4
        
        UART_Host --> CmdParser
        CmdParser --> CmdQueue
        CmdQueue --> Kiosk
        Kiosk --> ResponseWriter
        ResponseWriter --> UART_Host
        
        UART_BLU --> FifoParser
        FifoParser --> Kiosk
        
        Kiosk --> Modbus
        Modbus --> MbComms
        Modbus --> AdComms
        Modbus --> Watlow
        
        I2C2 --> I2cMux[I2C Multiplexer<br/>Channel Selection]
    end
    
    style Kiosk fill:#ff9999
    style UART_Host fill:#ccccff
    style I2C2 fill:#ccccff
    style SPI3 fill:#ccccff
    style Modbus fill:#ccccff
```

### 7. Data Management Subsystem

```mermaid
graph TB
    subgraph "Data Management Subsystem"
        Kiosk[Kiosk<br/>Data Coordinator]
        
        subgraph "Storage"
            NvStore[NvStore Interface<br/>Non-Volatile Storage]
            FlashReg[FlashReg<br/>Flash Register<br/>Implementation]
            OTPFlash[OTP Flash<br/>One-Time Programmable]
        end
        
        subgraph "Data Logging"
            Log[Log System<br/>Roast Data Logging]
            LogItem[LogItem<br/>Individual Log Entries]
            LoggerList[LoggerList<br/>Log Collection]
        end
        
        subgraph "Configuration"
            Config[Config<br/>System Configuration]
            Options[Options<br/>User Options]
            ParamSpecs[ParamSpecs<br/>Parameter Definitions]
        end
        
        subgraph "Statistics"
            Stats[Stats<br/>Performance Statistics]
            StatsDrop[Drop Statistics]
            StatsRoast[Roast Statistics]
            StatsBlower[Blower Statistics]
        end
        
        subgraph "Version & Info"
            Version[Version<br/>Firmware Version]
            BoardRev[BoardRev<br/>Board Revision]
            Sr1BoardRev[Sr1BoardRev<br/>SR1 Board Revision]
        end
        
        Kiosk --> NvStore
        NvStore --> FlashReg
        FlashReg --> OTPFlash
        
        Kiosk --> Log
        Log --> LogItem
        Log --> LoggerList
        
        Kiosk --> Config
        Kiosk --> Options
        Config --> ParamSpecs
        
        Kiosk --> Stats
        Stats --> StatsDrop
        Stats --> StatsRoast
        Stats --> StatsBlower
        
        Kiosk --> Version
        Kiosk --> BoardRev
        Kiosk --> Sr1BoardRev
        
        Log --> NvStore
        Stats --> NvStore
        Options --> NvStore
        Config --> NvStore
    end
    
    style Kiosk fill:#ff9999
    style NvStore fill:#ffff99
    style Log fill:#99ffff
    style Config fill:#ffcc99
    style Stats fill:#cc99ff
```

---

## System Component Relationships

### Control Flow
1. **Main Loop**: `main.c` initializes HAL, creates `Kiosk`, and calls `kiosk->run()`
2. **State Machine**: `Kiosk` manages state transitions through sub-state machines
3. **Control Loop**: PID controllers read temperature sensors and adjust heaters/PWM
4. **Motor Control**: Stepper and BLDC motors controlled via SPI/I2C drivers
5. **Safety**: SystemMonitor watches for failures and triggers interlocks

### Communication Flow
- **Host Interface**: UART3 receives commands via `CmdParser`, processes in `Kiosk`, responds via `ResponseWriter`
- **I2C**: Temperature sensors, I2C multiplexer for motor drivers
- **SPI**: Direct communication with motor driver chips (DRV8711, DRV8462, MCT8329a)
- **Modbus**: Communication with VFDs and Watlow controllers

### Data Flow
- **Roast Curves**: Stored in `Roaster`, used by PID controllers for feed-forward
- **Events**: SystemMonitor tracks events, stores in NvStore, triggers actions
- **Logging**: Roast data logged to `Log` system, can be downloaded via serial

## Key Subsystems

### Motor Control Subsystem
- **BLDC Motors**: Main Blower, Cooler Blowers (MCT8329a drivers via I2C)
- **Stepper Motors**: Drum Agitator (DRV8711), Bean Load/Slide, Bypass, Cooling Tray (DRV8462)
- **Control**: Hardware PWM (TIM2, TIM3, TIM4, TIM9, TIM13) and software PWM
- **Interrupts**: TIM7 provides 50us motor control interrupt

### Temperature Control Subsystem
- **Sensors**: Multiple thermocouple boards (I2C1, I2C3), MCP960x sensors
- **Controllers**: PID loops for Air, Inlet, Roast Limiter, Blower Limiter
- **Actuators**: Air Heater (SwPwm), Aux Heater (HwPwm), Main Blower speed

### Safety Subsystem
- **SystemMonitor**: Monitors events, manages alarm cache, dispatches actions
- **Interlock**: Safety interlocks for heaters, drum, blowers
- **SelfTest**: POST (Power-On Self Test), AST (Always Self Test), BIST (Built-In Self Test)

### Bean Handling Subsystem
- **BeanLoad**: Stepper gate for loading beans into drum
- **BeanDrop**: Valve/solenoid for dropping beans from drum
- **BeanExit**: Gate for exiting beans from cooler
- **CoolingTray**: Stepper-controlled cooling tray

## State Machine Flow

```mermaid
stateDiagram-v2
    [*] --> ST_RESET
    ST_RESET --> ST_INITIALIZE
    ST_INITIALIZE --> ST_STANDBY
    ST_STANDBY --> ST_READY
    ST_READY --> ST_PREHEAT
    ST_PREHEAT --> ST_ROAST
    ST_ROAST --> ST_COOL
    ST_COOL --> ST_READY
    ST_COOL --> ST_PURGE
    ST_PURGE --> ST_READY
    ST_READY --> ST_STANDBY
    ST_READY --> ST_PREHEAT
    Any State --> ST_ERROR: Critical Failure
```

## Hardware Interfaces Summary

| Interface | Purpose | Components |
|-----------|---------|------------|
| UART2 | Debug Serial | Debug output, logging |
| UART3 | Host Serial | Command/Response interface |
| UART7 | BLU Loader | Bean loader communication |
| I2C1 | Temperature Sensors | TC Board 1 |
| I2C2 | Motor Drivers | I2C Multiplexer → MCT8329a BLDC drivers |
| I2C3 | Temperature Sensors | TC Board 2 |
| SPI1 | General Purpose | Reserved |
| SPI2 | General Purpose | Reserved |
| SPI3 | Motor Drivers | DRV8711, DRV8462 stepper drivers |
| SPI4 | Motor Drivers | DRV8462 stepper drivers (Board Rev C+) |
| TIM2 | PWM Output | General purpose PWM |
| TIM3 | PWM Output | Main Blower PWM |
| TIM4 | PWM Output | Heater PWM |
| TIM6 | System Timer | 1ms system tick |
| TIM7 | Motor Control | 50us motor step interrupt |
| TIM8 | Encoder | Bypass encoder |
| TIM9 | PWM Output | Cooler blower PWM |
| TIM12 | Input Capture | Cooler blower tachometer |
| TIM13 | PWM Output | Drum agitator PWM |

## Notes

- System uses FreeRTOS for task management (referenced in Middlewares)
- Watchdog timer (IWDG) for system reliability
- Non-volatile storage (FlashReg) for persistent configuration and alarm states
- Event-driven architecture with ring buffers for message passing
- Multiple board revisions supported (SR1, AIO, Control Board)
