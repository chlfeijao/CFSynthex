// CFSynthex control wrapper. Flanger from the Faust phaflangers library.
import("stdfaust.lib");
rate = hslider("Rate",0.25,0.02,6,0.001) : si.smoo;
sweep = hslider("Depth",0.65,0,1,0.001) : si.smoo;
feedback = hslider("Feedback",0.3,0,0.9,0.001) : si.smoo;
invert = checkbox("Invert");
left = ma.SR * (0.0007 + sweep * 0.006 * (1 + os.osc(rate)) / 2);
right = ma.SR * (0.0007 + sweep * 0.006 * (1 - os.osc(rate)) / 2);
process = pf.flanger_stereo(1024,left,right,0.9,feedback,invert);
