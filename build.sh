set -e
export PS3DEV=${PS3DEV:-/usr/local/ps3dev}
export PSL1GHT=${PSL1GHT:-$PS3DEV}
export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin
ID=UP0001-ANARCH001_00-0000000000000000

ppu-gcc -O2 -mcpu=cell main.c -o anarch.elf \
  -I$PSL1GHT/ppu/include -I$PS3DEV/portlibs/ppu/include \
  -I$PS3DEV/portlibs/ppu/include/SDL2 \
  -L$PSL1GHT/ppu/lib -L$PS3DEV/portlibs/ppu/lib \
  -lSDL2 -lgcm_sys -lrsx -lsysutil -lio -laudio -lrt -llv2 -lsysmodule -lm

ppu-strip anarch.elf
sprxlinker anarch.elf
mkdir -p pkg/USRDIR
make_self_npdrm anarch.elf pkg/USRDIR/EBOOT.BIN $ID
sfo.py --title "Anarch PS3" --appid ANARCH001 -f $PS3DEV/bin/sfo.xml pkg/PARAM.SFO
pkg.py --contentid $ID pkg/ anarch.pkg
cp anarch.pkg anarch-cfw.pkg
package_finalize anarch-cfw.pkg
