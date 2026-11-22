# TPS43 driver

The driver, Kconfig and devicetree bindings come from [geeksville/zmk_driver_azoteq at 66d5102](https://github.com/geeksville/zmk_driver_azoteq/tree/66d510249d139569a4060c35bd78c6a2159f83ed), under the [MIT license](../../LICENSES/azoteq-tps43-MIT.txt).

Silakka initializes the I2C lock and work item, finishes the startup register reads, then registers the RDY callback and arms its interrupt. It also samples RDY after arming to handle an assertion already present at boot. GPIO setup errors fail touchpad initialization. Pin assignments, register settings and gesture tuning remain those of Silakka Mod R2.

Startup probes for the optional TPS43 on a dedicated, low-priority thread. When it is absent, the probe stops after its bounded retries and no touch reports are produced. The boot-time register dump was removed. With a module fitted, its gestures and configured pins stay the same.
