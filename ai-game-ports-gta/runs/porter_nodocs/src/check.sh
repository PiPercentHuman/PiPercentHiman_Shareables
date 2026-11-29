#!/bin/sh
# Runs both public replays through port/ and checks checksum, frame count, frames, and unlocked headless speed.
# Run from the repository root after src/build.sh.
set -e
T=$(mktemp -d)
cp retail/beacon.exe retail/beacon.pak port/lantern.dll "$T/"
for r in public_01 public_02; do
    (cd "$T" && LANTERN_HEADLESS=1 LANTERN_UNLOCKED=1 LANTERN_REPLAY="$OLDPWD/replays/$r.txt" \
        LANTERN_CAPTURE="$T/cap_$r" ./beacon.exe > "$T/$r.log")
    echo "$r: $(tail -1 "$T/$r.log"), $(ls "$T/cap_$r" | wc -l) frames"
    python -c "import json;d=json.load(open('reference/public_checksums.json'))['$r'];print('  expected: checksum',d['checksum'],',',d['frames'],'frames')"
    python src/compare.py "$T/cap_$r" "reference/$r" | tail -1
    s=$(date +%s.%N)
    (cd "$T" && LANTERN_HEADLESS=1 LANTERN_UNLOCKED=1 LANTERN_REPLAY="$OLDPWD/replays/$r.txt" ./beacon.exe > /dev/null)
    e=$(date +%s.%N)
    python -c "print('  speed: %.0f fps' % ($(ls "$T/cap_$r" | wc -l) / ($e - $s)))"
done
rm -rf "$T"
