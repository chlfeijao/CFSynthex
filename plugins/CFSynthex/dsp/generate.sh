#!/bin/sh
set -eu
cd "$(dirname "$0")"
for effect in greyhole flanger; do
    faust -I faust-libraries -lang cpp -light -cn "Cf_$effect" "$effect.dsp" -o "../src/fx/$effect.hpp"
done
