#!/bin/bash

echo
echo "Creating Disc Root FS..."

DISC_ROOT="iso_root"
ARTIFACTS_DIR="artifacts"
PREPARED_DATA="benchmark_data"

mkdir -p "$DISC_ROOT/"
mkdir -p "$ARTIFACTS_DIR/"

cp -uv LICENSE "$DISC_ROOT/"
  
cp -uv PS2ISOBENCH.ELF "$DISC_ROOT/BOOT.ELF"

cp -uv "$PS2SDK/iop/irx/usbd.irx" "$DISC_ROOT/usbd.irx"
cp -uv "$PS2SDK/iop/irx/usbmass_bd.irx" "$DISC_ROOT/usbmass.irx"
cp -uv "$PS2SDK/iop/irx/bdmfs_fatfs.irx" "$DISC_ROOT/bdmfsfat.irx"
cp -uv "$PS2SDK/iop/irx/bdm.irx" "$DISC_ROOT/bdm.irx"
cp -uv "$PS2SDK/iop/irx/poweroff.irx" "$DISC_ROOT/poweroff.irx"
cp -uv "$PS2SDK/iop/irx/iomanX.irx" "$DISC_ROOT/iomanX.irx"
cp -uv "$PS2SDK/iop/irx/fileXio.irx" "$DISC_ROOT/fileXio.irx"

cp -uv "$PREPARED_DATA/"*.DAT "$DISC_ROOT/DATA/"

cp -uv "iopmoni_irx/"*.irx "$DISC_ROOT/" 


if [ ! -e "$DISC_ROOT/SYSTEM.CNF" ]; then
	cat > "$DISC_ROOT/SYSTEM.CNF" <<'EOF'
	BOOT2 = cdrom0:\BOOT.ELF;1
	VER = 1.00
	VMODE = NTSC
EOF
fi
 

echo "Building CD ISO image..."


iso_filename="ps2_iso_bench" 
version=$( grep "#define VERSION_NUMBER" src/main.c | cut -d "\"" -f2)
if ! [ -z $version ]; then
	iso_filename="${iso_filename}_${version}.iso"
fi
 
  
echo "Building DVD ISO image..."
genisoimage \
  -input-charset ascii \
  -o "$ARTIFACTS_DIR/$iso_filename" \
  -V PS2DVD \
  -sysid "PLAYSTATION" \
  -appid "PLAYSTATION" \
  -publisher "PLAYSTATION" \
  -volset "PS2DVD" \
  -udf \
  -iso-level 1 \
  -allow-limited-size \
  "$DISC_ROOT/"

echo "$iso_filename"
isoinfo -i "$ARTIFACTS_DIR/$iso_filename" -f  
