# pyfcstm native toolchain experiment

Temporary public research repository for [pyfcstm's compiled simulation proposal](https://github.com/HansBug/pyfcstm/issues/635). Manual GitHub Actions runs only. This code handles trusted, fixed inputs in disposable benchmark processes. Do not use the address-based laboratory bridge on untrusted data.

The Controller model has ordered Safety and Motion regions. `plain/machine.{c,h}` come from the built-in [C template](https://github.com/HansBug/pyfcstm/tree/6afd1c5ac78034d0c549a505e998a72f35d5db94/templates/c). The monitored model, reversed region order fixture, C driver and checksum harness are adapted from the [previous experiment](https://gist.github.com/HansBug/ee6ff56142339ff3bf7af9bc5204268f). See `LICENSE` for the LGPL terms.

Run `python -m pip install -r requirements.txt` and `python probe.py host` in a disposable Python environment. The probe records failures as well as successful compilers. Diagnostic workflow success only requires at least one loaded, checked library and the negative checks. Additional gates and measurements will be specified separately.
