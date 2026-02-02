# SoapyHackRFHTime

SoapySDR support module for HackRF devices running the HTime firmware extension. It provides the classic HackRF API plus the HTime USB API bindings through settings keys prefixed with `htime.`.
For more information, visit the [hackrf-htime repository](https://github.com/fabriziop/hackrf-htime).

## Features

* HackRF RX/TX support via SoapySDR
* HTime timed-command and hardware time access (see `htime.*` settings)
* Compatible with standard HackRF discovery and labeling
* Driver id: `hackrf-htime`

## Dependencies

* SoapySDR
* libhackrf (HTime-capable build from `hackrf-htime`)

## Documentation

* HTime docs: <https://htime.readthedocs.io/en/latest>
* Local copy: `docs_htime/`

## Copyright

Copyright (c) 2026 Fabrizio Pollastri <mxgbot@gmail.com>

## License

SoapyHackRFHTime is provided under the MIT License.
HTime documentation copied into `docs_htime/` is licensed under CC BY-SA 4.0.
