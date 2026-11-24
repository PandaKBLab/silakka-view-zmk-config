# TPS43 driver

The driver, Kconfig and devicetree bindings come from [geeksville/zmk_driver_azoteq at 66d5102](https://github.com/geeksville/zmk_driver_azoteq/tree/66d510249d139569a4060c35bd78c6a2159f83ed), under the [MIT license](../../LICENSES/azoteq-tps43-MIT.txt).

The gesture state handling and recovery come from [Sofle Mod at 461ce032](https://github.com/PandaKBLab/sofle-mod-zmk-config/tree/461ce032c9c7eb1d5f4268fb8093005567d55d77/drivers/tps43). It uses contact events for activity, reports clicks on lift and preserves scroll axis and fractional wheel movement per gesture. The right shield inverts X using the touchpad's coordinate register. The touchpad keeps Silakka's 100 kHz bus, P0.31 RDY and unwired NRST.

The driver sets up the work items and I2C lock during initialization. Its private workqueue probes and configures the controller before arming RDY and samples it immediately afterward. If the connector is empty, probing ends after bounded retries. After a successful startup, read failures release mouse buttons and repeated failures trigger bus recovery with backoff. Recovery uses hardware reset only when its GPIO is fitted.
