# ADR-002 | Prototype power and native touch
Date: 2026-11-29. Owner decisions accepted; implementation and test gates remain open.

## Power

[ADR-001](ADR-001-modular-base-power.md) still governs: battery in the interchangeable base, not in the head or reusable core. The prototype battery is the [SmallRig 4331 NP-F550](https://www.smallrig.com/smallrig-NP-F550-USB-C-Rechargeable-Camera-Battery-4331.html), removable and rechargeable via its own USB-C input. Design for access to that USB-C port from outside the base, plus access to the latch and removal path. The manufacturer lists 5 V charging up to 2.3 A; a USB-PD trigger, ATX supply, DP50V5A and separate charger are not part of this design.

Charge the battery with the robot off. In operating mode, feed the robot only from the battery contacts through a locking holder and a protected, switched and regulated distribution stage. Do not wire the charge input to system rails, assume simultaneous charge/discharge is supported, or connect raw battery voltage to the P4. Base swapping stays power-off only; use positive mechanical retention and a separate, accessible, keyed cable as the initial interconnect concept.

For design sizing, 5 V logic and a separate regulated 6 V servo rail are **targets**, not an approved wiring diagram. Use a common signal reference and keep motor power local to the mobile base. Confirm real battery voltage sag, regulator behavior at low input (a buck-only 6 V rail may lose regulation), simultaneous Feetech peaks, wire/connector and fuse ratings, and motor stop behavior before integration. The [SmallRig 3018 Lite manual](https://static.smallrig.com/mall/img/public/ccjucn0bzt4-1751251734820_.pdf) rates its raw-voltage DC output at 2 A max; no holder has been selected, and pack ratings do not override holder limitations. Solderless breadboards and jumper kits are for low-current signals only.

## Touch

Use ESP32-P4 native capacitive touch for the head with a concealed copper electrode. No TTP223B or TTP224, including as a spare. Test a removable 12–15 mm copper pad behind a sample of the intended plastic shell, with a short lead, no air gap and a near-pin series resistor per [Espressif hardware guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32p4/schematic-checklist-esp32p4.html#touch-sensor). Pad size, shell thickness and GPIO are test candidates. Verify the exact PCB revision/exported GPIO and the mapping in the pinned ESP-IDF before wiring; calibrate and check false triggers with Wi-Fi, display and servos active. Cardboard is for shape and access, not proof of capacitive performance.

### 2026-12-05: Pato V05 update
One concealed copper electrode only for the current bench rig (GPIO2, 1 kΩ series), physically verified through sample plastic. Adopt three distinct electrodes in the Pato enclosure: top, left cheek and right cheek. GPIO3 and GPIO5 are candidates for the cheeks. Production-like material and multi-zone behavior remain untested. See the [bench record](../hardware/pato-native-touch-bench.md).
