# Khazad-dûm interior study

Dan is building a physical diorama in the monitor enclosure. The double waterfall already rotates using an Arduino-connected servo. Building and city LEDs are planned. The references show warm windows, workshops and bridge lamps against cool water and a shaft of reflected daylight on hanging foliage. The browser sketch is a concept, independent of actual wiring.

## No unattended operation

Dan wants the entire physical installation off while away from home. No ambient lights, sound, waterfalls, mirror or lift movement, door movement, or scheduled activities. Do not initiate motion to park or close anything on departure. Dan will switch off master power when away. No automated presence detection is planned. Returning home, rebooting, a clock event or reconnecting must never automatically restart the installation. Require a deliberate local start while home.

This is a design requirement. Which equipment the master switch isolates and how each device behaves after power restoration remain unverified. Browser visibility cannot establish physical presence. The offline preview sends nothing to the house.

## Sleep at home

Sleep is a local browser rehearsal for quiet time at home. It shuts off city effects, cancels the cycle and optional cues, ends maintenance exercises and hides the panel. Sleep during travel latches simulated STOP at the current sample. Wake restores the controls with the city still off. Use Reset demo to clear a simulated STOP or fault. Saved slider selections remain available. Sleeping city is a dim lighting scene and still has active lights.

## Desktop rehearsal

Build the [desktop preview](../arduino/Durin_Link/README.md) and expand **Khazad-dûm · Interior lighting**. Click Start preview. Try Daylight and enable mirror alignment. Sunlight stays dark until the illustration finishes turning. Try Dusk and turn down the forge while leaving the windows bright. Night and Sleeping city remove sunlight. Pause freezes animation. Stop preview preserves slider values and clears the optional cues and automatic cycle. Reload restores Dusk and clears optional cues.

The five independent levels represent windows, forges, path lamps, twin falls and reflected sunlight. No pixel indexes, controller addresses, preset IDs or servo positions are assigned. The city controls are separate from the existing Effects strip. The lift and mirror are illustrations only. No physical feedback or interlock is implied.

## Controller choices to keep open

| Function | Candidate owner | What to check at home |
|---|---|---|
| Exterior artwork, interior monitor surrounds and upper symbols | Existing WLED installation | Back up configuration and presets. Identify each physical run, direction and boundaries independently. |
| City windows, lamps, forges and waterfall illumination | Spare compatible outputs on existing WLED, or a separate interior lighting controller | Record LED type, count, grouping, power requirements, available outputs and cable route. Check whether current presets would overwrite city zones. |
| Reflected daylight | Independently dimmable spotlight with a compatible driver | Check beam placement, spill, monitor reflections and viewing angles. Start with fixed adjustable miniature mirrors. |
| Waterfall rotation | Existing Arduino arrangement pending identification | Record board, servo model, existing sketch and how rotation is stopped. |
| Optional moving mirror or elevator | Dedicated scenery controller if needed | Verify travel limits, position feedback, clearance and independent stop behavior before any physical work. Keep spotlight off with uncertain mirror position. |

Keep the R4 door controller independent. No scenery mechanism may command the doors. Avoid triggering movement on reconnect or stale status. Leave live wiring, power, uploads and commissioning for separately authorized work.

## Ideas to retain

- Visible Dwarven reflector pedestal with bronze trim, replaceable mirror and optional concealed servo. A fixed reflector remains a complete design.
- Counterweighted mine cage with winding drum, gears, lantern and upper landing lamp. Alternatives include a paired platform, rack lift or inclined ore cart.
- Waterwheel beside the double falls, forge hammer, rotating mining drill, ore carts disappearing into tunnels, illuminated crystal veins, mechanical drawbridge, moving window silhouettes and exposed clockwork.
- Future scenes could follow the local day or an accelerated day, with a gradual opening reveal. Keep a quiet workstation setting and independent control of each lighting group.

## Preview a day and save a lighting mix

Drag City time to preview any minute. Cycle daylight advances a fictional day in 1, 5 or 30 minutes. The default is a manual Dusk scene. The clock blends Sleeping city at midnight and 05:00, Dawn at 06:30, Daylight at noon, Dusk at 18:00 and Night at 21:00. These are editable design choices in city.html, independent of location and actual sunrise. Pause effects freezes the clock. Hiding the tab or collapsing the city stops the preview until manually started again. Choosing a preset or editing a light level exits automatic cycling.

Open **Building windows · individual levels** under the illustration. Select the falls workshop, terrace homes, bridge watch, miners’ tavern or garden tower. Gold corners indicate the selection. Isolate windows hides the other windows until you close the section. The forge and path lights remain independent. A 50% building level with 80% overall window brightness gives a 40% maximum before animation. Reset levels restores all five building multipliers to 100%.

Save scene downloads five zone percentages and five building multipliers as local JSON, even if the city is dark. Older durin-city-1 files default all building multipliers to 100%. Load scene restores only those percentages and selects Custom. A scene cannot set power, motion, mirror alignment, the elevator, automatic cycling or any device addresses. Files are not WLED presets. Loading rejects unfamiliar formats, missing or extra keys, non-integers and values outside 0–100.

## Inventory for the next visit home

Dan has assorted lights available. Record the part markings and photos before choosing additional equipment. Use one row per distinct type. Leave unknowns blank.

| Photo or label | Quantity | Rated voltage | Rated current or power | Control type | Candidate location |
|---|---|---|---|---|---|
| | | | | | |

## Living City activities

Open Khazad-dûm, select Start preview and click **Play ore delivery once** directly below the illustration. A gold arrow follows the cage above the bridge. This replaces the current story without changing the recurring lift setting. Pause, Quiet Office and Night disable this shortcut.

For scheduled appearances, expand Activities and frequency. Check Ore delivery to see the cage rise, the blacksmith work and the nearby windows brighten during the return. Disable Blacksmith or Tavern guests to omit their contribution. Demo starts a selected story immediately, replacing any story underway. Upper windows and Lantern patrol can run independently. The lighting sliders govern each zone, so raise a dark zone to see its effects.

- Living City uses randomized intervals with Rare, Regular and Often settings per activity.
- Showcase repeats enabled activities in order, ignoring frequency.
- Quiet Office freezes the falls and suppresses mechanical cues with subdued ambient lights.
- Night selects night lighting and further spaces out nonmechanical activity.
- Festival shortens the intervals. Lighting can still be set independently.
- Sleep is the master button above the city. Wake leaves the preview off. Re-enable Ore delivery explicitly after stopping.

The activity clock runs only during a visible, active preview. These are illustrated stories with no physical outputs. Scene JSON excludes temporary isolation and the activity schedule.
