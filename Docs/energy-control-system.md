# Control Efforts — Existing Roaster Control Architecture

Two independent PID control paths run at **1 kHz** (1 ms hardware timer ISR). Only the Blower Limiter → Air Controller is a true cascade.

Overarching system-level view (recirculating air loop, Bypass, and all four controllers):

![Energy Control Loop](Diagrams/Energy-control-loop.png)

---

### Path 1 — Roast Limiter: Bean Temp → Drum Blower Speed

```mermaid
graph LR
    TC_DRUM["TEMP_FRONT_BEAN_PROBE (TC01)\nThermocouple"]

    subgraph MCU1["MCU"]
        RC["Roast Curve\n_roaster->roastTemp()"]
        RSP(("Σ error\n= SP − T"))
        subgraph ROAST_PID["Roast PID Compute"]
            RP["P = Kp × error\nKp = 500000"]
            RI["I = Ki × ΣError\nKi = 500"]
            RSUM(("Σ P+I"))
        end
    end

    VFD["BLDC Drum Blower\nMotor"]

    TC_DRUM -->|measured temp| RSP
    RC --> RSP
    RSP --> RP & RI
    RP --> RSUM
    RI --> RSUM
    RSUM --> VFD
```

---

### Path 2 — Blower Limiter → Air Controller: Inlet Temp → Air Heater PWM

```mermaid
graph LR
    TC_INLET["TEMP_BLWR_INLT (TC04)\nThermocouple"]
    TC_OUT["TEMP_HEATER_OUT (TC03)\nThermocouple"]

    subgraph MCU2["MCU"]
        subgraph BLOWER["Blower Limiter"]
            BSP_CMD["App Setpoint °C\n(Cmd::SET_HEAT_TEMP)"]
            BERR(("Σ error\n= SP − T"))
            BPID["PID Compute\nKp = 10000, Ki = 50, Kd = 10000"]
            CLAMP["Clamp\nPID output → [minTemp, maxTemp]"]
        end

        subgraph AIR["Air Controller"]
            SP["Setpoint °C\n← Blower Limiter output"]
            ERR(("Σ error\n= SP − T"))
            APID["PID Compute\nKp = 4000, Ki = 50, Kd = 0–3000 (model-dep.)\nD filtered via DeltaAverage · I has anti-windup"]
            POST["Piecewise Scale + Clamp\nT > maxTemp + 50 °F → 0 (I reset)\nelse → scale to duty range, clamp to max duty"]
        end
    end

    HEATER["Heater SSR\n200-240VAC"]
    INLET["Inlet\n(downstream airflow)"]

    BSP_CMD --> BERR
    TC_INLET -->|measured temp| BERR
    BERR --> BPID --> CLAMP
    CLAMP -->|"TEMP_HEATER_OUT_TARGET (AirSP)"| SP

    SP --> ERR
    TC_OUT -->|measured temp| ERR
    ERR --> APID --> POST --> HEATER
    HEATER -->|heats outlet air| TC_OUT
    TC_OUT --> INLET
    INLET -->|TEMP_BLWR_INLT| TC_INLET
```

#### Path 2a — Blower Limiter (standalone)

```mermaid
graph LR
    TC_INLET["TEMP_BLWR_INLT (TC04)\nThermocouple"]

    subgraph BLOWER["Blower Limiter"]
        BSP_CMD["App Setpoint °C\n(Cmd::SET_HEAT_TEMP)"]
        BERR(("Σ error\n= SP − T"))
        subgraph BLWR_PID["Blower PID Compute"]
            BP["P = Kp × error\nKp = 10000"]
            BD["D = Kd × dError/dt\nKd = 10000"]
            BI["I = Ki × ΣError\nKi = 50"]
            BSUM(("Σ P+I+D"))
        end
        CLAMP["Clamp\nPID output → [minTemp, maxTemp]"]
    end

    OUT(["TEMP_HEATER_OUT_TARGET (AirSP)"])

    BSP_CMD --> BERR
    TC_INLET -->|measured temp| BERR
    BERR --> BP & BD & BI
    BP --> BSUM
    BD --> BSUM
    BI --> BSUM
    BSUM --> CLAMP
    CLAMP --> OUT
```

#### Path 2b — Air Controller (standalone)

```mermaid
graph LR
    IN(["TEMP_HEATER_OUT_TARGET (AirSP)"])
    TC_OUT["TEMP_HEATER_OUT (TC03)\nThermocouple"]

    subgraph AIR["Air Controller"]
        SP["Setpoint °C"]
        ERR(("Σ error\n= SP − T"))
        subgraph AIR_PID["Air PID Compute"]
            P["P = Kp × error\nKp = 4000"]
            DA["DeltaAverage Filter\nfiltered dError/dt"]
            D["D = Kd × dError/dt\nKd = 0–3000 model-dep."]
            I["I = Ki × ΣError\nKi = 50\n+ anti-windup"]
            SUM2(("Σ P+I+D"))
        end
        CUTOFF{"T > maxTemp\n+ 50 °F cutoff?"}
        SCALE["Scale to\nduty cycle range"]
        MAXDC["Max duty cycle\nlimit"]
        SWPWM["Software PWM\n0–1000 counts / 1 ms period"]
    end

    SSR["Solid State Relay\n200-240VAC"]
    HEATER["Air Heating Element"]

    IN --> SP
    SP --> ERR
    TC_OUT -->|measured temp| ERR
    ERR --> P --> SUM2
    ERR --> DA --> D --> SUM2
    ERR --> I --> SUM2
    SUM2 --> CUTOFF
    CUTOFF -->|"Yes → PWM = 0, I reset"| SWPWM
    CUTOFF -->|No| SCALE --> MAXDC --> SWPWM
    SWPWM --> SSR --> HEATER
    HEATER -->|heats outlet air| TC_OUT
```

---

## Design Notes

### Shared
| Detail | Value |
|---|---|
| Update rate | 1 kHz (1 ms ISR — `main.c`) |

### Path 1 — Roast Limiter
| Detail | Value |
|---|---|
| Sensor | TEMP_FRONT_BEAN_PROBE (TC01) |
| Setpoint source | Time-based roast curve (`_roaster->roastTemp()`) |
| Kp / Ki / Kd | 500000 / 500 / 0 |
| Output | BLDC drum blower motor speed |

### Path 2 — Blower Limiter → Air Controller
| Detail | Value |
|---|---|
| Blower sensor | TEMP_BLWR_INLT (TC04) |
| Blower setpoint source | App command (`Cmd::SET_HEAT_TEMP`) |
| Blower Kp / Ki / Kd | 10000 / 50 / 10000 |
| Air sensor | TEMP_HEATER_OUT (TC03) |
| Air setpoint source | Blower Limiter PID output, clamped to `[minTemp, maxTemp]` |
| Air Kp / Ki / Kd | 4000 / 50 / 0–3000 (model-dependent) |
| Air PWM resolution | 1000 counts → 0.1% steps via software PWM |
| Overshoot cutoff | `maxTemp + 50 °F` → forces PWM = 0, resets integrator |

**Cascade** — The Blower Limiter runs its own PID against TC04 and writes the result (clamped to `[minTemp, maxTemp]`) as the Air Controller's setpoint each cycle. The two PIDs share no state.

**Derivative filtering** — `_airDeltaAverage` applies a moving-average filter to `dError/dt` before the Air Controller D term is computed, reducing noise-driven heater chatter.

**Anti-windup** — The Air Controller integrator accumulates only when the computed output is within `[0, maxDutyCycle]`, preventing wind-up during saturation.

**Overshoot protection** — If `TEMP_HEATER_OUT` exceeds `maxTemp + 50 °F`, heater PWM is forced to 0 and the integrator is reset, guarding against thermal runaway.
