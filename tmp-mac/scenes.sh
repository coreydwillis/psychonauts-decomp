#!/bin/bash
# Starts the app as a new player would, and prints pictures of the screen
set -u
app="$1"; exe="$app/Contents/MacOS/BrainTumbler"
support="$HOME/Library/Application Support/BrainTumbler"
pic() { screencapture -x "$RUNNER_TEMP/$1.png"; sips -s format jpeg -s formatOptions 70 "$RUNNER_TEMP/$1.png" --out "$RUNNER_TEMP/$1.jpg" >/dev/null; echo "PIC-$1:$(base64 -i "$RUNNER_TEMP/$1.jpg" | tr -d '\n')"; }
start() { "$exe" >"$RUNNER_TEMP/app.log" 2>&1 & pid=$!; sleep 6; osascript -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $pid) to true"; }
press() { osascript - "$pid" "$1" <<'A'
on run {appID, wanted}
 tell application "System Events"
  set target to first process whose unix id is (appID as integer)
  repeat with el in entire contents of window 1 of target
   try
    if value of attribute "AXIdentifier" of el is wanted then
     perform action "AXPress" of el
     return "pressed " & wanted
    end if
   end try
  end repeat
  return "no button " & wanted
 end tell
end run
A
}
words() { osascript - "$pid" <<'A'
on run {appID}
 tell application "System Events"
  set out to ""
  repeat with el in entire contents of window 1 of (first process whose unix id is (appID as integer))
   try
    if role of el is "AXStaticText" then set out to out & (value of el) & linefeed
   end try
  end repeat
  return out
 end tell
end run
A
}
quit() { osascript -e "tell application id \"io.github.coreydwillis.brain-tumbler\" to quit"; sleep 3; kill $pid 2>/dev/null; wait $pid 2>/dev/null; }
rm -rf "$support" "$HOME/Library/Caches/BrainTumbler"; defaults delete io.github.coreydwillis.brain-tumbler 2>/dev/null
echo "== 1. new player, nothing found"; start; words; pic 1-home; press "Single Player"; sleep 2; words; pic 1-choose; press "Use Recomp"; sleep 3; pic 1-recomp; words
echo "== 2. the installer arrives while the launcher is open"
for f in .exe -1.bin -2.bin; do head -c 300000 /dev/urandom > "$HOME/Downloads/setup_psychonauts_2.2.0.13$f"; done
osascript -e 'tell application "Finder" to activate'; sleep 2; osascript -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $pid) to true"; sleep 4
words; pic 2-building; press "Choose Game"; press "Back"; sleep 1; words; pic 2-home
for i in $(seq 40); do sleep 3; ls "$support/recomp" 2>/dev/null; defaults read io.github.coreydwillis.brain-tumbler braintumbler.recompSkippedBuild 2>/dev/null && break; done
sleep 2; echo "-- after the build stops (the installer is a fake)"; words; pic 2-failed
quit
echo "== 3. quitting stops a build, and the next start continues"
defaults delete io.github.coreydwillis.brain-tumbler braintumbler.recompSkippedBuild; rm -rf "$HOME/Library/Caches/BrainTumbler"
start; ps ax -o pid,ppid,command | grep -E "BrainTumbler/(tools|decomp)|curl|cmake" | grep -v grep; words | grep -i build; quit
echo "-- left running after quitting:"; ps ax -o pid,ppid,command | grep -E "BrainTumbler/(tools|decomp)|curl -fsSL|Kitware" | grep -v grep || echo none
defaults read io.github.coreydwillis.brain-tumbler
start; words | grep -i build; pic 3-again; press "Cancel Build"; sleep 4; words; defaults read io.github.coreydwillis.brain-tumbler; quit
echo "== 4. a cancelled build isn't started again"; start; words; pic 4-home; press "Settings"; quit
