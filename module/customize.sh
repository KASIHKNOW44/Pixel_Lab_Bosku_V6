for m in TachyonPixelLab PixelLabAxo HamsterPixelLab; do
  O=/data/adb/modules/$m/apps.conf
  [ -f $O ] && cp $O $MODPATH/apps.conf
done
O=/data/adb/modules/PixelLabBosku/apps.conf
[ -f $O ] && cp $O $MODPATH/apps.conf
O=/data/adb/modules/PixelLabBosku/banner.b64
[ -f $O ] && cp $O $MODPATH/banner.b64
ui_print "- Pixel Lab: aktifkan Zygisk, lalu reboot."
