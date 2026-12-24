# Commissioning worksheet

Use this sheet to separate rehearsal results from observations on Dan’s installation. Leave the evidence fields blank until measured. No electrical work, uploads or motion are authorized by this worksheet.

## Rehearse now

1. Open the [desktop preview](../arduino/Durin_Link/preview/Durin-Preview.html) after running the [build instructions](../arduino/Durin_Link/README.md). Choose Diagnostics to open maintenance and start the isolated input test.
2. Toggle one switch at a time. Compare raw and settled levels. Disconnect each simulated encoder separately. Exit the test. Neither raw level establishes the real switch polarity.
3. Expand Calibration rehearsal. Review left and right samples separately. Flag a mismatch and verify that the review clears. Repeat with STOP and link loss. Reset the demo before continuing.
4. Use Speed to change a door profile and repeat the review. The sample counts and profile percentages have no conversion to hardware units.
5. From the reset position, simulate the voice prompt. Check that the reply stays locked until the prompt ends. Try “friendship”, “friend” and “Mellon” in separate trials. Each attempt ends listening and leaves the doors still.
6. Run Open then Close without interruption. Confirm one new cycle in Maintenance. Reset demo preserves the session history. Reload the page to clear it.

Use the [first encoder session worksheet](first-encoder-session.md) for the isolated bench before moving on to installation evidence.

## Planned connections and evidence

```text
Dry R4 status  --->  PC relay  --->  Mega audio observer
                             +--->  ESP32-S3 panel observer

Isolated encoder bench (separate session)
UNO R4 WiFi  ---  short Qwiic harness  ---  left and right channels
```

The arrows show telemetry flow. Listener diagnostics terminate at the PC. The browser uses neither path. See the [encoder map](../bench/Durin-Encoder-Map.png) and [bench notes](../bench/README.md) for the proposed harness. Physical pin assignments and power paths require verification.

| Evidence to collect later | Left | Right |
|---|---|---|
| Encoder channel, magnet and mounting clearance | | |
| Closed switch identity, resting and actuated levels | | |
| Open switch identity, resting and actuated levels | | |
| Closed reference and repeatability | | |
| Encoder direction, wrap and loss indication | | |
| Independent safe travel and mechanical margin | | |
| Reviewed motion budget and ramp bounds | | |

| Shared checks | Evidence / date |
|---|---|
| R3 rollback wiring photos and firmware revision | |
| R4 board identity, harness and USB port | |
| Panel SKU, revision, memory, factory demo backup | |
| Mega, audio shield, storage and speaker identification | |
| Supply labels, shield jumper and physical cutoff review | |

## Decisions still open

- Start future authorized work with the [isolated encoder guide](../arduino/Durin_R4/README.md). Keep the installed R3 available. Preserve all gates in the [motor plan](motor-control-plan.md).
- Resolve post-STOP jog eligibility and independent travel bounds before considering firmware changes. Coil release cannot establish a physical cutoff.
- A future microphone design needs a verified end-of-playback signal, a bounded listening window, cancellation on interruption, and noise and echo tests. Missing playback confirmation must leave listening off. Decide whether to accept Mellon in production. Recognition has no motor authority.
