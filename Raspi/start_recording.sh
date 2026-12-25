#!/bin/bash
# Record 720p video in the background
mkdir -p "$HOME/Videos"
libcamera-vid -t 0 --width 1280 --height 720 --framerate 80 -o "$HOME/Videos/flight_$(date +"%d%m_%H%M%S").mp4" >/dev/null 2>&1 &
