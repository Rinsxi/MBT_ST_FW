## Design proposal: Heater subsystem wrapper + diagnostics
Issue: https://github.com/bwroast/firmware/issues/53  
Date: 2026-03-02  
Owner/assignee context: `hugo-quiroz`

## Version / revision history

| Revision | Date (YYYY-MM-DD) | Author | Summary of changes |
|---|---|---|---|
| v0.1 (Draft) | 2026-03-02 | hugo-quiroz | Initial draft proposal: introduce `Heater` wrapper class composing `AcVoltage`, `HighVoltage`, and `SwPwm`; add measurement-based status (Irms/power); define initial state machine and fault/diagnostic set. |
| v0.2 (Draft) | 2026-03-06 | hugo-quiroz | Adding details of implementation and adding fuller set of tests |
| v0.3 (Draft) | 2026-03-11 | hugo-quiroz | Adding more tests and instrumentation details
| v0.4 (Draft) | 2026-03-31 | hugo-quiroz | Pruning non-applicable tests based on most recent changes.
| v1.0 |  |  | Approved baseline. |

### Problem statement (from the ticket)
The heater circuit enable state is currently inferred from digital feedback signals (relay/SSR “enabled” feedback), which is not a reliable 1:1 indicator of whether power is actually being delivered to the heater. This causes unclear behavior around:
- heater not enabling when commanded
- heater disabling unexpectedly
- heater failing to re-enable during normal operation

The proposed improvement is to use **measured power/current** to determine true heater enablement, detect anomalies, and raise flags/faults when heater failure is detected.

---

## Goals
### Primary goal
1. Improve **status reporting** (what state the heater is *actually* in vs what was commanded).
2. Improve **diagnostics** and anomaly detection (detect “commanded on but no power”, “power present when commanded off”, intermittent behavior, stuck relay/SSR, etc.).
3. **Act and inform**: provide faults/warnings to the system (and potentially user) and optionally apply safe fallback actions when heater behavior could compromise the roast.


### Secondary goals
Create a **single `Heater` class** that encapsulates and/or monitors the heater subsystem by composing existing modules:
- `AcVoltage` (sensing): provides Irms, Vrms (if available), and derived power estimates
- `HighVoltage` (relay): controls/monitors heater relay state
- `SwPwm` (SSR): modulates heater SSR (PWM / duty)
Add any API's that would help diagnose or test this feature.

This class becomes the **only interface** the rest of the system uses (instead of controlling relay/SSR/sensing independently).

## Proposed architecture

### High-level structure
Introduce a new module/class, e.g.:
- `Heater` (new): orchestrator, state machine, diagnostics, single public API

Internally it composes:
- `AcVoltage& acSense` (existing)
- `HighVoltage& hvRelay` (existing)
- `SwPwm& ssrPwm` (existing)

The rest of firmware uses only `Heater`:
- `Heater::setHeaterState`

### Key concept: commanded state vs measured state
The `Heater` class will always track two parallel notions of state:

1) **Commanded / intended state**  
Derived from: desired duty/power request, relay command, SSR command.

2) **Measured / actual state**  
Derived from: Irms (and optionally Vrms), computed/filtered power, plus consistency checks.

The “truth” for “heater is delivering heat” should be based primarily on **measured current/power**, not just digital feedback.

---

## Measurement processing (AcVoltage integration)
### Inputs we expect
From `AcVoltage` (or current-sense module):
- `Irms` (primary)
- optionally `Vrms`
- optionally instantaneous samples or cycle-based stats


### Key thresholds (configurable)
- `maxHeaterCurrent`: maximum Irms considered "heater on", anything above this to be considered heater current overcurrent.
- `minHeaterCurrent`: minimum Irms considered "heater delivering", any current below this in the on state to be considered a undercurrent.
- `_heaterZeroCurrentThreshold`: threshold to distinguish zero current from measurement noise
- `currentReadingErrorPercent`: permissible error margin in current measurement (default: 15%)


---

## Diagnostics & fault model

### Fault severity tiers
- **Info/Warning**: anomaly observed; system can continue but logs/alerts, heater attempts to recover to clear warning.
- **Critical fault**: shut down heater and potentially trigger roast abort/safety mode.

### Proposed fault conditions (initial set)

1. **Heater Stuck Open** (`HeaterStuckOpenCrit`)
    - Commanded ON (relay closed and SSR duty > 0) but `Irms < _heaterZeroCurrentThreshold` for longer than `HTR_STUCK_OFF_COUNT_THRESHOLD`.
    - Likely causes: relay not closed, SSR not switching, open circuit, blown fuse, wiring failure.
    - High severity; treated as critical fault. In Preheat state, roast is terminated. In Roast state, roast is allowed to continue but will likely fail due to undertracking.
    - Preheat Blocking and Roast Blocking.

2. **Heater Stuck Closed** (`HeaterStuckClosedCrit`)
    - Commanded OFF (relay open and duty=0) but `Irms > IRMS_OFF` longer than `HTR_STUCK_ON_COUNT_THRESHOLD`.
    - Likely causes: stuck relay, SSR shorted, wiring bypass.
    - High severity; treated as critical fault.
    - Preheat Blocking and Roast Blocking.

3. **Heater Shorted** (`HeaterShortedCrit`)
    - `Irms > maxHeaterCurrent` despite normal commanded state.
    - Indicates overcurrent or short-circuit condition.
    - Warning escalates to critical if sustained for `HTR_SHORTED_COUNT_THRESHOLD`.
    - Preheat Blocking and Roast Blocking.

4. **Heater Degraded** (`HeaterDegradedWarn`)
    - `Irms` below nominal range for commanded duty but above `_heaterZeroCurrentThreshold`; intermittent or declining performance detected.
    - Suggests internal resistance increase, partial connection loss, or sensor drift.
    - Non-Blocking

5. **Heater Unexpected State** (`HeaterUnexpectedStateWarn`)
    - Measured state does not match commanded state and no recognized fault condition applies.
    - May indicate transient anomaly or measurement noise; triggers investigation.
    - Non-Blocking
 
6. **Interlock Tripped** (`HeaterInterlockTrippedWarn`)
    - There is an interlock link open, this must be addrressed before we take action.
    - Non-Blocking

### Fault handling actions (policy)

For each fault condition, the `Heater` class applies a tiered response:

**Tier 1: Warning**
- Log fault event with measurements and commanded state
- Publish to event bus; attempt corective action on heater; increment fault counter

**Tier 2: Critical**
Once a warning persists beyond its threshold:
- Force SSR duty = 0 and open relay
- Continue corrective action attempts
- Publish critical fault and signal roast abort to system if applicable

**Per-fault recovery**
- **Stuck Open**: attempt to enable heater N times, once N attempts have been made, cancel roast and inform user of possible hardware failure.
- **Stuck Closed**: attempt to disable heater N times, once N attempts have been made cancel roast and inform user of possible hardware failure.
- **Shorted**: attempt to disable heater N times, once N attempts have been made cancel roast and inform user of possible hardware failure.
- **Degraded / Unexpected**: remain in warning; don't escalate.

---

## Testing strategy


### Instrumentation
Add a debug instrumentation API to the `Heater` class:
- `Heater::setDebugLoggingEnabled(bool enabled)`: toggle debug output on/off

- Debug messages print on each poll cycle when enabled, including:
    - Fault type and escalation tier
    - Current fault counter value
    - Last measured Irms and any threshold comparisons

This allows developers to verify fault detection timing and current readings without requiring hardware logic analyzer or external instrumentation.


### Hardware-in-loop / bench tests
- [x] Relay disconnected / SSR disabled: confirm `HeaterStuckOpenCrit`
- [ ] Simulate stuck relay (or bypass): confirm `HeaterStuckClosedCrit`

### Component-level heater tests
- [ ] **Healthy heater**: verify Irms tracking matches nominal resistance; no faults triggered
- [ ] **Completely broken coil**: confirm `HeaterStuckOpenCrit` within threshold
- [ ] **Shorted coil** (low resistance): confirm `HeaterShortedCrit`
- [ ] **Degraded coil** (high resistance): confirm `HeaterDegradedWarn` and sustained elevated Irms

### Fault escalation & thresholds
- [ ] Verify each fault type escalates to `Critical` after persistence threshold
- [ ] Confirm fault counter increments correctly per attempt

### State control validation
- [ ] `setHeaterState()` successfully energizes relay + SSR PWM simultaneously
- [ ] `setHeaterState()` successfully de-energizes relay + SSR PWM simultaneously
- [ ] Verify measured `Irms` reflects commanded state within response time
- [ ] All three interlocks (relay feedback, SSR feedback, current sense) report consistent state

### Fault reporting & recovery
- [ ] Each fault condition publishes correct fault type to event bus
- [ ] `Warning` tier logs measurements and commanded state
- [ ] `Critical` tier forces SSR duty = 0, opens relay, publishes abort signal
- [ ] Recovery attempts increment and stop after N attempts; trigger user notification

### Warning clearance
- [ ] Verify faults clear and counters reset when fault condition resolves
- [ ] Confirm no stale warnings persist after heater is re-enabled

### Execution & timing
- [ ] Poll task executes at configured frequency (verify via timestamps)
- [ ] Measurement filtering produces stable readings; no false positives from noise
- [ ] State transitions complete within expected latency

### Integration testing (Preheat & Roast)
- [ ] Enable/disable attempts succeed in both preheat and roast phases
- [ ] Interlock failures output correct fault values on bus in all phases

### Relay coil muting / unmuting
- [ ] Verify relay coil mute is applied when heater is disabled (duty = 0, relay open)
- [ ] Verify relay coil unmute is applied when heater is enabled (duty > 0, relay closed)
- [ ] Confirm mute state persists across multiple enable/disable cycles
- [ ] Verify no relay chatter or transients occur during mute/unmute transitions
- [ ] Validate mute/unmute timing aligns with SSR PWM and relay state changes
- [ ] Confirm muted relay does not draw unnecessary standby current




## Deliverables for this ticket
- New `Heater` class/module that composes `AcVoltage`, `HighVoltage`, and `SwPwm`
- Unified control API for heater subsystem
- Measurement-based “enabled” determination (Irms-based)
- Diagnostics, corrective actions, and notifications for all different possible failure states for heater.