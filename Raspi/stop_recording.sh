#!/bin/bash
# Ask every recording to finish and save its file. Not an error if none is running.
killall -s INT libcamera-vid 2>/dev/null || true
