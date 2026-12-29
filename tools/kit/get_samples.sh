#!/bin/sh
# Fetches the free (CC0) recordings the kits are made of into tools/kit/free
cd "$(dirname "$0")" && mkdir -p free && cd free
get() { n=$1; shift; [ -d "$n" ] || git clone -q --depth 1 --filter=blob:none --no-checkout "https://github.com/sfzinstruments/$n"; git -C "$n" sparse-checkout set --no-cone "$@"; git -C "$n" checkout -q HEAD; }
get karoryfer.unruly-drums /LICENSE /Samples/s13/ /Samples/s14/ /Samples/s22/ /Samples/k20/ /Samples/h14/ /Samples/c16/ /Samples/r20/
get karoryfer.big-rusty-drums /LICENSE /Samples/kick_24/kick/ /Samples/kick_24_nodamp/kick/ /Samples/snare_14/trimshot/ /Samples/tom_22/center/ /Samples/tom_14/center/ /Samples/tom_15/center/ /Samples/tom_18/center/ /Samples/crash_17/cr/ /Samples/ride_22/rd/ /Samples/ride_22/bl/ /Samples/china_18/cn/
get karoryfer.frankensnare /LICENSE /Samples/14d_basic/ /Samples/13b_rimshot/ /Samples/20_prep/ /Samples/14s_basic/ /Samples/14a_rimshot/
