#!/bin/bash
# Runs every test. Needs g++ and Python 3, no rocket hardware.
set -e
cd "$(dirname "$0")/.."
python3 -m unittest discover -s tests/raspi
python3 tests/firmware/run.py
