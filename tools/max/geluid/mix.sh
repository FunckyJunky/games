# the soundtrack of the trailer: voices, music (starts at 8.6 s, its own silence falls just before the tentacles), sounds
R="highpass=f=190,equalizer=f=1500:t=q:w=1:g=5,lowpass=f=4800,acrusher=bits=9:mix=0.25,tremolo=f=46:d=0.45,volume=1.5"
H="bass=g=6:f=200,treble=g=-9:f=2600,lowpass=f=4300,aecho=0.9:0.6:23|61:0.28|0.16,extrastereo=m=1.6,volume=1.15"
N="atempo=1.08,bass=g=4:f=110,aecho=0.9:0.7:90|210:0.12|0.07,volume=1.15"
S="aresample=44100,aformat=channel_layouts=stereo"
P(){ echo "adelay=$1|$1"; }
ffmpeg -y -v error -i v1.mp3 -i v2.mp3 -i v3.mp3 -i v4.mp3 -i v5.mp3 -i v6.mp3 -i v7.mp3 -i v8.mp3 -i v9.mp3 -i v10.mp3 -i v11.mp3 -i muziek.mp3 -i tentakel.mp3 -i opstart.mp3 -i alarm.mp3 -filter_complex "
[0]$S,$N,$(P 800)[a1];[1]$S,atempo=1.06,volume=1.35,$(P 7900)[a2];[2]$S,$N,$(P 14500)[a3];[3]$S,$R,$(P 18700)[a4];[4]$S,volume=1.4,$(P 24150)[a5];[5]$S,$N,$(P 27300)[a6];[6]$S,atrim=0.1,asetpts=PTS-STARTPTS,$H,$(P 31000)[a7];[7]$S,$R,$(P 37500)[a8];[8]$S,$N,$(P 43000)[a9];[9]$S,atempo=1.12,highpass=f=300,lowpass=f=5200,aecho=0.8:0.7:55|120:0.2|0.12,volume=1.5,$(P 51500)[a10];[10]$S,$R,volume=1.1,$(P 63200)[a11];
[a1][a2][a3][a4][a5][a6][a7][a8][a9][a10][a11]amix=inputs=11:normalize=0,apad=whole_dur=68,asplit[st][sk];
[11]$S,volume=0.62,$(P 8600),apad=whole_dur=68[mu];[mu][sk]sidechaincompress=threshold=0.03:ratio=5:attack=30:release=380[md];
[12]$S,volume=1.3,$(P 35900)[s1];[13]$S,volume=0.8[s2];[14]$S,volume=0.9,$(P 50300)[s3];[13]$S,volume=0.5,$(P 66300)[s4];
[st][md][s1][s2][s3][s4]amix=inputs=6:normalize=0:duration=longest,atrim=0:69,afade=t=out:st=67.5:d=1.5,loudnorm=I=-16:TP=-1.5:LRA=11,aresample=44100" -b:a 80k trailer.mp3
ffprobe -v error -show_entries format=duration,size -of csv=p=0 trailer.mp3

# the same without voices, for the Ukrainian trailer: the music still ducks at the places where somebody speaks
ffmpeg -y -v error -i v1.mp3 -i v2.mp3 -i v3.mp3 -i v4.mp3 -i v5.mp3 -i v6.mp3 -i v7.mp3 -i v8.mp3 -i v9.mp3 -i v10.mp3 -i v11.mp3 -i muziek.mp3 -i tentakel.mp3 -i opstart.mp3 -i alarm.mp3 -filter_complex "
[0]$S,$N,$(P 800)[a1];[1]$S,volume=1.35,$(P 7900)[a2];[2]$S,$N,$(P 14500)[a3];[3]$S,$R,$(P 18700)[a4];[4]$S,volume=1.4,$(P 24150)[a5];[5]$S,$N,$(P 27300)[a6];[6]$S,$H,$(P 31000)[a7];[7]$S,$R,$(P 37500)[a8];[8]$S,$N,$(P 43000)[a9];[9]$S,volume=1.5,$(P 51500)[a10];[10]$S,$R,$(P 63200)[a11];
[a1][a2][a3][a4][a5][a6][a7][a8][a9][a10][a11]amix=inputs=11:normalize=0,apad=whole_dur=68[sk];
[11]$S,volume=0.62,$(P 8600),apad=whole_dur=68[mu];[mu][sk]sidechaincompress=threshold=0.03:ratio=5:attack=30:release=380[md];
[12]$S,volume=1.3,$(P 35900)[s1];[13]$S,volume=0.8[s2];[14]$S,volume=0.9,$(P 50300)[s3];[13]$S,volume=0.5,$(P 66300)[s4];
[md][s1][s2][s3][s4]amix=inputs=5:normalize=0:duration=longest,atrim=0:69,afade=t=out:st=67.5:d=1.5,volume=0.8,alimiter=limit=0.7,aresample=44100" -b:a 64k trailer-basis.mp3
