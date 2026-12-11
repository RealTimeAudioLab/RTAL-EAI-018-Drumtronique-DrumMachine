# Host regression tests

From the repository root, run `sh tests/run_host.sh` on Linux or WSL with a C++11/17 compiler, Python 3 and POSIX shell. The runner copies the sketch, mocks, generator and factory ZIP to a temporary directory, executes the existing suite and removes the temporary directory. No SD card or real device is required. The tests exercise firmware components with mocks, not the actual ESP32-S3, USB stack or LVGL target build. See [validation](../VALIDATION.md).
