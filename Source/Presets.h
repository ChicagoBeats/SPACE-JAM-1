#pragma once
// One line per category: name|shared settings|preset~changes (x3)
static const char* presetBank = R"(
Arpeggios|arp=1 d=.2 s=.2 r=.2 cut=1800 fenv=3 dmix=.3 dtime=.375|Star Climb~det=14|Falling Comet~arp=2 wave=1 uni=1|Orbit Bounce~arp=3 wave=2 oct=1 cho=.5
Atmospheres|a=1.8 r=4 uni=7 rmix=.7 rsize=.9 s=.9|Nebula Drift~cut=1200 lcut=1.5 rate=.1|Solar Wind~noise=.4 ftype=2 res=4 rate=.2 lcut=3 sub=0|Deep Horizon~wave=2 oct=-1 sub=.6 cho=.7
Bass|oct=-2 uni=1 rmix=.03 dmix=0 r=.15 cho=0|Gravity Sub~wave=3 sub=.8|Chrome Reese~uni=3 det=22 cut=700 spread=.2|Acid Rocket~wave=1 cut=300 res=9 fenv=4 d=.25 s=.1
Bells|fm=.5 fmr=3.5 a=.002 d=2.5 s=0 r=2.5 sub=0 uni=1 rmix=.4 cut=12000 fenv=0|Crystal Moon~|Tubular Orbit~fmr=1.41 fm=.8|Ice Chime~oct=1 fmr=7 fm=.3 dmix=.35
Brass|a=.07 d=.3 s=.8 r=.2 cut=900 fenv=2.5 uni=3|Royal Fanfare~|Synth Horns~det=18 cho=.5 spread=.9|Low Commander~oct=-1 cut=500 a=.12 sub=.5
Chords|a=.02 d=.8 s=.5 r=.6 uni=5 det=16|House Stabs~d=.25 s=0 dmix=.3|Velvet Sevens~wave=2 cho=.6|Wide Power~sub=.5 cut=5000
Classical|a=.12 s=.9 r=.8 rmix=.45 vib=12 fenv=.5|Chamber Bow~cut=2800|Court Harpsi~wave=1 pluck=1 r=.3|Cathedral Solo~wave=2 rsize=.95 uni=1
Drumloops|drum=1 rmix=.08 dmix=0 cho=0|Club Floor~|Trap Station~drum=2|Broken Meteor~drum=3
Drums|uni=1 sub=0 s=0 r=.2 fenv=0 cho=0 dmix=0 rmix=.08 cut=16000|Boom Kick~wave=3 oct=-2 penv=36 pdec=.04 d=.35|Snap Snare~wave=2 noise=1 penv=12 pdec=.03 d=.18 ftype=2 cut=2500|Closed Hat~noise=1 ftype=1 cut=8000 d=.06 r=.03 fm=1 fmr=13.7
Electric Piano|fm=.22 fmr=1 d=1.8 s=.15 r=.4 uni=1 cut=7000 fenv=0 cho=.4|Tine Dream~|Wurly Star~fm=.45 fmr=2 cho=.2|Soft Suitcase~fm=.12 cut=2500 rmix=.35
Flute|wave=2 a=.09 s=.9 r=.25 uni=1 vib=18 noise=.05 cut=3000 fenv=0|Silver Flute~|Breathy Pipe~noise=.2 a=.15|Piccolo Ray~oct=1 cut=6000
FX|uni=3 rmix=.6 dmix=.4 dfb=.7|Warp Jump~penv=-36 pdec=1.2 a=.01 r=2|Laser Shot~penv=48 pdec=.12 d=.3 s=0|Alien Signal~fm=.9 fmr=2.73 lcut=3 rate=12 vib=90
Guitars|pluck=1 uni=1 s=1 r=.5 fenv=0 sub=0 cut=5000 rmix=.2|Steel Comet~cut=9000|Nylon Nights~cut=2200 rmix=.35|Chorus Electric~cho=.8 dmix=.3
Keys|d=1 s=.4 r=.3 cut=3500 fenv=1|Studio Clav~wave=1 d=.3 s=.1 res=3|Galaxy Keys~det=12 cho=.5|Toy Planet~wave=2 oct=1 fm=.15 fmr=4
Leads|a=.005 s=.85 r=.25 cut=5000 dmix=.28 vib=10|Supernova~uni=7 det=24|Square Hero~wave=1 uni=1 vib=25|Scream Jet~res=7 cut=2200 fenv=2 sub=.6
Live Loops|drum=4 rmix=.15 dmix=0|Stadium Beat~|Dusty Groove~drum=3 cut=2000 rmix=.3|Night Drive~drum=1 rsize=.8 rmix=.25
Live Loop Menus|drum=2 dmix=.15 dtime=.25|Menu Half Time~|Menu Four Floor~drum=1|Menu Back Beat~drum=4
Mallets|fm=.18 fmr=4 d=.6 s=0 r=.6 uni=1 fenv=0 cut=9000 rmix=.3|Marimba Moon~|Vibe Station~d=2 r=1.5 lcut=.6 rate=6 cut=3000|Glass Xylo~oct=1 fmr=6 d=.3
Orchestra|a=.15 s=.9 r=1.2 uni=7 det=14 rmix=.5 sub=.4|Full Ensemble~|Epic Brass Strings~cut=1500 fenv=2 a=.08|Timpani Hit~wave=3 oct=-2 a=.002 d=1.4 s=0 penv=7 pdec=.08 noise=.15
Organ|a=.005 d=.01 s=1 r=.08 wave=3 sub=.8 fenv=0 cut=12000 uni=1|Drawbar Sun~fm=.1 fmr=2|Church Comet~fm=.2 fmr=3 rmix=.55 rsize=.95|Rotary Jazz~cho=1 vib=22
Pads|a=.9 r=2.5 s=.85 uni=7 cut=1800 rmix=.45 cho=.4|Warm Galaxy~|Glass Aurora~wave=1 cut=4000 lcut=1 rate=.15|Dark Matter~oct=-1 cut=600 sub=.6
Plucks|d=.25 s=0 r=.25 cut=600 fenv=4 dmix=.35 dtime=.375|Pop Pluck~|Kalimba Dust~pluck=1 cut=8000 fenv=0 s=1|Trance Dot~uni=7 det=20
Piano|pluck=.8 fm=0 d=1.5 s=.25 r=.45 uni=2 det=3 cut=4000 fenv=1 rmix=.22|Concert Star~|Felt Night~cut=1400 rmix=.4|Honky Orbit~det=20 uni=3
Sequences|arp=3 d=.18 s=0 r=.1 cut=900 fenv=3 res=4|Pulse Grid~wave=1|Sub Runner~oct=-1 arp=1 uni=1|Neon Steps~arp=2 gate=3 dmix=.3
Strings|a=.35 s=.95 r=.9 uni=7 det=13 cut=3500 fenv=.3 vib=8 rmix=.4|Lush Section~|Marcato Bows~a=.03 d=.4 s=.6 r=.3|Cello Deep~oct=-1 uni=3 cut=1600 vib=15
Synths|uni=3 cut=2500 fenv=2 d=.5 s=.6|Poly Eighty~wave=1 cho=.7|Metal Morph~fm=.7 fmr=1.5|Hoover Craft~penv=-12 pdec=.15 det=38 uni=7
Trancegate|gate=1 a=.01 s=1 uni=7 det=20 cut=4000 rmix=.35|Gate Anthem~|Gate Stutter~gate=2 wave=1|Gate Offbeat~gate=3 sub=.6
Textures|a=1.2 r=3 rmix=.65 rsize=.85 uni=5 dmix=.35 dfb=.65|Grain Cloud~noise=.3 ftype=2 res=8 lcut=2 rate=3|Frozen Metal~fm=.6 fmr=5.19|Liquid Sky~wave=2 lcut=2.5 res=6 rate=.4 cho=.9
Voices and Choir|a=.3 s=.9 r=1.2 uni=7 det=11 ftype=2 res=2.5 vib=16 rmix=.55 fenv=0|Astral Aahs~cut=900|Angel Oohs~cut=450 wave=2 res=1.5|Robot Choir~wave=1 cut=1500 res=6 vib=2
Woodwinds|uni=1 a=.06 s=.85 r=.2 vib=14 fenv=.6 noise=.03|Clarinet Moon~wave=1 cut=1600|Oboe Ray~cut=2400 ftype=2 res=2|Bassoon Depth~oct=-1 cut=800
Splits and Layers|split=60 wave2=3 l2=.9 l2semi=-12|Bass and Pad~a=.4 r=1.5 uni=7|Bass and Lead~uni=3 dmix=.3|Bell Layer~split=0 l2=.4 l2semi=19 a=.2 r=1.5
Single Layer Leads|uni=1 sub=0 s=.9 dmix=.25|Pure Saw~|Hollow Square~wave=1 cut=3000|Whistle Sine~wave=3 oct=1 vib=30
Single Layer Pads|uni=1 sub=0 a=1 r=2 rmix=.5 cho=.6|Mono Velvet~cut=1100|Soft Triangle~wave=2|Slow Sweep~wave=1 lcut=2.5 rate=.08 cut=700
Single Layer Sequences|uni=1 sub=0 arp=1 d=.15 s=0 cut=1200 fenv=3|Simple Up~|Simple Down~arp=2 wave=1|Simple Swing~arp=3 wave=2
Arpeggio Libraries|arp=3 d=.3 s=.1 rmix=.35|Harp Cascade~pluck=1 s=1 r=.8|FM Fountain~fm=.35 fmr=2 oct=1|Low Spiral~oct=-1 arp=2 res=5 cut=700
Effect Libraries|rmix=.7 rsize=.95 dmix=.45 dfb=.75|Impact Drop~penv=24 pdec=.5 noise=.6 oct=-2 d=1.5 s=0 r=3|Riser~penv=-24 pdec=2.5 noise=.3 a=1.5|Star Rain~arp=3 fm=.6 fmr=8 oct=2 d=.08 s=0
Trance Gate Libraries|gate=2 uni=7 det=22 s=1 rmix=.4|Uplift Gate~cut=6000|Acid Gate~gate=1 wave=1 cut=800 res=8|Choir Gate~gate=3 ftype=2 cut=900 res=3
)";
