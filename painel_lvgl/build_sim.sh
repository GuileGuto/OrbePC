set -e
cd /tmp/w/proj
mkdir -p obj out
SRCS=$(find /tmp/w/lvgl/src -name '*.c')
for f in $SRCS; do
  o=obj/$(echo $f | md5sum | cut -c1-12).o
  if [ ! -f $o ] || [ $f -nt $o ]; then gcc -O1 -c -w -DLV_CONF_INCLUDE_SIMPLE -I. -I/tmp/w/lvgl $f -o $o & fi
  while [ $(jobs -r | wc -l) -ge 8 ]; do sleep 0.1; done
done
wait
for f in fonts/*.c; do gcc -O1 -c -w -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I. -I/tmp/w/lvgl $f -o obj/$(basename $f).o; done
g++ -O1 -Wall -DLV_CONF_INCLUDE_SIMPLE -I. -I/tmp/w/lvgl -c ui.cpp -o obj/ui.o
g++ -O1 -Wall -DLV_CONF_INCLUDE_SIMPLE -I. -I/tmp/w/lvgl -c sim.cpp -o obj/sim.o
g++ obj/*.o -o sim
./sim out
