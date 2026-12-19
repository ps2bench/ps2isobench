#!/bin/bash

dd if=/dev/urandom of=RDATA.DAT bs=1M count=5

dd if=/dev/zero of=ZDATA.DAT bs=1M count=5

ffmpeg -i SOURCE/MOVIE.MP4 \
  -vf "scale=640:448:flags=lanczos,fps=29.97,format=yuv420p" \
  -c:v mpeg2video \
  -b:v 3000k \
  -maxrate 4000k \
  -bufsize 1835k \
  -g 15 \
  -ar 48000 \
  -ac 2 \
  -c:a pcm_dvd \
  -ss 0:0:8 \
  -t 0:0:07 \
  -sn -dn -map_metadata -1 -map_chapters -1 \
  output.MPG
  
  
ffmpeg -i SOURCE/MOVIE.MP4 \
  -vn \
  -ar 48000 \
  -ac 2 \
  -sample_fmt s16 \
  -t 0:0:30 \
  -sn -dn -map_metadata -1 -map_chapters -1 \
  output.wav
  
  

magick SOURCE/PICTURE.JPG    -resize 1280x1280  -strip -depth 8 RGBA:texture_rgb32.rgba

magick SOURCE/PICTURE.JPG -strip -resize 2560x2560 +dither -colors 256 -type palette  -compress none BMP3:texture_256.bmp



mv output.MPG FMV.DAT
mv output.wav SND.DAT

mv texture_rgb32.rgba TX_RGB.DAT
mv texture_256.bmp TX_256.DAT



