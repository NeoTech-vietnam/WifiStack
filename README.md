# WifiStack

Independent NeoCam module copied from NeoLab firmware.

Implementation, public contracts, module.cmake and owned tests live here.
Product configuration is supplied by neocam_csw/Conf. See the integration
README for host tests, live overrides and publication instructions.

## SoftAP credentials

WifiStack holds no SSID or passphrase. `WifiMgr_Init` resolves per-device
credentials through `WifiCred` (NVS namespace `neo_wifi`, keys `ssid` and
`psk`). The product configuration selects whether missing credentials stop the
AP (`WIFIMGR_PROVISION_REQUIRED`, release) or are generated once and stored
(`WIFIMGR_PROVISION_GENERATE`, development). Requirements are in
[docs/requirements.rst](docs/requirements.rst) and the design in
[docs/specification.rst](docs/specification.rst).

## Reference-project CI

Pushes to any branch, including main/master, run the reference projects selected
in `ci_targets.yml`. Tag pushes do not trigger reference CI.
The initial target is `NeoTech-vietnam/neocam_csw` on `feat/wifistack`, with this
module's exact pushed commit substituted for the `WifiStack` package. The module
check follows the project build and fails when integration fails.

Set repository Actions secret `INTEGRATION_DISPATCH_TOKEN` with Actions: Read and
write and Contents: Read-only on **neocam_csw**. Main/default integration branches
are rejected by both the sender and receiver. Manual module runs may select any
source branch, including main/master, but not a tag.

See [setup and development instructions](https://github.com/NeoTech-vietnam/neocam_csw/blob/main/docs/module-integration.md).

## Documentation

Read the [published WifiStack specification](https://neotech-vietnam.github.io/WifiStack/specification.html)
or build the [reStructuredText documentation](docs/index.rst) from this repository.
