// CFSynthex control wrapper. Greyhole by Julian Parker and Till Bovermann.
import("stdfaust.lib");
process = re.greyhole(
    hslider("Time",0.36,0.1,2,0.001) : si.smoo,
    hslider("Damp",0.35,0,0.9,0.001) : si.smoo,
    hslider("Size",1.2,0.5,3,0.001) : si.smoo,
    hslider("Diffusion",0.6,0,1,0.001) : si.smoo,
    hslider("Feedback",0.6,0,0.99,0.001) : si.smoo,
    0.25, 0.24);
